#include "ignis/incident_engine.hpp"
#include "ignis/protocol.hpp"

#include <cassert>
#include <iostream>
#include <string>

namespace {

ignis::DetectionFrame make_frame(std::uint64_t sequence, ignis::MonotonicNs timestamp,
                                 float fire, float smoke, float size = 0.2F) {
    ignis::DetectionFrame frame;
    frame.sequence = sequence;
    frame.monotonic_ns = timestamp;
    if (fire > 0) frame.detections.push_back({ignis::DetectionClass::Fire, fire, {0.1F, 0.1F, 0.1F + size, 0.1F + size}});
    if (smoke > 0) frame.detections.push_back({ignis::DetectionClass::Smoke, smoke, {0.08F, 0.08F, 0.45F, 0.45F}});
    return frame;
}

void test_box_and_zone() {
    const ignis::BoundingBox box{0.1F, 0.1F, 0.4F, 0.4F};
    assert(box.valid());
    assert(box.area() > 0.08F && box.area() < 0.10F);
    ignis::Zone zone{"z", "Zone", {{0, 0}, {0.5F, 0}, {0.5F, 0.5F}, {0, 0.5F}}};
    assert(ignis::approximate_box_zone_overlap(box, zone) > 0.95F);
}

void test_single_frame_does_not_confirm() {
    ignis::IncidentEngine engine;
    const auto state = engine.ingest(make_frame(1, 1'000'000'000ULL, 0.99F, 0.0F));
    assert(state.hazard_state == ignis::HazardState::Suspected);
    assert(state.response_state == ignis::ResponseState::Idle);
}

void test_persistent_fire_confirms() {
    ignis::IncidentEngine engine;
    ignis::IncidentSnapshot state;
    const auto start = 10'000'000'000ULL;
    for (std::uint64_t i = 0; i < 30; ++i) {
        state = engine.ingest(make_frame(i + 1, start + i * 100'000'000ULL, 0.86F, i > 5 ? 0.72F : 0.0F, 0.15F + i * 0.002F));
    }
    assert(state.hazard_state == ignis::HazardState::Confirmed);
    assert(state.response_state == ignis::ResponseState::AwaitingResponse);
}

void test_cancel_preserves_incident() {
    ignis::IncidentEngine engine;
    const auto start = 20'000'000'000ULL;
    ignis::IncidentSnapshot state;
    for (std::uint64_t i = 0; i < 30; ++i) state = engine.ingest(make_frame(i + 1, start + i * 100'000'000ULL, 0.90F, 0.75F));
    const auto id = state.incident_id;
    state = engine.cancel_by_occupant(start + 4'000'000'000ULL);
    assert(state.response_state == ignis::ResponseState::Cancelled);
    assert(state.incident_id == id);
    assert(state.confirmed_ns != 0);
}

void test_fragmented_protocol() {
    const std::string body = "{\"state\":\"VERIFYING\"}";
    ignis::Packet packet;
    packet.type = ignis::PacketType::IncidentUpdate;
    packet.sequence = 42;
    packet.monotonic_ns = 123456;
    packet.payload.assign(body.begin(), body.end());
    const auto bytes = ignis::PacketCodec::encode(packet);
    ignis::PacketParser parser;
    for (const auto byte : bytes) parser.append(&byte, 1);
    const auto decoded = parser.take_packets();
    assert(decoded.size() == 1);
    assert(decoded[0].sequence == 42);
    assert(decoded[0].payload == packet.payload);
}

void test_crc_rejection() {
    ignis::Packet packet;
    packet.type = ignis::PacketType::Ping;
    packet.payload = {1, 2, 3};
    auto bytes = ignis::PacketCodec::encode(packet);
    bytes.back() ^= 0xFF;
    ignis::PacketParser parser;
    parser.append(bytes.data(), bytes.size());
    assert(parser.take_packets().empty());
    assert(parser.last_error() == "CRC mismatch");
}

}  // namespace

int main() {
    test_box_and_zone();
    test_single_frame_does_not_confirm();
    test_persistent_fire_confirms();
    test_cancel_preserves_incident();
    test_fragmented_protocol();
    test_crc_rejection();
    std::cout << "all IGNIS QNX core tests passed\n";
    return 0;
}
