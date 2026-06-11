#include "Command.hpp"
#include "rtos/MessageQueue.hpp"

#include <cassert>
#include <chrono>
#include <string>
#include <thread>

int main() {
    roverops::rtos::MessageQueue<std::string> queue;

    assert(queue.empty());
    assert(queue.size() == 0);

    queue.push("DRIVE_FORWARD 1.0");
    assert(!queue.empty());
    assert(queue.size() == 1);

    std::string value;
    assert(queue.tryPop(value));
    assert(value == "DRIVE_FORWARD 1.0");
    assert(queue.empty());
    assert(!queue.tryPop(value));

    std::thread producer([&queue]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        queue.push("STOP");
    });

    value = queue.waitPop();
    producer.join();

    assert(value == "STOP");
    assert(queue.empty());

    roverops::rtos::MessageQueue<roverops::Command> commandQueue;
    roverops::Command command;
    command.type = roverops::CommandType::EmergencyStop;
    command.raw = "EMERGENCY_STOP";
    commandQueue.push(command);

    const auto popped = commandQueue.waitPop();
    assert(popped.type == roverops::CommandType::EmergencyStop);
    assert(popped.raw == "EMERGENCY_STOP");

    return 0;
}
