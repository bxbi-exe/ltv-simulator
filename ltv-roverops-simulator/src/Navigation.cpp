#include "Navigation.hpp"

#include <algorithm>
#include <cmath>

namespace roverops {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kWaypointArrivalMeters = 0.5;
constexpr double kAutonomousSpeedMps = 1.0;
constexpr double kTurnRateDegPerSecond = 45.0;

double normalizeAngle(double angle_deg) {
    while (angle_deg > 180.0) {
        angle_deg -= 360.0;
    }

    while (angle_deg < -180.0) {
        angle_deg += 360.0;
    }

    return angle_deg;
}

}  // namespace

void Navigation::addWaypoint(double x, double y) {
    waypoints_.push_back(Waypoint{x, y});
}

void Navigation::clearWaypoints() {
    waypoints_.clear();
}

bool Navigation::hasWaypoints() const {
    return !waypoints_.empty();
}

void Navigation::update(Rover& rover, double dt_seconds) {
    const double dt = std::max(0.0, dt_seconds);
    const auto state = rover.getState();

    if (state.mode != RoverMode::AUTONOMOUS) {
        return;
    }

    if (waypoints_.empty()) {
        rover.stop();
        return;
    }

    const auto& waypoint = waypoints_.front();
    const double dx = waypoint.x - state.x;
    const double dy = waypoint.y - state.y;
    const double distance = std::hypot(dx, dy);

    if (distance < kWaypointArrivalMeters) {
        waypoints_.pop_front();

        RoverState stopped = rover.getState();
        stopped.speed_mps = 0.0;
        stopped.mode = waypoints_.empty() ? RoverMode::IDLE : RoverMode::AUTONOMOUS;
        rover.setState(stopped);
        return;
    }

    const double desiredHeadingDeg = std::atan2(dy, dx) * 180.0 / kPi;
    const double headingErrorDeg = normalizeAngle(desiredHeadingDeg - state.heading_deg);
    const double maxTurnDeg = kTurnRateDegPerSecond * dt;
    const double turnCommandDeg = std::clamp(headingErrorDeg, -maxTurnDeg, maxTurnDeg);

    rover.turn(turnCommandDeg);
    rover.driveForward(kAutonomousSpeedMps);
    rover.update(dt);
}

}  // namespace roverops
