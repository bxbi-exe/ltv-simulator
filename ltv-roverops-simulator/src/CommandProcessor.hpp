#pragma once

#include "Command.hpp"
#include "Rover.hpp"

#include <string>

namespace roverops {

class CommandProcessor {
public:
    Command parse(const std::string& raw) const;
    CommandResult execute(const Command& command, Rover& rover) const;
    CommandResult process(const std::string& raw, Rover& rover) const;

private:
    RoverMode parseMode(const std::string& value) const;
    RoverFault parseFault(const std::string& value) const;
    CommandResult validate(const Command& command, const Rover& rover) const;
};

}  // namespace roverops
