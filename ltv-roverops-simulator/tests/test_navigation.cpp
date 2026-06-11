#include "Navigation.hpp"

#include <cassert>
#include <cmath>

int main() {
    roverops::Rover rover;
    roverops::Navigation navigation;

    navigation.addWaypoint(2.0, 0.0);
    assert(navigation.hasWaypoints());

    rover.setMode(roverops::RoverMode::AUTONOMOUS);
    navigation.update(rover, 1.0);
    assert(std::abs(rover.getState().x - 1.0) < 0.0001);
    assert(std::abs(rover.getState().y) < 0.0001);
    assert(rover.getState().mode == roverops::RoverMode::AUTONOMOUS);

    navigation.update(rover, 1.0);
    assert(std::abs(rover.getState().x - 2.0) < 0.0001);
    assert(navigation.hasWaypoints());

    navigation.update(rover, 1.0);
    assert(!navigation.hasWaypoints());
    assert(rover.getState().mode == roverops::RoverMode::IDLE);
    assert(rover.getState().speed_mps == 0.0);

    navigation.addWaypoint(0.0, 2.0);
    roverops::Rover turningRover;
    turningRover.setMode(roverops::RoverMode::AUTONOMOUS);
    navigation.update(turningRover, 1.0);
    assert(std::abs(turningRover.getState().heading_deg - 45.0) < 0.0001);

    navigation.clearWaypoints();
    assert(!navigation.hasWaypoints());

    return 0;
}
