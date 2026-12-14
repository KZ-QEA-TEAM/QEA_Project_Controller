#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <math.h>
#include <string.h>
<<<<<<< HEAD
=======

#include "RemotePacket.h"
>>>>>>> 2169178a5ad2c3a842c5585f0faae07ed4fb8b09

#include "RemotePacket.h"

constexpr uint8_t JOYSTICK_X_PIN = 6;
constexpr uint8_t JOYSTICK_Y_PIN = 5;
constexpr uint8_t JOYSTICK_SW_PIN = 4;
constexpr uint8_t BUTTON_PIN = 7;

// 船端 MAC地址
constexpr uint8_t BOAT_MAC[6] = {0xC4, 0x9E, 0x7E, 0x3A, 0xA1, 0x24};

bool radioReady = false;
uint32_t sequence = 0;

void sendString(const String& value) {
  Serial.println(value);
}
//获取遥感x值 左到右 -1~1
<<<<<<< HEAD
int32_t readJoystickX() {
  float v = (analogRead(JOYSTICK_X_PIN) / 4095.0f) * 2.0f - 1.0f;
  return (int32_t)((abs(v) < 0.1f ? 0.0f : -v) * 1000u);
}
//获取遥感y值 下到上 -1~1
int32_t readJoystickY() {
  float v = (analogRead(JOYSTICK_Y_PIN) / 4095.0f) * 2.0f - 1.0f;
  return (int32_t)((abs(v) < 0.1f ? 0.0f : v) * 1000u);
=======
int16_t readJoystickX() {
  float v = (analogRead(JOYSTICK_X_PIN) / 4095.0f) * 2.0f - 1.0f;
  return (int16_t)((abs(v) < 0.1f ? 0.0f : -v) * 1000);
}
//获取遥感y值 下到上 -1~1
int16_t readJoystickY() {
  float v = (analogRead(JOYSTICK_Y_PIN) / 4095.0f) * 2.0f - 1.0f;
  return (int16_t)((abs(v) < 0.1f ? 0.0f : v) * 1000);
>>>>>>> 2169178a5ad2c3a842c5585f0faae07ed4fb8b09
}
//获取按钮是否被点击 但是传输数据时不需要调用这个函数 直接发送下方的bool AutoMode
bool buttonPressed() {
  static bool lastReading = HIGH;
  static bool stableState = HIGH;
  static uint32_t changedAt = 0;
  const bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastReading = reading;
    changedAt = millis();
  }

  if (millis() - changedAt >= 20 && reading != stableState) {
    stableState = reading;
    return stableState == LOW;
  }

  return false;
}
//启动无线 失败也不影响本地使用
bool startRadio() {
  constexpr uint8_t unsetMac[6] = {};
  if (memcmp(BOAT_MAC, unsetMac, sizeof(BOAT_MAC)) == 0) {
    sendString("ERROR: BOAT_MAC is still all zero");
    return false;
  }

  if (!WiFi.mode(WIFI_STA)) {
    sendString("ERROR: Wi-Fi STA start failed");
    return false;
  }

  sendString("Controller MAC: " + WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    sendString("ERROR: ESP-NOW init failed");
    return false;
  }

  // 必须在 esp_now_init() 之后再设信道 否则会被初始化重置
  if (esp_wifi_set_channel(remote::kChannel, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
    sendString("ERROR: set Wi-Fi channel failed");
    return false;
  }

  uint8_t primaryChannel = 0;
  wifi_second_chan_t secondChannel = WIFI_SECOND_CHAN_NONE;
  esp_wifi_get_channel(&primaryChannel, &secondChannel);

  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, BOAT_MAC, sizeof(BOAT_MAC));
  peer.channel = primaryChannel;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    sendString("ERROR: add boat peer failed");
    return false;
  }

  sendString("ESP-NOW sender ready, channel " + String(primaryChannel));
  return true;
}
//发送一帧 摇杆值由调用方传入 这里不读硬件
bool sendState(float x, float y, uint8_t autoMode) {
  if (!radioReady) {
    return false;
  }

  remote::Packet packet{};
  packet.sequence = sequence++;
  packet.magic = remote::kPacketMagic;
  packet.x = x;
  packet.y = y;
  packet.version = remote::kProtocolVersion;
<<<<<<< HEAD
  packet.autoMode = autoMode;
=======
  packet.autoMode = autoMode ? 1 : 0;
>>>>>>> 2169178a5ad2c3a842c5585f0faae07ed4fb8b09

  const esp_err_t result = esp_now_send(
      BOAT_MAC, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));

  if (result != ESP_OK) {
    static uint32_t lastErrorPrinted = 0;
    if (millis() - lastErrorPrinted >= 1000) {
      lastErrorPrinted = millis();
      sendString("Send error " + String(esp_err_to_name(result)));
    }
    return false;
  }

  return true;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pinMode(JOYSTICK_SW_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  radioReady = startRadio();
}
//0 手动 1 半自动 2 全自动
uint8_t AutoMode = 0;

void loop() {

  if (buttonPressed())
  {
    AutoMode = (AutoMode + 1) % 3;
  }

<<<<<<< HEAD
  int32_t joystickX = readJoystickX();
  int32_t joystickY = readJoystickY();
=======
  int16_t joystickX = readJoystickX();
  int16_t joystickY = readJoystickY();
>>>>>>> 2169178a5ad2c3a842c5585f0faae07ed4fb8b09

  //调试性代码 用于串口查看数据
  {
    String _Mode = "AutoMode: " + String(AutoMode == 0 ? "Manual" : (AutoMode == 1 ? "Semi-Auto" : "Full-Auto"));
    sendString(_Mode);
  }
  {
<<<<<<< HEAD
    String _Xvalue = "Joystick X: " + String(joystickX);
    sendString(_Xvalue);
  }
  {
    String _Yvalue = "Joystick Y: " + String(joystickY);
=======
    String _Xvalue = "Joystick X: " + String(joystickX, 2);
    sendString(_Xvalue);
  }
  {
    String _Yvalue = "Joystick Y: " + String(joystickY, 2);
>>>>>>> 2169178a5ad2c3a842c5585f0faae07ed4fb8b09
    sendString(_Yvalue);
  }

  sendState(joystickX, joystickY, AutoMode);

  delay(20);
}