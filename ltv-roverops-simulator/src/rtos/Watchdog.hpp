#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace roverops::rtos {

class Watchdog {
public:
    void heartbeat(const std::string& taskName) {
        std::lock_guard<std::mutex> lock(mutex_);
        heartbeats_[taskName] = std::chrono::steady_clock::now();
    }

    bool isTaskHealthy(const std::string& taskName, long long timeout_ms) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return isTaskHealthyLocked(taskName, timeout_ms);
    }

    std::vector<std::string> getUnhealthyTasks(long long timeout_ms) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> unhealthy;

        for (const auto& monitoredTask : monitoredTasks_) {
            const auto& taskName = monitoredTask.first;
            if (!isTaskHealthyLocked(taskName, timeout_ms)) {
                unhealthy.push_back(taskName);
            }
        }

        for (const auto& heartbeat : heartbeats_) {
            const auto& taskName = heartbeat.first;
            if (monitoredTasks_.find(taskName) == monitoredTasks_.end() &&
                !isTaskHealthyLocked(taskName, timeout_ms)) {
                unhealthy.push_back(taskName);
            }
        }

        return unhealthy;
    }

private:
    bool isTaskHealthyLocked(const std::string& taskName, long long timeout_ms) const {
        const auto found = heartbeats_.find(taskName);
        if (found == heartbeats_.end()) {
            return false;
        }

        const auto elapsed = std::chrono::steady_clock::now() - found->second;
        return elapsed <= std::chrono::milliseconds(timeout_ms);
    }

    mutable std::mutex mutex_;
    std::map<std::string, std::chrono::steady_clock::time_point> heartbeats_{};
    const std::map<std::string, bool> monitoredTasks_{
        {"SafetyTask", true},
        {"ControlTask", true},
        {"NavigationTask", true},
        {"CommandTask", true},
        {"TelemetryTask", true},
    };
};

}  // namespace roverops::rtos
