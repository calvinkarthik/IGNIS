#pragma once

#include "ignis/core.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ignis {

enum class PacketType : std::uint8_t {
    Hello = 1,
    HelloAck = 2,
    Frame = 10,
    Detections = 11,
    IncidentUpdate = 12,
    TimelineEvent = 13,
    HealthUpdate = 14,
    EvidenceManifest = 15,
    LogEvent = 16,
    ConfigAck = 20,
    ConfigUpdate = 100,
    OccupantConfirm = 101,
    OccupantCancel = 102,
    ManualReset = 103,
    CallStatusUpdate = 104,
    Ping = 105,
    Pong = 106
};

struct Packet {
    PacketType type{PacketType::LogEvent};
    std::uint16_t flags{0};
    std::uint64_t sequence{0};
    MonotonicNs monotonic_ns{0};
    std::vector<std::uint8_t> payload;
};

class PacketCodec {
public:
    static constexpr std::size_t kHeaderSize = 32;
    static constexpr std::uint32_t kMaxPayloadBytes = 2U * 1024U * 1024U;

    [[nodiscard]] static std::vector<std::uint8_t> encode(const Packet& packet);
    [[nodiscard]] static std::uint32_t crc32(const std::uint8_t* data, std::size_t length) noexcept;
};

class PacketParser {
public:
    explicit PacketParser(std::uint32_t max_payload_bytes = PacketCodec::kMaxPayloadBytes);
    void append(const std::uint8_t* data, std::size_t length);
    [[nodiscard]] std::vector<Packet> take_packets();
    [[nodiscard]] const std::string& last_error() const noexcept { return last_error_; }

private:
    std::uint32_t max_payload_bytes_;
    std::vector<std::uint8_t> buffer_;
    std::string last_error_;
};

}  // namespace ignis
