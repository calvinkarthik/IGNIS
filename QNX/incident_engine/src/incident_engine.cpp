#include "ignis/incident_engine.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace ignis {
namespace {
constexpr double kNsPerSecond = 1'000'000'000.0;
constexpr std::uint64_t kNsPerMs = 1'000'000ULL;
}

IncidentEngine::IncidentEngine(IncidentThresholds thresholds) : thresholds_(thresholds) {}

void IncidentEngine::set_zones(std::vector<Zone> zones) {
    zones.erase(std::remove_if(zones.begin(), zones.end(), [](const Zone& zone) {
        return zone.id.empty() || zone.name.empty() || polygon_area(zone.points) <= 1e-5F;
    }), zones.end());
    zones_ = std::move(zones);
}

IncidentEngine::Sample IncidentEngine::summarize(const DetectionFrame& frame) const {
    Sample sample;
    sample.timestamp_ns = frame.monotonic_ns;
    for (const auto& detection : frame.detections) {
        if (!detection.bbox.valid() || !std::isfinite(detection.confidence)) continue;
        if (detection.class_id == DetectionClass::Fire && detection.confidence > sample.fire_confidence) {
            sample.fire_confidence = detection.confidence;
            sample.fire_box = detection.bbox;
        }
        if (detection.class_id == DetectionClass::Smoke && detection.confidence > sample.smoke_confidence) {
            sample.smoke_confidence = detection.confidence;
            sample.smoke_box = detection.bbox;
        }
    }
    const auto& primary = sample.fire_box ? sample.fire_box : sample.smoke_box;
    if (primary) sample.zone = zone_for(*primary);
    sample.relevant = sample.fire_confidence >= thresholds_.suspected_fire_confidence ||
                      sample.smoke_confidence >= thresholds_.suspected_smoke_confidence;
    return sample;
}

std::string IncidentEngine::zone_for(const BoundingBox& box) const {
    float best_overlap = 0.0F;
    std::string best = "Unconfigured area";
    for (const auto& zone : zones_) {
        const float overlap = approximate_box_zone_overlap(box, zone);
        if (overlap > best_overlap) {
            best_overlap = overlap;
            best = zone.name;
        }
    }
    return best_overlap >= thresholds_.zone_overlap_threshold ? best : "Unconfigured area";
}

std::size_t IncidentEngine::relevant_count() const {
    return static_cast<std::size_t>(std::count_if(samples_.begin(), samples_.end(), [](const Sample& s) {
        return s.relevant;
    }));
}

bool IncidentEngine::sustained_fire(MonotonicNs now_ns) const {
    MonotonicNs first = 0;
    for (const auto& sample : samples_) {
        if (sample.fire_confidence >= thresholds_.confirmed_fire_confidence) {
            if (first == 0) first = sample.timestamp_ns;
        } else {
            first = 0;
        }
    }
    return first != 0 && now_ns >= first + thresholds_.confirmed_fire_duration_ms * kNsPerMs;
}

bool IncidentEngine::sustained_visible(MonotonicNs now_ns) const {
    if (snapshot_.first_detection_ns == 0) return false;
    return now_ns >= snapshot_.first_detection_ns + thresholds_.confirmed_visible_duration_ms * kNsPerMs;
}

bool IncidentEngine::fire_and_smoke_persistent() const {
    std::size_t together = 0;
    for (const auto& sample : samples_) {
        if (sample.fire_confidence >= thresholds_.suspected_fire_confidence &&
            sample.smoke_confidence >= thresholds_.suspected_smoke_confidence) {
            ++together;
        }
    }
    return together >= std::max<std::size_t>(2, thresholds_.persistence_required_frames / 2);
}

void IncidentEngine::update_growth() {
    std::vector<const Sample*> fire_samples;
    for (const auto& sample : samples_) {
        if (sample.fire_box && sample.fire_box->area() >= thresholds_.minimum_growth_box_area) {
            fire_samples.push_back(&sample);
        }
    }
    snapshot_.growth_reliable = false;
    snapshot_.fire_growth_percent = 0.0F;
    if (fire_samples.size() < 3) return;

    const auto* recent = fire_samples.back();
    const MonotonicNs window_ns = thresholds_.growth_window_ms * kNsPerMs;
    const Sample* baseline = nullptr;
    for (const auto* sample : fire_samples) {
        if (recent->timestamp_ns - sample->timestamp_ns <= window_ns) {
            baseline = sample;
            break;
        }
    }
    if (!baseline || baseline == recent) return;
    const float initial = baseline->fire_box->area();
    const float final = recent->fire_box->area();
    if (initial < thresholds_.minimum_growth_box_area) return;

    bool generally_increasing = true;
    float previous = initial;
    for (const auto* sample : fire_samples) {
        if (sample->timestamp_ns < baseline->timestamp_ns) continue;
        const float current = sample->fire_box->area();
        if (current + 0.002F < previous) generally_increasing = false;
        previous = current;
    }
    const float growth = ((final - initial) / initial) * 100.0F;
    snapshot_.fire_growth_percent = growth;
    snapshot_.growth_reliable = generally_increasing && growth >= thresholds_.growth_minimum_percent;
}

void IncidentEngine::update_sequence_evidence() {
    if (first_smoke_ns_ == 0 || first_fire_ns_ == 0) {
        snapshot_.smoke_first.reset();
        snapshot_.smoke_to_fire_delay_seconds = 0;
        return;
    }
    const auto delta = static_cast<std::int64_t>(first_fire_ns_) - static_cast<std::int64_t>(first_smoke_ns_);
    const double seconds = std::abs(static_cast<double>(delta)) / kNsPerSecond;
    if (seconds < 0.30) {
        snapshot_.smoke_first.reset();
        snapshot_.smoke_to_fire_delay_seconds = 0;
        return;
    }
    snapshot_.smoke_first = delta > 0;
    snapshot_.smoke_to_fire_delay_seconds = seconds;
}

void IncidentEngine::begin_incident(MonotonicNs now_ns) {
    ++incident_counter_;
    std::ostringstream id;
    id << "ignis-local-" << incident_counter_;
    snapshot_ = IncidentSnapshot{};
    snapshot_.incident_id = id.str();
    snapshot_.hazard_state = HazardState::Suspected;
    snapshot_.first_detection_ns = now_ns;
    snapshot_.updated_ns = now_ns;
    first_fire_ns_ = 0;
    first_smoke_ns_ = 0;
}

IncidentSnapshot IncidentEngine::ingest(const DetectionFrame& frame) {
    if (frame.monotonic_ns == 0) return snapshot_;
    Sample sample = summarize(frame);
    samples_.push_back(sample);
    while (samples_.size() > thresholds_.persistence_window_frames) samples_.pop_front();

    if (sample.relevant) {
        last_relevant_ns_ = frame.monotonic_ns;
        if (snapshot_.hazard_state == HazardState::Clear || snapshot_.hazard_state == HazardState::Resolved) {
            begin_incident(frame.monotonic_ns);
        }
    }

    snapshot_.updated_ns = frame.monotonic_ns;
    snapshot_.fire_confidence = sample.fire_confidence;
    snapshot_.smoke_confidence = sample.smoke_confidence;
    snapshot_.fire_bbox = sample.fire_box;
    snapshot_.smoke_bbox = sample.smoke_box;
    snapshot_.current_zone = sample.zone;
    if (snapshot_.first_zone == "Unconfigured area" && sample.zone != "Unconfigured area") {
        snapshot_.first_zone = sample.zone;
    }

    if (first_fire_ns_ == 0 && sample.fire_confidence >= thresholds_.suspected_fire_confidence) {
        first_fire_ns_ = frame.monotonic_ns;
    }
    if (first_smoke_ns_ == 0 && sample.smoke_confidence >= thresholds_.suspected_smoke_confidence) {
        first_smoke_ns_ = frame.monotonic_ns;
    }

    update_growth();
    update_sequence_evidence();

    const bool persistent = relevant_count() >= thresholds_.persistence_required_frames;
    if (snapshot_.hazard_state == HazardState::Suspected && persistent) {
        snapshot_.hazard_state = HazardState::Verifying;
    }

    const bool confirm = sustained_fire(frame.monotonic_ns) || fire_and_smoke_persistent() ||
                         snapshot_.growth_reliable || sustained_visible(frame.monotonic_ns);
    if ((snapshot_.hazard_state == HazardState::Suspected || snapshot_.hazard_state == HazardState::Verifying) &&
        persistent && confirm) {
        snapshot_.hazard_state = HazardState::Confirmed;
        snapshot_.confirmed_ns = frame.monotonic_ns;
        snapshot_.response_state = ResponseState::AwaitingResponse;
    }

    if (!sample.relevant && last_relevant_ns_ != 0 &&
        frame.monotonic_ns >= last_relevant_ns_ + thresholds_.clear_grace_period_ms * kNsPerMs) {
        if (snapshot_.confirmed_ns != 0) {
            snapshot_.hazard_state = HazardState::VisualSignatureLost;
        } else {
            snapshot_.hazard_state = HazardState::Clear;
            snapshot_.response_state = ResponseState::Idle;
            samples_.clear();
        }
    }

    if (snapshot_.response_state == ResponseState::AwaitingResponse && snapshot_.confirmed_ns != 0 &&
        frame.monotonic_ns >= snapshot_.confirmed_ns + thresholds_.response_timeout_ms * kNsPerMs &&
        (snapshot_.hazard_state == HazardState::Confirmed || snapshot_.hazard_state == HazardState::VisualSignatureLost)) {
        snapshot_.response_state = ResponseState::Escalating;
    }

    return snapshot_;
}

IncidentSnapshot IncidentEngine::confirm_by_occupant(MonotonicNs now_ns) {
    if (snapshot_.confirmed_ns != 0 && snapshot_.response_state != ResponseState::Cancelled) {
        snapshot_.response_state = ResponseState::Escalating;
        snapshot_.updated_ns = now_ns;
    }
    return snapshot_;
}

IncidentSnapshot IncidentEngine::cancel_by_occupant(MonotonicNs now_ns) {
    if (!snapshot_.incident_id.empty()) {
        snapshot_.response_state = ResponseState::Cancelled;
        snapshot_.updated_ns = now_ns;
    }
    return snapshot_;
}

IncidentSnapshot IncidentEngine::mark_dispatch_requested(MonotonicNs now_ns) {
    if (snapshot_.response_state == ResponseState::Escalating && !snapshot_.dispatch_requested) {
        snapshot_.response_state = ResponseState::CallRequested;
        snapshot_.dispatch_requested = true;
        snapshot_.updated_ns = now_ns;
    }
    return snapshot_;
}

IncidentSnapshot IncidentEngine::reset(MonotonicNs now_ns) {
    snapshot_.hazard_state = HazardState::Resolved;
    snapshot_.response_state = ResponseState::Idle;
    snapshot_.updated_ns = now_ns;
    samples_.clear();
    last_relevant_ns_ = 0;
    first_fire_ns_ = 0;
    first_smoke_ns_ = 0;
    return snapshot_;
}

}  // namespace ignis
