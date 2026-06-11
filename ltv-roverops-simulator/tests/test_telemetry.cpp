#include "TelemetryPublisher.hpp"

#include <cassert>
#include <string>

int main() {
    roverops::RoverState state;
    state.mode = roverops::RoverMode::AUTONOMOUS;
    state.x = 1.25;
    state.y = -2.5;
    state.heading_deg = 90.0;
    state.speed_mps = 1.0;
    state.battery_percent = 88.5;
    state.temperature_c = 32.25;
    state.comms_available = false;
    state.wheel_stall = true;
    roverops::addFault(state, roverops::RoverFault::COMMS_LOSS);
    roverops::addFault(state, roverops::RoverFault::WHEEL_STALL);

    roverops::TelemetryPublisher telemetry;
    const std::string json = telemetry.toJson(state);

    assert(json.find("\"timestamp\":") != std::string::npos);
    assert(json.find("\"mode\":\"AUTONOMOUS\"") != std::string::npos);
    assert(json.find("\"x\":1.25") != std::string::npos);
    assert(json.find("\"y\":-2.50") != std::string::npos);
    assert(json.find("\"heading_deg\":90.00") != std::string::npos);
    assert(json.find("\"speed_mps\":1.00") != std::string::npos);
    assert(json.find("\"battery_percent\":88.50") != std::string::npos);
    assert(json.find("\"temperature_c\":32.25") != std::string::npos);
    assert(json.find("\"comms_available\":false") != std::string::npos);
    assert(json.find("\"wheel_stall\":true") != std::string::npos);
    assert(json.find("\"COMMS_LOSS\"") != std::string::npos);
    assert(json.find("\"WHEEL_STALL\"") != std::string::npos);
    assert(telemetry.publish(state).find("\"timestamp\":") != std::string::npos);

    return 0;
}
