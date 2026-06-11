#include "FaultManager.hpp"
#include "Rover.hpp"

#include <cassert>

namespace {

void assertFaultForcesSafeMode(roverops::Rover& rover,
                               roverops::FaultManager& faults,
                               roverops::RoverFault expectedFault) {
    faults.evaluate(rover);
    assert(roverops::hasFault(rover.getState(), expectedFault));
    assert(rover.getState().mode == roverops::RoverMode::SAFE_MODE);
    assert(rover.getState().speed_mps == 0.0);
}

}  // namespace

int main() {
    roverops::Rover rover;
    roverops::FaultManager faults;

    faults.evaluate(rover);
    assert(!faults.hasActiveFault());

    auto state = rover.getState();
    state.battery_percent = 9.9;
    rover.setState(state);
    assertFaultForcesSafeMode(rover, faults, roverops::RoverFault::LOW_BATTERY);
    assert(faults.hasActiveFault());
    assert(!faults.activeFaults().empty());

    rover.injectFault(roverops::RoverFault::WATCHDOG_TIMEOUT);
    assert(rover.getState().mode == roverops::RoverMode::SAFE_MODE);
    assert(roverops::hasFault(rover.getState(), roverops::RoverFault::WATCHDOG_TIMEOUT));

    rover.clearFaults();
    assert(!roverops::hasFault(rover.getState(), roverops::RoverFault::WATCHDOG_TIMEOUT));

    state = rover.getState();
    state.mode = roverops::RoverMode::MANUAL;
    state.speed_mps = 1.0;
    state.battery_percent = 100.0;
    state.temperature_c = 76.0;
    state.comms_available = true;
    state.wheel_stall = false;
    rover.setState(state);
    assertFaultForcesSafeMode(rover, faults, roverops::RoverFault::OVERHEAT);

    rover.clearFaults();

    state = rover.getState();
    state.mode = roverops::RoverMode::MANUAL;
    state.speed_mps = 1.0;
    state.battery_percent = 100.0;
    state.temperature_c = 20.0;
    state.wheel_stall = true;
    state.comms_available = true;
    rover.setState(state);
    assertFaultForcesSafeMode(rover, faults, roverops::RoverFault::WHEEL_STALL);

    rover.clearFaults();

    state = rover.getState();
    state.mode = roverops::RoverMode::MANUAL;
    state.speed_mps = 1.0;
    state.battery_percent = 100.0;
    state.temperature_c = 20.0;
    state.wheel_stall = false;
    state.comms_available = false;
    rover.setState(state);
    assertFaultForcesSafeMode(rover, faults, roverops::RoverFault::COMMS_LOSS);

    const auto faultCount = rover.getState().active_faults.size();
    faults.evaluate(rover);
    assert(rover.getState().active_faults.size() == faultCount);

    return 0;
}
