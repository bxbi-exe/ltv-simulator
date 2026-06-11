#include "Rover.hpp"

#include <algorithm>
#include <cmath>

namespace roverops {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kMinimumTemperatureC = -80.0;
constexpr double kMovingBatteryDrainPercentPerSecond = 0.08;
constexpr double kIdleBatteryDrainPercentPerSecond = 0.01;
constexpr double kMovingHeatCPerSecond = 0.15;
constexpr double kCoolingCPerSecond = 0.05;

double clampBattery(double battery_percent) {
    return std::clamp(battery_percent, 0.0, 100.0);
}

double clampTemperature(double temperature_c) {
    return std::max(temperature_c, kMinimumTemperatureC);
}

bool canMove(const RoverState& state) {
    return state.mode != RoverMode::SAFE_MODE && state.mode != RoverMode::EMERGENCY_STOP &&
           state.active_faults.empty() && state.battery_percent > 0.0;
}

}  // namespace

const RoverState& Rover::getState() const {
    return state_;
}

void Rover::setState(const RoverState& state) {
    state_ = state;
    state_.battery_percent = clampBattery(state_.battery_percent);
    state_.temperature_c = clampTemperature(state_.temperature_c);
}

void Rover::setMode(RoverMode mode) {
    if (!state_.active_faults.empty() && mode != RoverMode::SAFE_MODE &&
        mode != RoverMode::EMERGENCY_STOP) {
        return;
    }
    state_.mode = mode;
}

void Rover::driveForward(double speed_mps) {
    if (!canMove(state_)) {
        state_.speed_mps = 0.0;
        return;
    }

    if (state_.mode == RoverMode::IDLE) {
        state_.mode = RoverMode::MANUAL;
    }

    state_.speed_mps = std::max(0.0, speed_mps);
}

void Rover::turn(double angle_deg) {
    state_.heading_deg = std::fmod(state_.heading_deg + angle_deg, 360.0);
    if (state_.heading_deg < 0.0) {
        state_.heading_deg += 360.0;
    }
}

void Rover::stop() {
    state_.speed_mps = 0.0;
    if (state_.mode == RoverMode::MANUAL || state_.mode == RoverMode::AUTONOMOUS) {
        state_.mode = RoverMode::IDLE;
    }
}

void Rover::emergencyStop() {
    state_.speed_mps = 0.0;
    state_.mode = RoverMode::EMERGENCY_STOP;
}

void Rover::injectFault(RoverFault fault) {
    addFault(state_, fault);

    if (fault != RoverFault::NONE) {
        state_.speed_mps = 0.0;
        state_.mode = RoverMode::SAFE_MODE;
    }
}

void Rover::clearFaults() {
    roverops::clearFaults(state_);
}

void Rover::update(double dt_seconds) {
    const double dt = std::max(0.0, dt_seconds);

    if (state_.mode == RoverMode::SAFE_MODE || state_.mode == RoverMode::EMERGENCY_STOP) {
        state_.speed_mps = 0.0;
    }

    const bool moving = state_.speed_mps > 0.0;
    if (moving) {
        const double heading_rad = state_.heading_deg * kPi / 180.0;
        state_.x += std::cos(heading_rad) * state_.speed_mps * dt;
        state_.y += std::sin(heading_rad) * state_.speed_mps * dt;
    }

    const double batteryDrain = (moving ? kMovingBatteryDrainPercentPerSecond
                                        : kIdleBatteryDrainPercentPerSecond) *
                                dt;
    state_.battery_percent = clampBattery(state_.battery_percent - batteryDrain);

    if (moving) {
        state_.temperature_c += kMovingHeatCPerSecond * dt;
    } else {
        state_.temperature_c -= kCoolingCPerSecond * dt;
    }
    state_.temperature_c = clampTemperature(state_.temperature_c);

    if (state_.battery_percent <= 0.0) {
        state_.speed_mps = 0.0;
    }
}

}  // namespace roverops
