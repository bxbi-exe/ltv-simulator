#pragma once

#include "RoverState.hpp"

#include <optional>
#include <string>

namespace roverops {

class TelemetryPublisher {
public:
    TelemetryPublisher() = default;
    explicit TelemetryPublisher(std::string log_file_path);

    std::string toJson(const RoverState& state) const;
    std::string publish(const RoverState& state) const;
    void print(const RoverState& state) const;
    bool writeToLog(const RoverState& state) const;

private:
    bool appendToLog(const std::string& json) const;

    std::optional<std::string> log_file_path_{};
};

}  // namespace roverops
