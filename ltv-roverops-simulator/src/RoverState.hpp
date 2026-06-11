#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace roverops {

enum class RoverMode {
    IDLE,
    MANUAL,
    AUTONOMOUS,
    SAFE_MODE,
    EMERGENCY_STOP
};

enum class RoverFault {
    NONE,
    LOW_BATTERY,
    OVERHEAT,
    WHEEL_STALL,
    COMMS_LOSS,
    INVALID_COMMAND,
    WATCHDOG_TIMEOUT
};

struct RoverState {
    double x{0.0};
    double y{0.0};
    double heading_deg{0.0};
    double speed_mps{0.0};
    double battery_percent{100.0};
    double temperature_c{20.0};
    bool wheel_stall{false};
    bool comms_available{true};
    RoverMode mode{RoverMode::IDLE};
    std::vector<RoverFault> active_faults{};
};

inline const char* modeToString(RoverMode mode) {
    switch (mode) {
        case RoverMode::IDLE:
            return "IDLE";
        case RoverMode::MANUAL:
            return "MANUAL";
        case RoverMode::AUTONOMOUS:
            return "AUTONOMOUS";
        case RoverMode::SAFE_MODE:
            return "SAFE_MODE";
        case RoverMode::EMERGENCY_STOP:
            return "EMERGENCY_STOP";
    }
    return "UNKNOWN";
}

inline const char* faultToString(RoverFault fault) {
    switch (fault) {
        case RoverFault::NONE:
            return "NONE";
        case RoverFault::LOW_BATTERY:
            return "LOW_BATTERY";
        case RoverFault::OVERHEAT:
            return "OVERHEAT";
        case RoverFault::WHEEL_STALL:
            return "WHEEL_STALL";
        case RoverFault::COMMS_LOSS:
            return "COMMS_LOSS";
        case RoverFault::INVALID_COMMAND:
            return "INVALID_COMMAND";
        case RoverFault::WATCHDOG_TIMEOUT:
            return "WATCHDOG_TIMEOUT";
    }
    return "UNKNOWN";
}

inline bool hasFault(const RoverState& state, RoverFault fault) {
    return std::find(state.active_faults.begin(), state.active_faults.end(), fault) !=
           state.active_faults.end();
}

inline void addFault(RoverState& state, RoverFault fault) {
    if (fault == RoverFault::NONE || hasFault(state, fault)) {
        return;
    }

    state.active_faults.push_back(fault);
}

inline void clearFaults(RoverState& state) {
    state.active_faults.clear();
}

}  // namespace roverops
