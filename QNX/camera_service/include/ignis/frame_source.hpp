#pragma once

#include "ignis/core.hpp"

#include <cstdint>
#include <memory>
#include <string>

namespace ignis {

class IFrameSource {
public:
    virtual ~IFrameSource() = default;
    virtual bool initialize(std::string& error) = 0;
    virtual bool capture(CapturedFrame& frame, std::string& error) = 0;
    virtual void shutdown() noexcept = 0;
};

class SyntheticFrameSource final : public IFrameSource {
public:
    SyntheticFrameSource(std::uint32_t width = 640, std::uint32_t height = 480);
    bool initialize(std::string& error) override;
    bool capture(CapturedFrame& frame, std::string& error) override;
    void shutdown() noexcept override;

private:
    std::uint32_t width_;
    std::uint32_t height_;
    std::uint64_t sequence_{0};
    bool initialized_{false};
};

class QnxSensorFrameSource final : public IFrameSource {
public:
    bool initialize(std::string& error) override;
    bool capture(CapturedFrame& frame, std::string& error) override;
    void shutdown() noexcept override;

private:
    void* implementation_{nullptr};
};

}  // namespace ignis
