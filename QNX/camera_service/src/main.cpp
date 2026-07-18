#include "ignis/frame_source.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {
std::atomic_bool running{true};
void stop_handler(int) { running = false; }
}

int main(int argc, char** argv) {
    std::signal(SIGINT, stop_handler);
    std::signal(SIGTERM, stop_handler);

    const bool synthetic = argc > 1 && std::string(argv[1]) == "--synthetic";
    std::unique_ptr<ignis::IFrameSource> source;
    if (synthetic) source = std::make_unique<ignis::SyntheticFrameSource>();
    else source = std::make_unique<ignis::QnxSensorFrameSource>();

    std::string error;
    if (!source->initialize(error)) {
        std::cerr << "camera_service initialization failed: " << error << '\n';
        return 2;
    }

    std::cout << "camera_service started mode=" << (synthetic ? "synthetic" : "qnx") << '\n';
    while (running) {
        ignis::CapturedFrame frame;
        if (!source->capture(frame, error)) {
            std::cerr << "camera_service capture failed: " << error << '\n';
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
            continue;
        }
        if (frame.sequence % 30 == 0) {
            std::cout << "camera heartbeat sequence=" << frame.sequence
                      << " size=" << frame.width << 'x' << frame.height << '\n';
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(83));
    }
    source->shutdown();
    return 0;
}
