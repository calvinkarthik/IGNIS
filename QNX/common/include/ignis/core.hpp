#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace ignis {

using MonotonicNs = std::uint64_t;

enum class PixelFormat { Unknown, RGB888, BGR888, YUYV };
enum class DetectionClass { Fire, Smoke, Person, Unknown };
enum class HazardState { Clear, Suspected, Verifying, Confirmed, VisualSignatureLost, Resolved, Degraded };
enum class ResponseState { Idle, AwaitingResponse, Cancelled, Escalating, CallRequested, CallInitiated, CallConnected, CallCompleted, CallFailed };
enum class HealthState { Healthy, Degraded, Restarting, Failed };

struct BoundingBox {
    float x_min{0};
    float y_min{0};
    float x_max{0};
    float y_max{0};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] float area() const noexcept;
    [[nodiscard]] float center_x() const noexcept { return (x_min + x_max) * 0.5F; }
    [[nodiscard]] float center_y() const noexcept { return (y_min + y_max) * 0.5F; }
};

struct Detection {
    DetectionClass class_id{DetectionClass::Unknown};
    float confidence{0};
    BoundingBox bbox{};
};

struct DetectionFrame {
    std::uint64_t sequence{0};
    MonotonicNs monotonic_ns{0};
    std::vector<Detection> detections;
};

struct CapturedFrame {
    std::uint64_t sequence{0};
    MonotonicNs monotonic_ns{0};
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::uint32_t stride{0};
    PixelFormat pixel_format{PixelFormat::Unknown};
    std::vector<std::uint8_t> pixels;
};

struct Point {
    float x{0};
    float y{0};
};

struct Zone {
    std::string id;
    std::string name;
    std::vector<Point> points;
};

struct IncidentThresholds {
    float suspected_fire_confidence{0.55F};
    float suspected_smoke_confidence{0.65F};
    std::size_t persistence_window_frames{10};
    std::size_t persistence_required_frames{6};
    float confirmed_fire_confidence{0.75F};
    std::uint64_t confirmed_fire_duration_ms{2000};
    std::uint64_t confirmed_visible_duration_ms{4000};
    std::uint64_t clear_grace_period_ms{2000};
    std::uint64_t response_timeout_ms{10000};
    std::uint64_t growth_window_ms{3000};
    float growth_minimum_percent{20.0F};
    float minimum_growth_box_area{0.0025F};
    float zone_overlap_threshold{0.25F};
};

struct IncidentSnapshot {
    std::string incident_id;
    HazardState hazard_state{HazardState::Clear};
    ResponseState response_state{ResponseState::Idle};
    MonotonicNs first_detection_ns{0};
    MonotonicNs confirmed_ns{0};
    MonotonicNs updated_ns{0};
    float fire_confidence{0};
    float smoke_confidence{0};
    float fire_growth_percent{0};
    bool growth_reliable{false};
    std::optional<bool> smoke_first;
    double smoke_to_fire_delay_seconds{0};
    std::string first_zone{"Unconfigured area"};
    std::string current_zone{"Unconfigured area"};
    std::optional<BoundingBox> fire_bbox;
    std::optional<BoundingBox> smoke_bbox;
    bool dispatch_requested{false};
};

struct ServiceHeartbeat {
    std::string service;
    std::int32_t pid{0};
    MonotonicNs monotonic_ns{0};
    HealthState status{HealthState::Healthy};
    std::uint64_t last_work_sequence{0};
    std::uint32_t error_count{0};
};

[[nodiscard]] MonotonicNs monotonic_now_ns() noexcept;
[[nodiscard]] const char* to_string(HazardState state) noexcept;
[[nodiscard]] const char* to_string(ResponseState state) noexcept;
[[nodiscard]] float polygon_area(const std::vector<Point>& polygon) noexcept;
[[nodiscard]] bool point_in_polygon(Point point, const std::vector<Point>& polygon) noexcept;
[[nodiscard]] float approximate_box_zone_overlap(const BoundingBox& box, const Zone& zone, std::size_t samples = 12) noexcept;

}  // namespace ignis
