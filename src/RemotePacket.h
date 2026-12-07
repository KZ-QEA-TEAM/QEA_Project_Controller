#pragma once

#include <stdint.h>

namespace remote {

constexpr uint8_t kChannel = 6;
constexpr uint16_t kPacketMagic = 0x5145;
constexpr uint8_t kProtocolVersion = 1;
constexpr int16_t kAxisLimit = 1000;

struct Packet {
    uint32_t sequence;
    uint16_t magic;
    int16_t x;
    int16_t y;
    uint8_t version;
    uint8_t autoMode;
};

static_assert(sizeof(Packet) == 12, "Unexpected ESP-NOW packet size");

}  // namespace remote