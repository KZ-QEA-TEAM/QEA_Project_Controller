#include "Display.h"

#include <string.h>

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "Arduino_GFX_Library.h"
#include "CameraDisplayPins.h"

namespace {

  
  constexpr int32_t kSpiHz = 25000000;

// 面板上电后到能可靠接收命令要等的时间。冷启动时 MCU 从 flash 跑起来只要
// 几十毫秒，比面板电源稳得早，初始化命令可能被丢掉（表现为上电白屏，
// 但插一次串口线 / 按一次复位之后就正常）。等 300 ms 再初始化即可。
constexpr uint32_t kPowerOnDelayMs = 300;

// 一帧的纯 SPI 时间：240×320 像素 × 16 bit ÷ 总线频率（取整到毫秒）
constexpr uint32_t kFrameMs =
    (display::WIDTH * display::HEIGHT * 16u) / (kSpiHz / 1000);

constexpr uint8_t kMinFps = 1;
constexpr uint8_t kMaxFps = 1000 / (kFrameMs + 5);

// 刷新任务要用的状态
uint16_t (*refreshFrame)[display::WIDTH] = nullptr;
TickType_t refreshPeriod = pdMS_TO_TICKS(1000 / kMaxFps);

// 同一时刻只允许一个任务在写 SPI（刷新任务 / 手动 flush 互斥）
SemaphoreHandle_t flushLock = nullptr;

// 4 线 SPI：SCK/MOSI/DC/RST 用 CameraDisplayPins 里的引脚；
// CS 已在模块上接 GND、也没有 MISO，两者传 GFX_NOT_DEFINED。
Arduino_ESP32SPI spiBus(CameraDisplayPins::TFT_DC, CameraDisplayPins::TFT_CS,
                        CameraDisplayPins::TFT_SCK, CameraDisplayPins::TFT_MOSI,
                        GFX_NOT_DEFINED, FSPI);

// ips = true：这类模块的初值是反色的，需要库在初始化后发 INVON。
// 若上电是「白底黑字」（整体反色），把它改成 false。
Arduino_ST7789 panel(&spiBus, CameraDisplayPins::TFT_RESET, 0, false);
void sendString(const char* format, ...) {
  /*va_list args;
  va_start(args, format);
  Serial.printf(format, args);
  va_end(args);*/
}
void UpdateDisplay(float time) {
  if (refreshFrame == nullptr) {
    return;
  }
  constexpr unsigned kBlock = 6;    
  constexpr unsigned kDensity = 10;   // 石头多少：0~255，20%覆盖率取 68
  constexpr uint16_t K1 = 1145;
  constexpr uint16_t K2 = 4514;
  constexpr uint16_t K3 = 1444;
  constexpr uint16_t K5 = 1451;
  for (int i = 0; i < display::HEIGHT; ++i) {

    float y = (float)i / display::HEIGHT;
    float x_cv = 0.5f + 0.1f * sinf(time * 400 + y * 10.0f);
    for (int j = 0; j < display::WIDTH; ++j) {
      float x = (float)j / display::WIDTH;

      if (x < x_cv) {
        display::setColor(j, i, display::BLUE);
      }
      else {



        unsigned bx = (unsigned)(x * display::WIDTH) / kBlock;
        unsigned by = (unsigned)((time * 400 + y) * display::HEIGHT) / kBlock;

        unsigned hb = bx * K1 + by * K2;   // 全整数
        hb = (hb ^ (hb >> 13)) * K3;

        unsigned hp = (unsigned)j * K1 ^ (unsigned)i * K5;

        bool stone = ((hb & 0xFFu) < kDensity) && ((hp & 3u) != 0u);
        display::setColor(j, i, stone ? display::BLACK : display::GREEN);
      }
    }
  }
}
// 线程2循环刷新屏幕
void refreshTask(void*) {
  uint16_t Timer_last = 0;              

  while (true) {
    const TickType_t start = xTaskGetTickCount();

    UpdateDisplay(Timer_last / 1000.0f);
    display::flush(refreshFrame);

    const TickType_t elapsed = xTaskGetTickCount() - start;

    // 原 uint8_t 会在 refreshPeriod > 255 时截断，这里用 uint16_t
    uint16_t value = (elapsed < refreshPeriod)
      ? (uint16_t)(refreshPeriod - elapsed)
      : (uint16_t)1u;

    vTaskDelay(value);

    Timer_last = (uint16_t)((Timer_last + value) % 5000u);
  }
  /*
  uint8_t Timer_current = 0;
  uint32_t Timer_last = 0;
  while (true)
  {
    const TickType_t start = xTaskGetTickCount();
    if (Timer_current > refreshPeriod)
    {
      UpdateDisplay(Timer_last / 1000.0f);
      display::flush(refreshFrame);
      Timer_current = 0;
    }
    const TickType_t elapsed = xTaskGetTickCount() - start;
    Timer_current += 1 + elapsed - start;
    Timer_last += 1 + elapsed - start;
    if (Timer_current < refreshPeriod) vTaskDelay(refreshPeriod - Timer_current);
    else vTaskDelay(1);
    Timer_last += refreshPeriod - Timer_current;
    
  }
  */
}

}  // namespace

namespace display {

Frame begin(uint8_t fps) {
  if (refreshFrame != nullptr) {
    return refreshFrame;  // 只初始化一次
  }

  // 1) 等面板电源稳定；2) 自己打一次硬件复位，
  //    让面板无论上电前处于什么状态都回到已知状态。
  sendString("TFT power-on delay %u ms\n",
                static_cast<unsigned>(kPowerOnDelayMs));
  delay(kPowerOnDelayMs);
  pinMode(CameraDisplayPins::TFT_RESET, OUTPUT);
  digitalWrite(CameraDisplayPins::TFT_RESET, LOW);
  delay(50);
  digitalWrite(CameraDisplayPins::TFT_RESET, HIGH);
  delay(120);

  sendString("TFT init start, SPI %u MHz\n",
                static_cast<unsigned>(kSpiHz / 1000000));
  if (!panel.begin(kSpiHz)) {
    sendString("ERROR: ST7789 init failed");
    return nullptr;
  }
  sendString("TFT init ok");


  // 240 × 320 × 2 字节 = 150 KB，内部 RAM 放不下，优先放 PSRAM。
  constexpr size_t kBytes = sizeof(uint16_t) * WIDTH * HEIGHT;
  bool inPsram = true;
  auto frame = static_cast<Frame>(
      heap_caps_malloc(kBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (frame == nullptr) {  // PSRAM 不可用时退回内部 RAM
    inPsram = false;
    frame = static_cast<Frame>(heap_caps_malloc(kBytes, MALLOC_CAP_8BIT));
  }
  if (frame == nullptr) {
    Serial.println("ERROR: not enough memory for the 240x320 frame");
    return nullptr;
  }

  memset(frame, 0, kBytes);  // 全黑

  const uint8_t rate = fps < kMinFps ? kMinFps : (fps > kMaxFps ? kMaxFps : fps);
  refreshPeriod = pdMS_TO_TICKS(1000 / rate);
  flushLock = xSemaphoreCreateMutex();
  refreshFrame = frame;

  // 引脚到核心 0：Arduino 的 loop() 跑在核心 1，刷屏的忙等抢不到控制循环。
  // 优先级 1（最低的非 idle），WiFi/ESP-NOW 任务优先级更高，会把刷屏打断。
  if (xTaskCreatePinnedToCore(refreshTask, "display", 4096, nullptr, 1, nullptr,
                              0) != pdPASS) {
    Serial.println("ERROR: display refresh task create failed");
    refreshFrame = nullptr;
    return frame;  // 显存仍然可用，但要自己调 flush()
  }

  sendString(
      "Display ready: %dx%d, frame %u KB in %s, refresh %u FPS on core 0\n", WIDTH,
      HEIGHT, static_cast<unsigned>(kBytes / 1024),
      inPsram ? "PSRAM" : "internal RAM", static_cast<unsigned>(rate));
  return frame;
}
void setColor(int16_t x, int16_t y, uint16_t color) {
  if (refreshFrame == nullptr) {
    return;
  }
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
    return;
  }
  refreshFrame[y][x] = color;
}
void fill(Frame frame, uint16_t color) {
  if (frame == nullptr) {
    return;
  }
  for (int16_t y = 0; y < HEIGHT; ++y) {
    for (int16_t x = 0; x < WIDTH; ++x) {
      frame[y][x] = color;
    }
  }
}

void flush(Frame frame) {
  if (frame == nullptr) {
    return;
  }
  if (flushLock != nullptr) {
    xSemaphoreTake(flushLock, portMAX_DELAY);
  }
  panel.draw16bitRGBBitmap(0, 0, &frame[0][0], WIDTH, HEIGHT);
  if (flushLock != nullptr) {
    xSemaphoreGive(flushLock);
  }
}

}  // namespace display
