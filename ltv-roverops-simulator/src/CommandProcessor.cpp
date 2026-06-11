#include "CommandProcessor.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

namespace roverops {

namespace {

std::string upper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return value;
}

}  // namespace

Command CommandProcessor::parse(const std::string& raw) const {
    std::istringstream stream(raw);
    std::string verb;
    stream >> verb;

    Command command;
    command.raw = raw;

    const auto normalized = upper(verb);
    if (normalized == "DRIVE_FORWARD") {
        command.type = CommandType::DriveForward;
        if (!(stream >> command.numeric_value_1)) {
            command.type = CommandType::Unknown;
        }
    } else if (normalized == "TURN") {
        command.type = CommandType::Turn;
        if (!(stream >> command.numeric_value_1)) {
            command.type = CommandType::Unknown;
        }
    } else if (normalized == "STOP") {
        command.type = CommandType::Stop;
    } else if (normalized == "SET_MODE") {
        command.type = CommandType::SetMode;
        stream >> command.string_value;
        command.string_value = upper(command.string_value);
        if (command.string_value != "MANUAL" && command.string_value != "AUTONOMOUS" &&
            command.string_value != "IDLE") {
            command.type = CommandType::Unknown;
        }
    } else if (normalized == "ADD_WAYPOINT") {
        command.type = CommandType::AddWaypoint;
        if (!(stream >> command.numeric_value_1 >> command.numeric_value_2)) {
            command.type = CommandType::Unknown;
        }
    } else if (normalized == "RETURN_TO_BASE") {
        command.type = CommandType::ReturnToBase;
    } else if (normalized == "EMERGENCY_STOP") {
        command.type = CommandType::EmergencyStop;
    } else if (normalized == "INJECT_FAULT") {
        command.type = CommandType::InjectFault;
        stream >> command.string_value;
        command.string_value = upper(command.string_value);
        if (parseFault(command.string_value) == RoverFault::NONE) {
            command.type = CommandType::Unknown;
        }
    } else if (normalized == "CLEAR_FAULTS") {
        command.type = CommandType::ClearFaults;
    }

    return command;
}

CommandResult CommandProcessor::execute(const Command& command, Rover& rover) const {
    const auto validation = validate(command, rover);
    if (!validation.success) {
        if (command.type == CommandType::Unknown) {
            rover.injectFault(RoverFault::INVALID_COMMAND);
        }
        return validation;
    }

    switch (command.type) {
        case CommandType::DriveForward:
            rover.driveForward(command.numeric_value_1);
            return {true, "Drive command accepted"};
        case CommandType::Turn:
            rover.turn(command.numeric_value_1);
            return {true, "Turn command accepted"};
        case CommandType::SetMode:
            rover.setMode(parseMode(command.string_value));
            return {true, "Mode command accepted"};
        case CommandType::AddWaypoint:
            return {true, "Waypoint accepted"};
        case CommandType::ReturnToBase: {
            const auto& state = rover.getState();
            const double headingToBase = std::atan2(-state.y, -state.x) * 180.0 / 3.14159265358979323846;
            rover.turn(headingToBase - state.heading_deg);
            rover.setMode(RoverMode::AUTONOMOUS);
            return {true, "Return-to-base command accepted"};
        }
        case CommandType::EmergencyStop:
            rover.emergencyStop();
            return {true, "Emergency stop engaged"};
        case CommandType::InjectFault:
            rover.injectFault(parseFault(command.string_value));
            return {true, "Fault injected"};
        case CommandType::ClearFaults:
            rover.clearFaults();
            return {true, "Faults cleared"};
        case CommandType::Stop:
            rover.stop();
            return {true, "Stop command accepted"};
        case CommandType::Unknown:
            rover.injectFault(RoverFault::INVALID_COMMAND);
            return {false, "Invalid command"};
    }

    return {false, "Unhandled command"};
}

CommandResult CommandProcessor::process(const std::string& raw, Rover& rover) const {
    return execute(parse(raw), rover);
}

RoverMode CommandProcessor::parseMode(const std::string& value) const {
    const auto normalized = upper(value);
    if (normalized == "MANUAL") {
        return RoverMode::MANUAL;
    }
    if (normalized == "AUTONOMOUS") {
        return RoverMode::AUTONOMOUS;
    }
    return RoverMode::IDLE;
}

RoverFault CommandProcessor::parseFault(const std::string& value) const {
    const auto normalized = upper(value);
    if (normalized == "WHEEL_STALL") {
        return RoverFault::WHEEL_STALL;
    }
    if (normalized == "COMMS_LOSS") {
        return RoverFault::COMMS_LOSS;
    }
    if (normalized == "OVERHEAT") {
        return RoverFault::OVERHEAT;
    }
    if (normalized == "LOW_BATTERY") {
        return RoverFault::LOW_BATTERY;
    }
    return RoverFault::NONE;
}

CommandResult CommandProcessor::validate(const Command& command, const Rover& rover) const {
    const auto& state = rover.getState();
    const bool motionCommand = command.type == CommandType::DriveForward ||
                               command.type == CommandType::Turn ||
                               command.type == CommandType::ReturnToBase;

    if (command.type == CommandType::Unknown) {
        return {false, "Invalid command"};
    }

    if (command.type == CommandType::DriveForward && command.numeric_value_1 > 3.0) {
        return {false, "DRIVE_FORWARD exceeds 3.0 m/s safety limit"};
    }

    if (motionCommand && state.mode == RoverMode::EMERGENCY_STOP) {
        return {false, "Motion rejected in EMERGENCY_STOP"};
    }

    if (motionCommand && state.battery_percent < 10.0) {
        return {false, "Motion rejected below 10% battery"};
    }

    if (motionCommand && state.mode == RoverMode::SAFE_MODE) {
        return {false, "Motion rejected in SAFE_MODE"};
    }

    if (command.type == CommandType::SetMode && !state.active_faults.empty()) {
        return {false, "Mode change rejected while faults are active"};
    }

    return {true, "Command accepted"};
}

}  // namespace roverops
