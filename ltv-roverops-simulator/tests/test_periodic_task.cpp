#include "rtos/PeriodicTask.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>

int main() {
    std::atomic<int> iterations{0};

    roverops::rtos::PeriodicTask task(
        "test_task",
        std::chrono::milliseconds(10),
        [&iterations]() {
            iterations.fetch_add(1);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });

    assert(task.name() == "test_task");
    assert(task.period() == std::chrono::milliseconds(10));

    task.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    task.stop();
    task.join();

    const auto metrics = task.metrics();
    assert(iterations.load() > 0);
    assert(metrics.total_iterations > 0);
    assert(metrics.last_runtime_ms >= 0);
    assert(metrics.worst_runtime_ms >= metrics.last_runtime_ms);
    assert(!task.isRunning());

    return 0;
}
