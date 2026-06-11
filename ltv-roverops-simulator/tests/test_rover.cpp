#include "Rover.hpp"

#include <cassert>
#include <cmath>

int main() {
    roverops::Rover rover;

    assert(rover.getState().mode == roverops::RoverMode::IDLE);
    assert(rover.getState().speed_mps == 0.0);
    assert(rover.getState().battery_percent == 100.0);
    assert(rover.getState().temperature_c >= 0.0);
    assert(rover.getState().comms_available);
    assert(rover.getState().active_faults.empty());

    rover.driveForward(2.0);
    assert(rover.getState().mode == roverops::RoverMode::MANUAL);
    assert(rover.getState().speed_mps == 2.0);

    rover.update(5.0);
    assert(rover.getState().x == 10.0);
    assert(rover.getState().battery_percent < 100.0);
    assert(rover.getState().temperature_c > 20.0);

    rover.turn(90.0);
    rover.update(1.0);
    assert(std::abs(rover.getState().y - 2.0) < 0.0001);

    rover.stop();
    assert(rover.getState().speed_mps == 0.0);
    assert(rover.getState().mode == roverops::RoverMode::IDLE);

    rover.emergencyStop();
    rover.driveForward(1.0);
    rover.update(1.0);
    assert(rover.getState().mode == roverops::RoverMode::EMERGENCY_STOP);
    assert(rover.getState().speed_mps == 0.0);

    return 0;
}
