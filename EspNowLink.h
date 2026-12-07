#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <esp_err.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string.h>

#include "RemotePacket.h"

namespace remote {

namespace detail {

// 启动 STA + ESP-NOW，并把信道设成 kChannel。
// 注意顺序：必须先 esp_now_init() 再 set_channel，否则信道会被初始化重置成 1。
inline bool startRadio(uint8_t* channelOut) {
    if (!WiFi.mode(WIFI_STA)) {
        return false;
    }
    if (esp_now_init() != ESP_OK) {
        return false;
    }
    if (esp_wifi_set_channel(kChannel, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
        return false;
    }

    uint8_t primary = 0;
    wifi_second_chan_t second = WIFI_SECOND_CHAN_NONE;
    esp_wifi_get_channel(&primary, &second);

    if (channelOut != nullptr) {
        *channelOut = primary;
    }
    return primary == kChannel;
}

}  // namespace detail

// 发送端：用于遥控器。
class Sender {
public:
    // mac 是船端的 STA MAC。channelOut 回传实际信道，方便排查。
    bool begin(const uint8_t mac[6], uint8_t* channelOut = nullptr) {
        static const uint8_t kZero[6] = {};
        if (memcmp(mac, kZero, sizeof(kZero)) == 0) {
            return false;
        }

        memcpy(peer_, mac, sizeof(peer_));

        uint8_t channel = 0;
        if (!detail::startRadio(&channel)) {
            return false;
        }
        if (channelOut != nullptr) {
            *channelOut = channel;
        }

        esp_now_peer_info_t peer{};
        memcpy(peer.peer_addr, peer_, sizeof(peer_));
        peer.channel = channel;
        peer.ifidx = WIFI_IF_STA;
        peer.encrypt = false;

        if (esp_now_add_peer(&peer) != ESP_OK) {
            return false;
        }

        ready_ = true;
        return true;
    }

    // 自动填 sequence / magic / version，调用方只需设置 x、y、autoMode。
    bool send(Packet& packet) {
        if (!ready_) {
            return false;
        }

        packet.sequence = ++sequence_;
        packet.magic = kPacketMagic;
        packet.version = kProtocolVersion;

        const esp_err_t result = esp_now_send(
            peer_, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet));

        if (result == ESP_OK) {
            ++sent_;
            return true;
        }

        ++failed_;
        lastError_ = result;
        return false;
    }

    bool ready() const { return ready_; }
    uint32_t sentCount() const { return sent_; }
    uint32_t failedCount() const { return failed_; }
    esp_err_t lastError() const { return lastError_; }

private:
    uint8_t peer_[6] = {};
    uint32_t sequence_ = 0;
    uint32_t sent_ = 0;
    uint32_t failed_ = 0;
    esp_err_t lastError_ = ESP_OK;
    bool ready_ = false;
};

// 接收端：用于船端。
class Receiver {
public:
    bool begin(uint8_t* channelOut = nullptr) {
        uint8_t channel = 0;
        if (!detail::startRadio(&channel)) {
            return false;
        }
        if (channelOut != nullptr) {
            *channelOut = channel;
        }

        queue_ = xQueueCreate(1, sizeof(Entry));
        if (queue_ == nullptr) {
            return false;
        }

        active_ = this;
        if (esp_now_register_recv_cb(&Receiver::onReceive) != ESP_OK) {
            return false;
        }

        ready_ = true;
        return true;
    }

    // 有新包时取出来返回 true。
    bool poll(Packet& out) {
        if (queue_ == nullptr) {
            return false;
        }

        Entry entry{};
        if (xQueueReceive(queue_, &entry, 0) != pdTRUE) {
            return false;
        }

        out = entry.packet;
        memcpy(senderMac_, entry.mac, sizeof(senderMac_));
        lastSeen_ = millis();
        everSeen_ = true;
        return true;
    }

    // 多久没收到有效包就算掉线。
    bool linkAlive(uint32_t timeoutMs = 500) const {
        return everSeen_ && (millis() - lastSeen_ < timeoutMs);
    }

    bool ready() const { return ready_; }
    uint32_t receivedCount() const { return received_; }
    const uint8_t* senderMac() const { return senderMac_; }

private:
    struct Entry {
        Packet packet;
        uint8_t mac[6];
    };

    static void onReceive(const uint8_t* mac, const uint8_t* data, int length) {
        Receiver* self = active_;
        if (self == nullptr || length != static_cast<int>(sizeof(Packet))) {
            return;
        }

        Entry entry{};
        memcpy(&entry.packet, data, sizeof(entry.packet));
        if (!isValid(entry.packet)) {
            return;
        }
        memcpy(entry.mac, mac, sizeof(entry.mac));

        xQueueOverwrite(self->queue_, &entry);
        ++self->received_;
    }

    static Receiver* active_;

    QueueHandle_t queue_ = nullptr;
    uint8_t senderMac_[6] = {};
    uint32_t lastSeen_ = 0;
    volatile uint32_t received_ = 0;
    bool everSeen_ = false;
    bool ready_ = false;
};

inline Receiver* Receiver::active_ = nullptr;

}  // namespace remote
