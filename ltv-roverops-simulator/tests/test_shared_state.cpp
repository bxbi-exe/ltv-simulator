#include "SharedState.hpp"

#include <cassert>
#include <thread>
#include <vector>

int main() {
    roverops::SharedState shared;

    auto state = shared.get();
    assert(state.mode == roverops::RoverMode::IDLE);

    state.x = 4.0;
    state.mode = roverops::RoverMode::MANUAL;
    shared.update(state);
    assert(shared.get().x == 4.0);
    assert(shared.get().mode == roverops::RoverMode::MANUAL);

    shared.modify([](roverops::RoverState& mutableState) {
        mutableState.x += 1.0;
        mutableState.battery_percent = 50.0;
    });
    assert(shared.get().x == 5.0);
    assert(shared.get().battery_percent == 50.0);

    std::vector<std::thread> workers;
    for (int i = 0; i < 4; ++i) {
        workers.emplace_back([&shared]() {
            for (int j = 0; j < 100; ++j) {
                shared.modify([](roverops::RoverState& mutableState) {
                    mutableState.y += 1.0;
                });
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    assert(shared.get().y == 400.0);

    return 0;
}
