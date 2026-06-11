#!/usr/bin/env python3

"""Ground telemetry viewer for LTV RoverOps Simulator JSON lines."""

from __future__ import annotations

import argparse
import json
import os
import sys
import time
from collections.abc import Iterable, Iterator
from typing import Any, TextIO


def telemetry_lines(source: TextIO) -> Iterator[dict[str, Any]]:
    for line_number, line in enumerate(source, start=1):
        line = line.strip()
        if not line:
            continue

        try:
            value = json.loads(line)
        except json.JSONDecodeError as exc:
            print(f"Skipping line {line_number}: invalid JSON ({exc})", file=sys.stderr)
            continue

        if not isinstance(value, dict):
            print(f"Skipping line {line_number}: expected JSON object", file=sys.stderr)
            continue

        yield value


def follow_file(path: str, from_start: bool, poll_seconds: float = 0.25) -> Iterator[dict[str, Any]]:
    line_number = 0

    while not os.path.exists(path):
        print(f"Waiting for telemetry log: {path}", file=sys.stderr)
        time.sleep(1.0)

    with open(path, "r", encoding="utf-8") as log_file:
        if not from_start:
            log_file.seek(0, os.SEEK_END)

        while True:
            line = log_file.readline()
            if not line:
                time.sleep(poll_seconds)
                continue

            line_number += 1
            line = line.strip()
            if not line:
                continue

            try:
                value = json.loads(line)
            except json.JSONDecodeError as exc:
                print(f"Skipping line {line_number}: invalid JSON ({exc})", file=sys.stderr)
                continue

            if not isinstance(value, dict):
                print(f"Skipping line {line_number}: expected JSON object", file=sys.stderr)
                continue

            yield value


def format_faults(faults: Any) -> str:
    if isinstance(faults, list) and faults:
        return ", ".join(str(fault) for fault in faults)
    return "CLEAR"


def format_number(value: Any, width: int = 7, precision: int = 2) -> str:
    try:
        return f"{float(value):{width}.{precision}f}"
    except (TypeError, ValueError):
        return f"{'n/a':>{width}}"


def print_display(sample: dict[str, Any], show_map: bool, clear_screen: bool) -> None:
    if clear_screen:
        print("\033[2J\033[H", end="")

    mode = sample.get("mode", "UNKNOWN")
    faults = format_faults(sample.get("active_faults", []))

    print("=" * 62)
    print(f"Mode: {mode}")
    print(
        "Position: "
        f"x={format_number(sample.get('x'))} m  "
        f"y={format_number(sample.get('y'))} m  "
        f"heading={format_number(sample.get('heading_deg'))} deg"
    )
    print(
        "Motion:   "
        f"speed={format_number(sample.get('speed_mps'))} m/s"
    )
    print(
        "Health:   "
        f"battery={format_number(sample.get('battery_percent'))}%  "
        f"temp={format_number(sample.get('temperature_c'))} C"
    )
    print(f"Faults:   {faults}")

    if show_map:
        print()
        print_ascii_map(sample)


def print_ascii_map(sample: dict[str, Any], size: int = 21, scale_meters: float = 1.0) -> None:
    try:
        x = float(sample.get("x", 0.0))
        y = float(sample.get("y", 0.0))
    except (TypeError, ValueError):
        print("Map unavailable: invalid rover position")
        return

    center = size // 2
    col = round(center + x / scale_meters)
    row = round(center - y / scale_meters)
    col = max(0, min(size - 1, col))
    row = max(0, min(size - 1, row))

    for r in range(size):
        cells = []
        for c in range(size):
            if r == row and c == col:
                cells.append("R")
            elif r == center and c == center:
                cells.append("+")
            elif r == center:
                cells.append("-")
            elif c == center:
                cells.append("|")
            else:
                cells.append(".")
        print("".join(cells))


def run(samples: Iterable[dict[str, Any]], show_map: bool, clear_screen: bool) -> int:
    count = 0
    for sample in samples:
        print_display(sample, show_map, clear_screen)
        sys.stdout.flush()
        count += 1

    if count == 0:
        print("No telemetry samples received.", file=sys.stderr)
        return 1

    return 0


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="View LTV RoverOps telemetry JSON lines.")
    parser.add_argument(
        "--file",
        "-f",
        help="Telemetry log file to read. Reads stdin when omitted.",
    )
    parser.add_argument(
        "--map",
        action="store_true",
        help="Show a simple ASCII map of rover x/y position.",
    )
    parser.add_argument(
        "--follow",
        action="store_true",
        help="Keep watching a telemetry log file for new JSON lines.",
    )
    parser.add_argument(
        "--from-start",
        action="store_true",
        help="With --follow, replay existing log lines before watching for new ones.",
    )
    parser.add_argument(
        "--clear",
        action="store_true",
        help="Clear and redraw the display for each telemetry sample.",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    if args.file:
        if args.follow:
            return run(follow_file(args.file, args.from_start), args.map, args.clear)

        with open(args.file, "r", encoding="utf-8") as log_file:
            return run(telemetry_lines(log_file), args.map, args.clear)

    return run(telemetry_lines(sys.stdin), args.map, args.clear)


if __name__ == "__main__":
    raise SystemExit(main())
