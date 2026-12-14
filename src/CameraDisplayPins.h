#pragma once

#include <stddef.h>
#include <stdint.h>

// 只使用开发板左右两排已焊好的排针。
// 摄像头是 2x9 双排针：下排整体接左侧，上排整体接右侧，竖起来后左右分开。
namespace CameraDisplayPins {

// ST7789 四线 SPI。模块丝印 SCL=SPI SCK，SDA=SPI MOSI。
// 为了给摄像头腾出完整的一排，显示屏只保留 4 根 GPIO：
//   CS 固定接 GND（SPI 总线上只有显示屏，库支持 GFX_NOT_DEFINED）
//   RES 接 IO21（必须做一次硬件复位；仅接 3.3 V 时部分模块会一直白屏）
//   BL  固定接 3.3 V（常亮）
// 右侧排针从下往上：... IO13 IO12 IO11 IO10 IO9 | IO46 IO3 | IO8 IO18 IO17 IO16 IO15
constexpr uint8_t TFT_SCK = 11;
constexpr uint8_t TFT_MOSI = 12;
constexpr uint8_t TFT_DC = 13;
constexpr int TFT_CS = -1;        // 模块 CS 接 GND，库支持 GFX_NOT_DEFINED
constexpr uint8_t TFT_RESET = 21; // 模块 RES 接 IO21（板子顶排 IO21）
constexpr int TFT_BACKLIGHT = -1; // BL 接 3.3 V

// 摄像头下排（模块丝印 PWDN D0 D2 D4 D6 XCLK HS SDA DGND）
// 整排接左侧。PWDN/DGND 接 GND，其余 7 根按下列顺序接左侧连续 IO：
//   IO1 IO2 IO42 IO41 IO40 IO39 IO38
constexpr uint8_t CAM_D0 = 1;
constexpr uint8_t CAM_D2 = 2;
constexpr uint8_t CAM_D4 = 42;
constexpr uint8_t CAM_D6 = 41;
constexpr uint8_t CAM_XCLK = 40;
constexpr uint8_t CAM_HREF = 39;   // HS / HREF
constexpr uint8_t CAM_SIOD = 38;   // SDA / SIOD

// 摄像头上排（模块丝印 RET D1 D3 D5 D7 PLK VS SCL 3.3V）
// 整排接右侧。RET/3.3V 接 3.3 V，其余 7 根按下列顺序接右侧：
//   IO15 IO16 IO17 IO18 IO8 ... IO9 IO10
// 中间 IO3/IO46 是启动脚，不接，线从旁边跨过。
constexpr uint8_t CAM_D1 = 15;
constexpr uint8_t CAM_D3 = 16;
constexpr uint8_t CAM_D5 = 17;
constexpr uint8_t CAM_D7 = 18;
constexpr uint8_t CAM_PCLK = 8;    // PLK / PCLK
constexpr uint8_t CAM_VSYNC = 9;   // VS / VSYNC
constexpr uint8_t CAM_SIOC = 10;   // SCL / SIOC

constexpr int CAM_RESET = -1;  // 模块 RET 固定接 3.3 V
constexpr int CAM_PWDN = -1;   // 模块 PWDN 固定接 GND

// 现有摇杆/按键也加入检查，防止以后改引脚时意外冲突。
// CS/BL 不占 GPIO，因此不加入此表。
constexpr uint8_t kAllocated[] = {
    4, 5, 6, 7,
    TFT_SCK, TFT_MOSI, TFT_DC, TFT_RESET,
    CAM_D0, CAM_D1, CAM_D2, CAM_D3, CAM_D4, CAM_D5, CAM_D6, CAM_D7,
    CAM_XCLK, CAM_PCLK, CAM_VSYNC, CAM_HREF, CAM_SIOC, CAM_SIOD};

constexpr bool reservedByBoard(uint8_t pin) {
  return pin == 0 || pin == 3 || pin == 45 || pin == 46 ||  // strapping
         pin == 19 || pin == 20 ||                          // USB D-/D+
         (pin >= 26 && pin <= 37) ||                        // Flash / OPI PSRAM
         pin == 43 || pin == 44 ||                          // UART0 保留
         pin == 48;                                         // 板载 RGB 保留
}

constexpr bool pinMapIsValid() {
  for (size_t i = 0; i < sizeof(kAllocated); ++i) {
    if (reservedByBoard(kAllocated[i])) {
      return false;
    }
    for (size_t j = i + 1; j < sizeof(kAllocated); ++j) {
      if (kAllocated[i] == kAllocated[j]) {
        return false;
      }
    }
  }
  return true;
}

static_assert(pinMapIsValid(), "Camera/display GPIO conflict or reserved pin");

}  // namespace CameraDisplayPins
