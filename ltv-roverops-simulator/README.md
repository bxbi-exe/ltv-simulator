# LTV RoverOps Simulator

A C++17 Lunar Terrain Vehicle-inspired rover operations simulator for practicing flight-software-adjacent design, command handling, telemetry, fault management, and RTOS-style task structure.

## Build

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Run

On Windows with the NMake generator used in this workspace:

```powershell
./build/ltv-roverops-simulator.exe
```

On Linux or inside Docker:

```bash
./build/ltv-roverops-simulator
```

## Docker

The Docker image uses Ubuntu, installs `build-essential`, `cmake`, `git`, and `python3`, then builds the project and runs the test suite during image creation.

```bash
docker compose build
docker compose run simulator
```

Once the simulator starts, enter commands such as:

```text
SET_MODE MANUAL
DRIVE_FORWARD 1.0
STOP
QUIT
```

Telemetry is written to `logs/telemetry.jsonl` when running through Docker Compose. The simulator console stays focused on prompts and command results.
The log is reset at simulator startup.

## Project Shape

- `src/` contains the simulator core.
- `src/rtos/` contains small RTOS-inspired primitives.
- `tests/` contains dependency-free smoke tests using `assert`.
- `ground/` contains a simple telemetry JSON-lines viewer.
- `docs/` contains architecture and interview preparation notes.

## Telemetry Viewer

Monitor Docker telemetry from another terminal:

```bash
docker compose run --rm telemetry-viewer
```

The viewer redraws one live dashboard with the latest sample. Press `Ctrl+C` to stop it.

If you have Python installed locally, you can also run:

```bash
python3 ground/telemetry_viewer.py --file logs/telemetry.jsonl --follow --map --clear
```

Or read telemetry JSON lines from stdin:

```bash
python3 ground/telemetry_viewer.py < telemetry.log
```

Or read a log file and show a simple ASCII map:

```bash
python3 ground/telemetry_viewer.py --file telemetry.log --map
```
