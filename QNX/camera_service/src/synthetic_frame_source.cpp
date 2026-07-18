#include "ignis/frame_source.hpp"

#include <algorithm>

namespace ignis {

SyntheticFrameSource::SyntheticFrameSource(std::uint32_t width, std::uint32_t height)
    : width_(width), height_(height) {}

bool SyntheticFrameSource::initialize(std::string& error) {
    error.clear();
    if (width_ == 0 || height_ == 0) {
        error = "synthetic frame dimensions must be nonzero";
        return false;
    }
    initialized_ = true;
    return true;
}

bool SyntheticFrameSource::capture(CapturedFrame& frame, std::string& error) {
    if (!initialized_) {
        error = "synthetic source not initialized";
        return false;
    }
    frame.sequence = ++sequence_;
    frame.monotonic_ns = monotonic_now_ns();
    frame.width = width_;
    frame.height = height_;
    frame.stride = width_ * 3U;
    frame.pixel_format = PixelFormat::RGB888;
    frame.pixels.resize(static_cast<std::size_t>(frame.stride) * frame.height);
    for (std::uint32_t y = 0; y < height_; ++y) {
        for (std::uint32_t x = 0; x < width_; ++x) {
            const auto offset = static_cast<std::size_t>(y) * frame.stride + x * 3U;
            frame.pixels[offset] = static_cast<std::uint8_t>((x + sequence_) % 256U);
            frame.pixels[offset + 1] = static_cast<std::uint8_t>((y + sequence_) % 256U);
            frame.pixels[offset + 2] = 32U;
        }
    }
    error.clear();
    return true;
}

void SyntheticFrameSource::shutdown() noexcept { initialized_ = false; }

}  // namespace ignis
