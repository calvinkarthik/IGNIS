#include "ignis/core.hpp"

#include <cmath>

namespace ignis {

bool BoundingBox::valid() const noexcept {
    return std::isfinite(x_min) && std::isfinite(y_min) && std::isfinite(x_max) &&
           std::isfinite(y_max) && x_min >= 0.0F && y_min >= 0.0F && x_max <= 1.0F &&
           y_max <= 1.0F && x_min < x_max && y_min < y_max;
}

float BoundingBox::area() const noexcept {
    if (!valid()) return 0.0F;
    return (x_max - x_min) * (y_max - y_min);
}

MonotonicNs monotonic_now_ns() noexcept {
    return static_cast<MonotonicNs>(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

const char* to_string(HazardState state) noexcept {
    switch (state) {
        case HazardState::Clear: return "CLEAR";
        case HazardState::Suspected: return "SUSPECTED";
        case HazardState::Verifying: return "VERIFYING";
        case HazardState::Confirmed: return "CONFIRMED";
        case HazardState::VisualSignatureLost: return "VISUAL_SIGNATURE_LOST";
        case HazardState::Resolved: return "RESOLVED";
        case HazardState::Degraded: return "DEGRADED";
    }
    return "UNKNOWN";
}

const char* to_string(ResponseState state) noexcept {
    switch (state) {
        case ResponseState::Idle: return "IDLE";
        case ResponseState::AwaitingResponse: return "AWAITING_RESPONSE";
        case ResponseState::Cancelled: return "CANCELLED";
        case ResponseState::Escalating: return "ESCALATING";
        case ResponseState::CallRequested: return "CALL_REQUESTED";
        case ResponseState::CallInitiated: return "CALL_INITIATED";
        case ResponseState::CallConnected: return "CALL_CONNECTED";
        case ResponseState::CallCompleted: return "CALL_COMPLETED";
        case ResponseState::CallFailed: return "CALL_FAILED";
    }
    return "UNKNOWN";
}

float polygon_area(const std::vector<Point>& polygon) noexcept {
    if (polygon.size() < 3) return 0.0F;
    double sum = 0.0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto& a = polygon[i];
        const auto& b = polygon[(i + 1) % polygon.size()];
        sum += static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
    }
    return static_cast<float>(std::abs(sum) * 0.5);
}

bool point_in_polygon(Point point, const std::vector<Point>& polygon) noexcept {
    if (polygon.size() < 3) return false;
    bool inside = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const auto& a = polygon[i];
        const auto& b = polygon[j];
        const bool crosses = ((a.y > point.y) != (b.y > point.y)) &&
            (point.x < (b.x - a.x) * (point.y - a.y) /
                ((b.y - a.y) == 0.0F ? 1e-9F : (b.y - a.y)) + a.x);
        if (crosses) inside = !inside;
    }
    return inside;
}

float approximate_box_zone_overlap(const BoundingBox& box, const Zone& zone, std::size_t samples) noexcept {
    if (!box.valid() || zone.points.size() < 3 || samples == 0) return 0.0F;
    std::size_t inside = 0;
    const std::size_t total = samples * samples;
    for (std::size_t y = 0; y < samples; ++y) {
        for (std::size_t x = 0; x < samples; ++x) {
            Point p{
                box.x_min + (static_cast<float>(x) + 0.5F) / static_cast<float>(samples) * (box.x_max - box.x_min),
                box.y_min + (static_cast<float>(y) + 0.5F) / static_cast<float>(samples) * (box.y_max - box.y_min)
            };
            if (point_in_polygon(p, zone.points)) ++inside;
        }
    }
    return static_cast<float>(inside) / static_cast<float>(total);
}

}  // namespace ignis
