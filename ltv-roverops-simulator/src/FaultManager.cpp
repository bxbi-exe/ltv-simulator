#include "FaultManager.hpp"

#include <algorithm>

namespace roverops {

void FaultManager::evaluate(Rover& rover) {
    activeFaults_.clear();

    const auto state = rover.getState();

    if (state.battery_percent < 10.0 || hasFault(state, RoverFault::LOW_BATTERY)) {
        applyCriticalFault(rover, RoverFault::LOW_BATTERY);
    }

    if (state.temperature_c > 75.0 || hasFault(state, RoverFault::OVERHEAT)) {
        applyCriticalFault(rover, RoverFault::OVERHEAT);
    }

    if (state.wheel_stall || hasFault(state, RoverFault::WHEEL_STALL)) {
        applyCriticalFault(rover, RoverFault::WHEEL_STALL);
    }

    if ((!state.comms_available && state.mode == RoverMode::MANUAL) ||
        hasFault(state, RoverFault::COMMS_LOSS)) {
        applyCriticalFault(rover, RoverFault::COMMS_LOSS);
    }

    for (const auto fault : rover.getState().active_faults) {
        const std::string faultName = faultToString(fault);
        if (fault != RoverFault::NONE &&
            std::find(activeFaults_.begin(), activeFaults_.end(), faultName) == activeFaults_.end()) {
            activeFaults_.push_back(faultName);
        }
    }
}

bool FaultManager::hasActiveFault() const {
    return !activeFaults_.empty();
}

const std::vector<std::string>& FaultManager::activeFaults() const {
    return activeFaults_;
}

void FaultManager::applyCriticalFault(Rover& rover, RoverFault fault) {
    rover.injectFault(fault);

    RoverState safeState = rover.getState();
    safeState.speed_mps = 0.0;
    safeState.mode = RoverMode::SAFE_MODE;
    rover.setState(safeState);
}

}  // namespace roverops
