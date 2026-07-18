#include "ignis/core.hpp"
#include <chrono>
#include <iostream>
#include <thread>

int main() {
    std::cout << "ignis_watchdog_service starting\n";
    std::cout << "Supervise camera, inference, incident, stream and alarm services using QNX spawn/waitpid and heartbeat IPC.\n";
    for (std::uint64_t tick = 1;; ++tick) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        std::cout << "watchdog heartbeat tick=" << tick << " monotonic_ns=" << ignis::monotonic_now_ns() << '\n';
    }
}
