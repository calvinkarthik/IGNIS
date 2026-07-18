#include "ignis/core.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    std::cout << "ignis_inference_service starting\n";
    std::cout << "TensorFlow Lite integration must load the exported model manifest, validate tensor shapes, and process the newest shared frame.\n";
    std::uint64_t heartbeat = 0;
    for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        std::cout << "inference heartbeat sequence=" << ++heartbeat
                  << " monotonic_ns=" << ignis::monotonic_now_ns() << '\n';
    }
}
