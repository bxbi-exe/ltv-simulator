#include "rtos/Watchdog.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace {

bool contains(const std::vector<std::string>& values, const std::string& target) {
    return std::find(values.begin(), values.end(), target) != values.end();
}

}  // namespace

int main() {
    roverops::rtos::Watchdog watchdog;

    assert(!watchdog.isTaskHealthy("SafetyTask", 100));

    watchdog.heartbeat("SafetyTask");
    watchdog.heartbeat("ControlTask");
    watchdog.heartbeat("NavigationTask");
    watchdog.heartbeat("CommandTask");
    watchdog.heartbeat("TelemetryTask");

    assert(watchdog.isTaskHealthy("SafetyTask", 100));
    assert(watchdog.isTaskHealthy("ControlTask", 100));

    auto unhealthy = watchdog.getUnhealthyTasks(100);
    assert(unhealthy.empty());

    std::this_thread::sleep_for(std::chrono::milliseconds(15));
    unhealthy = watchdog.getUnhealthyTasks(1);
    assert(contains(unhealthy, "SafetyTask"));
    assert(contains(unhealthy, "ControlTask"));
    assert(contains(unhealthy, "NavigationTask"));
    assert(contains(unhealthy, "CommandTask"));
    assert(contains(unhealthy, "TelemetryTask"));

    watchdog.heartbeat("CommandTask");
    assert(watchdog.isTaskHealthy("CommandTask", 100));

    return 0;
}
