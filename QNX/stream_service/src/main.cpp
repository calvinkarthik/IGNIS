#include "ignis/protocol.hpp"
#include <iostream>
#include <string>

int main() {
    const std::string json = R"({"device_id":"ignis-qnxpi-01","protocol_version":1})";
    ignis::Packet hello;
    hello.type = ignis::PacketType::Hello;
    hello.sequence = 1;
    hello.monotonic_ns = ignis::monotonic_now_ns();
    hello.payload.assign(json.begin(), json.end());
    const auto encoded = ignis::PacketCodec::encode(hello);
    ignis::PacketParser parser;
    parser.append(encoded.data(), 7);
    parser.append(encoded.data() + 7, encoded.size() - 7);
    const auto packets = parser.take_packets();
    std::cout << "stream_service protocol self-check packets=" << packets.size() << " bytes=" << encoded.size() << '\n';
    return packets.size() == 1 ? 0 : 1;
}
