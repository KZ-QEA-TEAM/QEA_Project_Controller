#pragma once

#include <stdint.h>

namespace remote {

// 所有板子必须使用同一信道，否则收不到。
constexpr uint8_t kChannel = 6;

// 协议标识与版本，用来丢弃来路不明的包。
constexpr uint16_t kPacketMagic = 0x5145;
constexpr uint8_t kProtocolVersion = 1;

// 摇杆取值范围：-1000 ~ 1000。
constexpr int16_t kAxisLimit = 1000;

// 遥控端发给船端的数据包，共 12 字节。
struct Packet {
    uint32_t sequence;    // 序号，从 1 递增，用于统计丢包
    uint16_t magic;       // 固定 kPacketMagic
    int16_t x;            // 左右，右为正
    int16_t y;            // 前后，前为正
    uint8_t version;      // 固定 kProtocolVersion
    uint8_t autoMode;     // 0 = 手动，1 = 自动
};

static_assert(sizeof(Packet) == 12, "Packet 必须是 12 字节");

// 校验：字段范围和标识都合法才算有效包。
inline bool isValid(const Packet& packet) {
    return packet.magic == kPacketMagic &&
           packet.version == kProtocolVersion &&
           packet.x >= -kAxisLimit && packet.x <= kAxisLimit &&
           packet.y >= -kAxisLimit && packet.y <= kAxisLimit &&
           packet.autoMode <= 1;
}

}  // namespace remote
