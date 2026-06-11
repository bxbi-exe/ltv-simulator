#include "CommandProcessor.hpp"

#include <cassert>

int main() {
    roverops::CommandProcessor processor;
    roverops::Rover rover;

    auto command = processor.parse("SET_MODE MANUAL");
    assert(command.type == roverops::CommandType::SetMode);
    auto result = processor.execute(command, rover);
    assert(result.success);
    assert(rover.getState().mode == roverops::RoverMode::MANUAL);

    command = processor.parse("DRIVE_FORWARD 3");
    assert(command.type == roverops::CommandType::DriveForward);
    result = processor.execute(command, rover);
    assert(result.success);
    rover.update(1.0);
    assert(rover.getState().x == 3.0);

    command = processor.parse("DRIVE_FORWARD 3.1");
    result = processor.execute(command, rover);
    assert(!result.success);
    assert(!roverops::hasFault(rover.getState(), roverops::RoverFault::INVALID_COMMAND));

    command = processor.parse("INJECT_FAULT WHEEL_STALL");
    result = processor.execute(command, rover);
    assert(result.success);
    assert(roverops::hasFault(rover.getState(), roverops::RoverFault::WHEEL_STALL));

    command = processor.parse("CLEAR_FAULTS");
    result = processor.execute(command, rover);
    assert(result.success);
    assert(!roverops::hasFault(rover.getState(), roverops::RoverFault::WHEEL_STALL));

    command = processor.parse("NOOP");
    assert(command.type == roverops::CommandType::Unknown);
    result = processor.execute(command, rover);
    assert(!result.success);
    assert(roverops::hasFault(rover.getState(), roverops::RoverFault::INVALID_COMMAND));

    roverops::Rover emergencyRover;
    result = processor.process("EMERGENCY_STOP", emergencyRover);
    assert(result.success);
    assert(emergencyRover.getState().mode == roverops::RoverMode::EMERGENCY_STOP);

    result = processor.process("DRIVE_FORWARD 1.0", emergencyRover);
    assert(!result.success);
    assert(emergencyRover.getState().speed_mps == 0.0);
    assert(emergencyRover.getState().mode == roverops::RoverMode::EMERGENCY_STOP);

    return 0;
}
