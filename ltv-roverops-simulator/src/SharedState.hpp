#pragma once

#include "RoverState.hpp"

#include <functional>
#include <mutex>

namespace roverops {

class SharedState {
public:
    RoverState get() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return state_;
    }

    void update(const RoverState& state) {
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = state;
    }

    void modify(const std::function<void(RoverState&)>& modifier) {
        std::lock_guard<std::mutex> lock(mutex_);
        modifier(state_);
    }

private:
    mutable std::mutex mutex_;
    RoverState state_{};
};

}  // namespace roverops
