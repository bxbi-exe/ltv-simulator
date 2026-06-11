#pragma once

#include <string>

namespace roverops {

enum class CommandType {
    DriveForward,
    Turn,
    Stop,
    SetMode,
    AddWaypoint,
    ReturnToBase,
    EmergencyStop,
    InjectFault,
    ClearFaults,
    Unknown
};

struct Command {
    CommandType type{CommandType::Unknown};
    double numeric_value_1{0.0};
    double numeric_value_2{0.0};
    std::string string_value{};
    std::string raw{};
};

struct CommandResult {
    bool success{false};
    std::string message{};
};

}  // namespace roverops
