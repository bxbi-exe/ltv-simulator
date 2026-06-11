# Architecture

The LTV RoverOps Simulator is organized around a small set of flight-software-inspired components:

- `Rover` owns rover state and applies validated actions.
- `CommandProcessor` parses and dispatches ground commands.
- `Navigation` computes simple movement updates.
- `FaultManager` evaluates rover health and tracks active faults.
- `TelemetryPublisher` formats rover state for ground visibility.
- `rtos/` contains minimal primitives that model periodic tasks, message queues, and watchdog timers.

The current implementation is intentionally small, but the boundaries are ready for future work such as autonomous route planning, terrain maps, command logs, and threaded task execution.
