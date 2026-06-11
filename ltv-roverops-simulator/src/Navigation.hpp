#pragma once

#include "Rover.hpp"

#include <deque>

namespace roverops {

struct Waypoint {
    double x{0.0};
    double y{0.0};
};

class Navigation {
public:
    void addWaypoint(double x, double y);
    void clearWaypoints();
    bool hasWaypoints() const;
    void update(Rover& rover, double dt_seconds);

private:
    std::deque<Waypoint> waypoints_{};
};

}  // namespace roverops
