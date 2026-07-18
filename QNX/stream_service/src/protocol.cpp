#include "ignis/protocol.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace ignis {
namespace {

void write_u16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
}

void write_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xFF));
}

void write_u64(std::vector<std::uint8_t>& out, std::uint64_t value) {
    for (int shift = 56; shift >= 0; shift -= 8) out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xFF));
}

std::uint16_t read_u16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t read_u32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) |
           static_cast<std::uint32_t>(p[3]);
}

std::uint64_t read_u64(const std::uint8_t* p) {
    std::uint64_t value = 0;
    for (int i = 0; i < 8; ++i) value = (value << 8) | p[i];
    return value;
}

bool known_type(std::uint8_t value) {
    switch (static_cast<PacketType>(value)) {
        case PacketType::Hello: case PacketType::HelloAck: case PacketType::Frame:
        case PacketType::Detections: case PacketType::IncidentUpdate: case PacketType::TimelineEvent:
        case PacketType::HealthUpdate: case PacketType::EvidenceManifest: case PacketType::LogEvent:
        case PacketType::ConfigAck: case PacketType::ConfigUpdate: case PacketType::OccupantConfirm:
        case PacketType::OccupantCancel: case PacketType::ManualReset: case PacketType::CallStatusUpdate:
        case PacketType::Ping: case PacketType::Pong: return true;
    }
    return false;
}

}  // namespace

std::uint32_t PacketCodec::crc32(const std::uint8_t* data, std::size_t length) noexcept {
    std::uint32_t crc = 0xFFFFFFFFU;
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            const std::uint32_t mask = static_cast<std::uint32_t>(-(static_cast<std::int32_t>(crc & 1U)));
            crc = (crc >> 1U) ^ (0xEDB88320U & mask);
        }
    }
    return ~crc;
}

std::vector<std::uint8_t> PacketCodec::encode(const Packet& packet) {
    if (packet.payload.size() > kMaxPayloadBytes) throw std::length_error("IGNIS payload exceeds maximum");
    std::vector<std::uint8_t> out;
    out.reserve(kHeaderSize + packet.payload.size());
    out.insert(out.end(), {'I', 'G', 'N', 'S'});
    out.push_back(1);
    out.push_back(static_cast<std::uint8_t>(packet.type));
    write_u16(out, packet.flags);
    write_u32(out, static_cast<std::uint32_t>(packet.payload.size()));
    write_u64(out, packet.sequence);
    write_u64(out, packet.monotonic_ns);
    write_u32(out, crc32(packet.payload.data(), packet.payload.size()));
    out.insert(out.end(), packet.payload.begin(), packet.payload.end());
    return out;
}

PacketParser::PacketParser(std::uint32_t max_payload_bytes) : max_payload_bytes_(max_payload_bytes) {}

void PacketParser::append(const std::uint8_t* data, std::size_t length) {
    if (data == nullptr && length != 0) {
        last_error_ = "null input";
        return;
    }
    buffer_.insert(buffer_.end(), data, data + length);
}

std::vector<Packet> PacketParser::take_packets() {
    std::vector<Packet> packets;
    while (buffer_.size() >= PacketCodec::kHeaderSize) {
        const auto* h = buffer_.data();
        if (!(h[0] == 'I' && h[1] == 'G' && h[2] == 'N' && h[3] == 'S')) {
            last_error_ = "invalid magic";
            buffer_.erase(buffer_.begin());
            continue;
        }
        if (h[4] != 1) {
            last_error_ = "unsupported protocol version";
            buffer_.erase(buffer_.begin(), buffer_.begin() + 4);
            continue;
        }
        if (!known_type(h[5])) {
            last_error_ = "unknown packet type";
            buffer_.erase(buffer_.begin(), buffer_.begin() + PacketCodec::kHeaderSize);
            continue;
        }
        const std::uint32_t payload_length = read_u32(h + 8);
        if (payload_length > max_payload_bytes_) {
            last_error_ = "payload too large";
            buffer_.clear();
            break;
        }
        const std::size_t total = PacketCodec::kHeaderSize + payload_length;
        if (buffer_.size() < total) break;
        const std::uint32_t expected_crc = read_u32(h + 28);
        const std::uint8_t* payload_start = h + PacketCodec::kHeaderSize;
        if (PacketCodec::crc32(payload_start, payload_length) != expected_crc) {
            last_error_ = "CRC mismatch";
            buffer_.erase(buffer_.begin(), buffer_.begin() + total);
            continue;
        }
        Packet packet;
        packet.type = static_cast<PacketType>(h[5]);
        packet.flags = read_u16(h + 6);
        packet.sequence = read_u64(h + 12);
        packet.monotonic_ns = read_u64(h + 20);
        packet.payload.assign(payload_start, payload_start + payload_length);
        packets.push_back(std::move(packet));
        buffer_.erase(buffer_.begin(), buffer_.begin() + total);
    }
    return packets;
}

}  // namespace ignis
