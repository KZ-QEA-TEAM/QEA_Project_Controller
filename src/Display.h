#pragma once

#include <stdint.h>

// 屏幕驱动 + 显存 + 后台刷新任务。
// 引脚在 CameraDisplayPins.h 里，颜色换算和底层 SPI/ST7789 全部封装在 Display.cpp，
// main.cpp 只需要 include 这个头文件。
namespace display {

// 竖屏尺寸：宽 240、高 320（与模块丝印 M024-240320-RGB-8P-10P 一致）
constexpr int16_t WIDTH = 240;
constexpr int16_t HEIGHT = 320;

// 显存类型：HEIGHT 行 × WIDTH 列的 RGB565 数组。
//   frame[y][x] = 颜色;   // y 是行（0 在最上），x 是列（0 在最左）
using Frame = uint16_t (*)[WIDTH];

// 初始化 SPI + ST7789，在 PSRAM 里申请一块全黑的显存，
// 然后启动一个独立任务（核心 0，最低优先级）在后台按 fps 循环刷屏。
// 之后主循环只管改显存，不必再调 flush()。
// fps 上限由 SPI 速率算出（40 MHz 时约 28，因为推一整屏就要 30 ms），超了会被夹住。
// 成功返回显存指针；屏幕/内存/任务不可用时返回 nullptr（所有函数空转，不会死机）。
Frame begin(uint8_t fps = 30);

// 整屏填成一种颜色（只改显存）
void fill(Frame frame, uint16_t color);

// 立刻把整块显存推上屏一次（约 30 ms，会阻塞调用者）。
// 后台任务在跑时一般用不到；它带互斥锁，任何任务里调用都是安全的。
void flush(Frame frame);
void setColor(int16_t x, int16_t y, uint16_t color);
// RGB565：把 8 位 R/G/B 合成屏幕能显示的 16 位颜色
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
}

// 常用颜色
constexpr uint16_t BLACK = rgb565(0, 0, 0);
constexpr uint16_t WHITE = rgb565(255, 255, 255);
constexpr uint16_t RED = rgb565(255, 0, 0);
constexpr uint16_t GREEN = rgb565(0, 255, 0);
constexpr uint16_t BLUE = rgb565(0, 0, 255);
constexpr uint16_t YELLOW = rgb565(255, 255, 0);
constexpr uint16_t CYAN = rgb565(0, 255, 255);
constexpr uint16_t MAGENTA = rgb565(255, 0, 255);
constexpr uint16_t ORANGE = rgb565(255, 128, 0);
constexpr uint16_t GRAY = rgb565(128, 128, 128);

}  // namespace display
