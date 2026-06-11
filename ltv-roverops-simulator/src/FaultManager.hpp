#pragma once

#include "Rover.hpp"

#include <string>
#include <vector>

namespace roverops {

class FaultManager {
public:
    void evaluate(Rover& rover);
    bool hasActiveFault() const;
    const std::vector<std::string>& activeFaults() const;

private:
    void applyCriticalFault(Rover& rover, RoverFault fault);
    std::vector<std::string> activeFaults_{};
};

}  // namespace roverops
