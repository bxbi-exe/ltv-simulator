Here is a clean summary you can save as a **project context / prompt document for Codex**.

````md
# LTV RoverOps Simulator: Project Context for Codex

## Project Goal

Build a C++ Lunar Terrain Vehicle-inspired rover operations simulator to prepare for a Software Engineer interview with Odyssey Space Research. The role supports software development for the Lunar Terrain Vehicle Services program, which provides a human-class rover for Artemis lunar surface exploration, including crewed and uncrewed autonomous operations.

The project should demonstrate C++, Linux development, RTOS-style architecture, command handling, telemetry, fault detection, autonomous navigation, Docker, Git/GitLab-style workflows, and aerospace software thinking.

## High-Level App Concept

The app is called:

**LTV RoverOps Simulator**

It simulates a simplified lunar rover that can:

- Receive commands
- Update its internal state
- Move across a 2D lunar terrain
- Track battery, thermal state, speed, heading, and position
- Detect faults
- Enter safe mode
- Output telemetry
- Support manual and autonomous waypoint modes
- Demonstrate RTOS-style periodic task scheduling

The goal is not high-fidelity lunar physics. The goal is to show clean software architecture, safety-focused logic, state machines, telemetry, task scheduling, and extensibility toward flight or ground software.

## Core Technologies

Use:

- C++ for the rover simulation core
- Linux development environment
- CMake for build
- Docker for reproducible development
- Git/GitLab-style workflow
- Optional Python for ground dashboard or telemetry viewer
- Unit tests for command validation, fault detection, and rover behavior

## Suggested Repository Structure

```text
ltv-roverops-simulator/
├── CMakeLists.txt
├── Dockerfile
├── docker-compose.yml
├── README.md
├── docs/
│   ├── architecture.md
│   └── interview-notes.md
├── src/
│   ├── main.cpp
│   ├── Rover.hpp
│   ├── Rover.cpp
│   ├── RoverState.hpp
│   ├── Command.hpp
│   ├── CommandProcessor.hpp
│   ├── CommandProcessor.cpp
│   ├── FaultManager.hpp
│   ├── FaultManager.cpp
│   ├── Navigation.hpp
│   ├── Navigation.cpp
│   ├── TelemetryPublisher.hpp
│   ├── TelemetryPublisher.cpp
│   ├── SharedState.hpp
│   └── rtos/
│       ├── PeriodicTask.hpp
│       ├── MessageQueue.hpp
│       └── Watchdog.hpp
├── tests/
│   ├── test_rover.cpp
│   ├── test_commands.cpp
│   └── test_faults.cpp
└── ground/
    └── telemetry_viewer.py
````

## Rover State

The rover should maintain state such as:

* x position
* y position
* heading in degrees
* speed in meters per second
* battery percentage
* temperature
* wheel stall status
* communication status
* current rover mode
* active faults

Example modes:

```cpp
enum class RoverMode {
    IDLE,
    MANUAL,
    AUTONOMOUS,
    SAFE_MODE,
    EMERGENCY_STOP
};
```

Example faults:

```cpp
enum class RoverFault {
    NONE,
    LOW_BATTERY,
    OVERHEAT,
    WHEEL_STALL,
    COMMS_LOSS,
    INVALID_COMMAND
};
```

## Rover Core Responsibilities

The `Rover` class should:

* Own or update the rover state
* Update position based on speed and heading
* Drain battery while moving
* Increase temperature while moving
* Stop in safe mode or emergency stop
* Support drive, turn, stop, and mode change commands

The simulation can use a simple 2D kinematic model:

* Convert heading from degrees to radians
* Update x and y using speed, heading, and delta time
* Avoid complex physics at first

## Command System

Commands should be structured and validated before being applied.

Supported commands:

```text
DRIVE_FORWARD 1.5
TURN 30
STOP
SET_MODE MANUAL
SET_MODE AUTONOMOUS
ADD_WAYPOINT 10 5
RETURN_TO_BASE
EMERGENCY_STOP
INJECT_FAULT WHEEL_STALL
INJECT_FAULT COMMS_LOSS
CLEAR_FAULTS
```

The `CommandProcessor` should:

* Parse commands
* Validate command safety
* Reject unsafe or invalid commands
* Apply valid commands to the rover
* Report invalid commands as faults if appropriate

Safety examples:

* Do not allow driving if battery is critically low
* Do not allow high-speed commands above a configured limit
* Do not allow normal movement in emergency stop
* Stop the rover when faults are active

## Autonomous Navigation

Add simple waypoint navigation.

The `Navigation` module should:

* Store a queue of waypoints
* Calculate distance to the next waypoint
* Calculate desired heading
* Turn toward the waypoint
* Drive forward at safe speed
* Stop when the waypoint is reached
* Continue to the next waypoint

This does not need advanced path planning at first.

## Fault Management

The `FaultManager` should continuously evaluate rover health.

Fault conditions:

| Condition                         | Response                        |
| --------------------------------- | ------------------------------- |
| Battery below 10%                 | Stop and enter safe mode        |
| Temperature above 75°C            | Stop and enter safe mode        |
| Wheel stall detected              | Stop and enter safe mode        |
| Communication loss in manual mode | Stop and enter safe mode        |
| Invalid command                   | Reject command and report fault |

Fault behavior should be deterministic and safety-focused.

## Telemetry

The rover should publish telemetry regularly.

Start with JSON to stdout, then optionally send over UDP/TCP to a dashboard.

Example telemetry:

```json
{
  "timestamp": "2026-06-01T14:03:12Z",
  "mode": "AUTONOMOUS",
  "x": 12.4,
  "y": 7.2,
  "heading_deg": 93.5,
  "speed_mps": 0.8,
  "battery_percent": 71.2,
  "temperature_c": 34.6,
  "faults": []
}
```

## RTOS-Style Architecture

The simulator should demonstrate RTOS-style thinking using Linux threads first.

Instead of one large loop, divide the software into periodic tasks:

| Task            | Frequency | Priority Concept | Purpose                             |
| --------------- | --------: | ---------------: | ----------------------------------- |
| Safety Task     |     50 Hz |          Highest | Detect hazards and force safe mode  |
| Control Task    |     20 Hz |             High | Update rover motion and drive state |
| Navigation Task |      5 Hz |           Medium | Manage autonomous waypoint behavior |
| Command Task    |     10 Hz |           Medium | Process incoming commands           |
| Telemetry Task  |      1 Hz |              Low | Publish rover telemetry             |
| Logger Task     |      1 Hz |           Lowest | Save logs for replay/debugging      |

Implement a reusable `PeriodicTask` class using `std::thread`, `std::chrono`, and `sleep_until`.

## Shared State

Because multiple tasks access rover state, use a `SharedState` wrapper with a mutex.

The shared state should support:

* `get()` for safe read access
* `update()` for replacing state
* `modify()` for safely changing state inside a locked function

This demonstrates thread-safe design.

## Message Queues

Implement a simple thread-safe message queue for commands.

Use it to separate:

* Command input
* Command processing
* Rover state updates

This maps conceptually to RTOS queues.

## Watchdog

Add a watchdog system.

Each task should send a heartbeat after successful execution.

The watchdog should:

* Track last heartbeat time for each task
* Detect stale or failed tasks
* Put the rover into safe mode if a critical task stops responding

Example:

* If `ControlTask` misses heartbeat for more than 200 ms, enter safe mode.

## Timing Metrics

Track task timing performance.

For each task, record:

* Expected period
* Last runtime
* Worst-case runtime
* Missed deadline count

Example telemetry:

```json
{
  "task": "ControlTask",
  "period_ms": 50,
  "last_runtime_ms": 3.2,
  "worst_runtime_ms": 6.7,
  "missed_deadlines": 0
}
```

This demonstrates real-time systems awareness.

## Advanced RTOS Portability

The first version can use Linux threads.

Design the architecture so it could later be ported to:

* Xenomai Linux
* RTEMS
* FreeRTOS
* VxWorks-style concepts

Mapping:

| Linux Simulation   | RTOS Equivalent                            |
| ------------------ | ------------------------------------------ |
| `std::thread`      | RTOS task                                  |
| `std::mutex`       | RTOS mutex/semaphore                       |
| `MessageQueue`     | RTOS queue                                 |
| `sleep_until()`    | `vTaskDelayUntil()` or RTOS periodic delay |
| Watchdog class     | Watchdog task                              |
| PeriodicTask class | Periodic RTOS task                         |

## Minimum Viable Build

Build this first:

1. C++ rover state model
2. Rover class with position, battery, and thermal updates
3. Command processor
4. Manual mode
5. Autonomous waypoint mode
6. Fault manager
7. JSON telemetry output
8. RTOS-style periodic task scheduler
9. Shared state with mutex
10. Message queue
11. Watchdog heartbeat system
12. Unit tests
13. Dockerfile
14. README with architecture and interview talking points

## Interview Talking Point

Use this explanation:

“I built an LTV-inspired rover operations simulator in C++ to model the onboard behavior of a lunar surface mobility system. The simulator maintains rover state, processes validated commands, simulates traverse motion, tracks battery and thermal conditions, detects faults, and publishes telemetry. I structured the software around RTOS-style periodic tasks, including safety, control, navigation, command processing, telemetry, and logging. I also added watchdog heartbeats and task timing metrics to detect missed deadlines. The first version runs on Linux threads, but the architecture is designed to map cleanly to Xenomai, RTEMS, FreeRTOS, or other real-time operating systems.”

## Development Priorities

Prioritize in this order:

1. Correct architecture
2. Clear rover state model
3. Safe command validation
4. Fault detection and safe mode
5. RTOS-style task structure
6. Telemetry
7. Tests
8. Dockerized development
9. Dashboard or visualization

Do not overfocus on visual polish. The core value is aerospace-relevant software architecture.

```
```
