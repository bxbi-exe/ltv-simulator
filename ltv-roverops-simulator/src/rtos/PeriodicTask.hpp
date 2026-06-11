#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <utility>

namespace roverops::rtos {

struct PeriodicTaskMetrics {
    long long last_runtime_ms{0};
    long long worst_runtime_ms{0};
    unsigned long long missed_deadline_count{0};
    unsigned long long total_iterations{0};
};

class PeriodicTask {
public:
    PeriodicTask(std::string name,
                 std::chrono::milliseconds period,
                 std::function<void()> callback)
        : name_(std::move(name)), period_(period), callback_(std::move(callback)) {}

    ~PeriodicTask() {
        stop();
        join();
    }

    void start() {
        bool expected = false;
        if (!running_.compare_exchange_strong(expected, true)) {
            return;
        }

        worker_ = std::thread([this]() {
            auto nextWakeup = std::chrono::steady_clock::now();

            while (running_) {
                const auto start = std::chrono::steady_clock::now();
                callback_();
                const auto finish = std::chrono::steady_clock::now();

                const auto runtime =
                    std::chrono::duration_cast<std::chrono::milliseconds>(finish - start);
                last_runtime_ms_.store(runtime.count());
                updateWorstRuntime(runtime.count());
                total_iterations_.fetch_add(1);

                nextWakeup += period_;
                if (finish > nextWakeup) {
                    missed_deadline_count_.fetch_add(1);
                }

                std::this_thread::sleep_until(nextWakeup);
            }
        });
    }

    void stop() {
        running_ = false;
    }

    void join() {
        if (worker_.joinable()) {
            worker_.join();
        }
    }

    const std::string& name() const {
        return name_;
    }

    std::chrono::milliseconds period() const {
        return period_;
    }

    bool isRunning() const {
        return running_;
    }

    PeriodicTaskMetrics metrics() const {
        return PeriodicTaskMetrics{
            last_runtime_ms_.load(),
            worst_runtime_ms_.load(),
            missed_deadline_count_.load(),
            total_iterations_.load(),
        };
    }

private:
    void updateWorstRuntime(long long runtime_ms) {
        auto previous = worst_runtime_ms_.load();
        while (runtime_ms > previous &&
               !worst_runtime_ms_.compare_exchange_weak(previous, runtime_ms)) {
        }
    }

    std::string name_;
    std::chrono::milliseconds period_;
    std::function<void()> callback_;
    std::atomic<bool> running_{false};
    std::atomic<long long> last_runtime_ms_{0};
    std::atomic<long long> worst_runtime_ms_{0};
    std::atomic<unsigned long long> missed_deadline_count_{0};
    std::atomic<unsigned long long> total_iterations_{0};
    std::thread worker_;
};

}  // namespace roverops::rtos
