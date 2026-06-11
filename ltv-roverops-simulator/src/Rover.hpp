#pragma once

#include "RoverState.hpp"

namespace roverops {

class Rover {
public:
    const RoverState& getState() const;
    void setState(const RoverState& state);
    void setMode(RoverMode mode);
    void driveForward(double speed_mps);
    void turn(double angle_deg);
    void stop();
    void emergencyStop();
    void injectFault(RoverFault fault);
    void clearFaults();
    void update(double dt_seconds);

private:
    RoverState state_{};
};

}  // namespace roverops
