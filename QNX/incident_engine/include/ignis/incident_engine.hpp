#pragma once

#include "ignis/core.hpp"

#include <deque>
#include <string>
#include <vector>

namespace ignis {

class IncidentEngine {
public:
    explicit IncidentEngine(IncidentThresholds thresholds = {});

    void set_zones(std::vector<Zone> zones);
    [[nodiscard]] IncidentSnapshot ingest(const DetectionFrame& frame);
    [[nodiscard]] IncidentSnapshot confirm_by_occupant(MonotonicNs now_ns);
    [[nodiscard]] IncidentSnapshot cancel_by_occupant(MonotonicNs now_ns);
    [[nodiscard]] IncidentSnapshot mark_dispatch_requested(MonotonicNs now_ns);
    [[nodiscard]] IncidentSnapshot reset(MonotonicNs now_ns);
    [[nodiscard]] const IncidentSnapshot& snapshot() const noexcept { return snapshot_; }

private:
    struct Sample {
        MonotonicNs timestamp_ns{0};
        float fire_confidence{0};
        float smoke_confidence{0};
        std::optional<BoundingBox> fire_box;
        std::optional<BoundingBox> smoke_box;
        std::string zone{"Unconfigured area"};
        bool relevant{false};
    };

    IncidentThresholds thresholds_;
    std::vector<Zone> zones_;
    std::deque<Sample> samples_;
    IncidentSnapshot snapshot_;
    MonotonicNs last_relevant_ns_{0};
    MonotonicNs first_fire_ns_{0};
    MonotonicNs first_smoke_ns_{0};
    std::uint64_t incident_counter_{0};

    [[nodiscard]] Sample summarize(const DetectionFrame& frame) const;
    [[nodiscard]] std::string zone_for(const BoundingBox& box) const;
    [[nodiscard]] std::size_t relevant_count() const;
    [[nodiscard]] bool sustained_fire(MonotonicNs now_ns) const;
    [[nodiscard]] bool sustained_visible(MonotonicNs now_ns) const;
    [[nodiscard]] bool fire_and_smoke_persistent() const;
    void update_growth();
    void update_sequence_evidence();
    void begin_incident(MonotonicNs now_ns);
};

}  // namespace ignis
