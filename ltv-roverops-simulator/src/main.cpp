#include "CommandProcessor.hpp"
#include "FaultManager.hpp"
#include "Navigation.hpp"
#include "Rover.hpp"
#include "TelemetryPublisher.hpp"
#include "rtos/MessageQueue.hpp"
#include "rtos/PeriodicTask.hpp"
#include "rtos/Watchdog.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <vector>

namespace {

bool contains(const std::vector<std::string>& values, const std::string& target) {
    return std::find(values.begin(), values.end(), target) != values.end();
}

std::string telemetryLogPath(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--telemetry-log" && i + 1 < argc) {
            return argv[i + 1];
        }
    }

    return "telemetry.jsonl";
}

}  // namespace

int main(int argc, char* argv[]) {
    using namespace std::chrono_literals;

    const auto logPath = telemetryLogPath(argc, argv);
    std::ofstream(logPath, std::ios::trunc).close();

    roverops::Rover rover;
    roverops::Navigation navigation;
    roverops::FaultManager faults;
    roverops::TelemetryPublisher telemetry(logPath);
    roverops::CommandProcessor commandProcessor;
    roverops::rtos::MessageQueue<std::string> commandQueue;
    roverops::rtos::Watchdog watchdog;

    std::mutex roverMutex;
    std::mutex navigationMutex;
    std::mutex outputMutex;
    std::atomic<bool> running{true};

    // Prime expected heartbeats so the watchdog does not trip during task startup.
    watchdog.heartbeat("SafetyTask");
    watchdog.heartbeat("ControlTask");
    watchdog.heartbeat("NavigationTask");
    watchdog.heartbeat("CommandTask");
    watchdog.heartbeat("TelemetryTask");

    roverops::rtos::PeriodicTask safetyTask(
        "SafetyTask",
        20ms,
        [&]() {
            {
                std::lock_guard<std::mutex> lock(roverMutex);
                faults.evaluate(rover);
            }
            watchdog.heartbeat("SafetyTask");
        });

    roverops::rtos::PeriodicTask controlTask(
        "ControlTask",
        50ms,
        [&]() {
            {
                std::lock_guard<std::mutex> lock(roverMutex);
                rover.update(0.05);
            }
            watchdog.heartbeat("ControlTask");
        });

    roverops::rtos::PeriodicTask navigationTask(
        "NavigationTask",
        200ms,
        [&]() {
            {
                std::lock_guard<std::mutex> navLock(navigationMutex);
                std::lock_guard<std::mutex> roverLock(roverMutex);
                navigation.update(rover, 0.2);
            }
            watchdog.heartbeat("NavigationTask");
        });

    roverops::rtos::PeriodicTask commandTask(
        "CommandTask",
        100ms,
        [&]() {
            std::string rawCommand;
            while (commandQueue.tryPop(rawCommand)) {
                const auto command = commandProcessor.parse(rawCommand);
                roverops::CommandResult result;

                {
                    std::lock_guard<std::mutex> roverLock(roverMutex);
                    result = commandProcessor.execute(command, rover);
                }

                if (result.success && command.type == roverops::CommandType::AddWaypoint) {
                    std::lock_guard<std::mutex> navLock(navigationMutex);
                    navigation.addWaypoint(command.numeric_value_1, command.numeric_value_2);
                }

                if (result.success && command.type == roverops::CommandType::ReturnToBase) {
                    std::lock_guard<std::mutex> navLock(navigationMutex);
                    navigation.clearWaypoints();
                    navigation.addWaypoint(0.0, 0.0);
                }

                std::lock_guard<std::mutex> outputLock(outputMutex);
                std::cout << (result.success ? "[ACCEPTED] " : "[REJECTED] ")
                          << rawCommand << " - " << result.message << '\n';
            }

            watchdog.heartbeat("CommandTask");
        });

    roverops::rtos::PeriodicTask telemetryTask(
        "TelemetryTask",
        1000ms,
        [&]() {
            roverops::RoverState snapshot;
            {
                std::lock_guard<std::mutex> lock(roverMutex);
                snapshot = rover.getState();
            }

            telemetry.writeToLog(snapshot);
            watchdog.heartbeat("TelemetryTask");
        });

    roverops::rtos::PeriodicTask watchdogTask(
        "WatchdogTask",
        500ms,
        [&]() {
            const auto unhealthyTasks = watchdog.getUnhealthyTasks(750);
            if (contains(unhealthyTasks, "ControlTask") ||
                contains(unhealthyTasks, "SafetyTask")) {
                std::lock_guard<std::mutex> lock(roverMutex);
                rover.stop();
                rover.injectFault(roverops::RoverFault::WATCHDOG_TIMEOUT);
                rover.setMode(roverops::RoverMode::SAFE_MODE);
            }
        });

    safetyTask.start();
    controlTask.start();
    navigationTask.start();
    commandTask.start();
    telemetryTask.start();
    watchdogTask.start();

    {
        std::lock_guard<std::mutex> outputLock(outputMutex);
        std::cout << "LTV RoverOps Simulator\n";
        std::cout << "Telemetry log: " << logPath << '\n';
        std::cout << "Enter commands, or QUIT to exit.\n";
    }

    std::string line;
    while (running && std::getline(std::cin, line)) {
        if (line == "QUIT") {
            running = false;
            break;
        }

        if (!line.empty()) {
            commandQueue.push(line);
        }
    }

    safetyTask.stop();
    controlTask.stop();
    navigationTask.stop();
    commandTask.stop();
    telemetryTask.stop();
    watchdogTask.stop();

    safetyTask.join();
    controlTask.join();
    navigationTask.join();
    commandTask.join();
    telemetryTask.join();
    watchdogTask.join();

    std::lock_guard<std::mutex> outputLock(outputMutex);
    std::cout << "Simulator stopped.\n";

    return 0;
}
