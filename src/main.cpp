#include <Arduino.h>

constexpr uint8_t JOYSTICK_X_PIN = 4;
constexpr uint8_t JOYSTICK_Y_PIN = 5;
constexpr uint8_t JOYSTICK_SW_PIN = 6;
constexpr uint8_t BUTTON_PIN = 7;

void sendString(const String& value) {
  Serial.println(value);
}
//获取遥感x值 左到右 -1~1
float readJoystickX() {
  float v = (analogRead(JOYSTICK_X_PIN) / 4095.0f) * 2.0f - 1.0f;
  return abs(v) < 0.1f ? 0.0f : -v;
}
//获取遥感y值 下到上 -1~1
float readJoystickY() {
  float v = (analogRead(JOYSTICK_Y_PIN) / 4095.0f) * 2.0f - 1.0f;
  return abs(v) < 0.1f ? 0.0f : v;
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

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pinMode(JOYSTICK_SW_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}
//是否为自动模式 传输数据的时候用这玩意
bool AutoMode = false;

void loop() {

  if (buttonPressed())
  {
    AutoMode = !AutoMode;
  }


  //调试性代码 用于串口查看数据
  {
    String _Mode = "AutoMode: " + String(AutoMode ? "ON" : "OFF");
    String _Xvalue = "Joystick X: " + String(readJoystickX(), 2);
    String _Yvalue = "Joystick Y: " + String(readJoystickY(), 2);
    sendString(_Mode + ", " + _Xvalue + ", " + _Yvalue);
  }
  delay(20);
}
