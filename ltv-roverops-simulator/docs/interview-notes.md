# Interview Notes

This project is designed to support discussion around:

- C++17 class design and ownership.
- CMake-based Linux development.
- Command parsing and validation.
- Telemetry state modeling.
- Fault detection, isolation, and recovery thinking.
- RTOS-inspired periodic tasks, queues, and watchdogs.
- Docker-based repeatable builds.
- Aerospace tradeoffs: determinism, testability, observability, and graceful degradation.

Useful talking point: this simulator separates command interpretation from rover state mutation, which keeps validation, state transitions, and test coverage easier to reason about.
