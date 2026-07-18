#include "ignis/incident_engine.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    ignis::IncidentEngine engine;
    engine.set_zones({{"stovetop", "Stovetop", {{0.05F, 0.2F}, {0.55F, 0.2F}, {0.55F, 0.9F}, {0.05F, 0.9F}}}});

    const auto start = ignis::monotonic_now_ns();
    for (std::uint64_t i = 0; i < 30; ++i) {
        ignis::DetectionFrame frame;
        frame.sequence = i + 1;
        frame.monotonic_ns = start + i * 100'000'000ULL;
        const float expansion = static_cast<float>(i) * 0.004F;
        frame.detections.push_back({ignis::DetectionClass::Fire, i < 2 ? 0.30F : 0.86F,
            {0.20F, 0.30F, 0.35F + expansion, 0.65F + expansion}});
        if (i >= 4) frame.detections.push_back({ignis::DetectionClass::Smoke, 0.72F, {0.15F, 0.20F, 0.55F, 0.75F}});
        const auto state = engine.ingest(frame);
        std::cout << "sequence=" << frame.sequence << " hazard=" << ignis::to_string(state.hazard_state)
                  << " response=" << ignis::to_string(state.response_state)
                  << " zone=" << state.current_zone << '\n';
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return 0;
}
