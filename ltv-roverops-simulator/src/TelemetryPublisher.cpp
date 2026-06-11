#include "TelemetryPublisher.hpp"

#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <utility>

namespace roverops {

namespace {

long long timestampMs() {
    const auto now = std::chrono::system_clock::now();
    const auto epoch = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(epoch).count();
}

}  // namespace

TelemetryPublisher::TelemetryPublisher(std::string log_file_path)
    : log_file_path_(std::move(log_file_path)) {}

std::string TelemetryPublisher::toJson(const RoverState& state) const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    out << "{";
    out << "\"timestamp\":" << timestampMs() << ",";
    out << "\"mode\":\"" << modeToString(state.mode) << "\",";
    out << "\"x\":" << state.x << ",";
    out << "\"y\":" << state.y << ",";
    out << "\"heading_deg\":" << state.heading_deg << ",";
    out << "\"speed_mps\":" << state.speed_mps << ",";
    out << "\"battery_percent\":" << state.battery_percent << ",";
    out << "\"temperature_c\":" << state.temperature_c << ",";
    out << "\"comms_available\":" << (state.comms_available ? "true" : "false") << ",";
    out << "\"wheel_stall\":" << (state.wheel_stall ? "true" : "false") << ",";
    out << "\"active_faults\":[";

    for (std::size_t i = 0; i < state.active_faults.size(); ++i) {
        if (i > 0) {
            out << ",";
        }
        out << "\"" << faultToString(state.active_faults[i]) << "\"";
    }

    out << "]}";
    return out.str();
}

std::string TelemetryPublisher::publish(const RoverState& state) const {
    const auto json = toJson(state);
    if (log_file_path_) {
        appendToLog(json);
    }
    return json;
}

void TelemetryPublisher::print(const RoverState& state) const {
    std::cout << publish(state) << '\n';
}

bool TelemetryPublisher::writeToLog(const RoverState& state) const {
    return appendToLog(toJson(state));
}

bool TelemetryPublisher::appendToLog(const std::string& json) const {
    if (!log_file_path_) {
        return false;
    }

    std::ofstream log(*log_file_path_, std::ios::app);
    if (!log) {
        return false;
    }

    log << json << '\n';
    return true;
}

}  // namespace roverops
