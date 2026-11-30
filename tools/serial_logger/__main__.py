from __future__ import annotations

import argparse
import csv
import sys
import threading
import time
from datetime import datetime
from pathlib import Path

import serial

from . import text_es as text
from .parsing import READING_COLUMNS, Event, Log, Reading, Summary, parse_line

DEFAULT_PORT = "/dev/ttyUSB0"
DEFAULT_BAUD = 115200
DEFAULT_OUTPUT = Path(__file__).resolve().parents[2] / "data"
RESET_PULSE_S = 0.1


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=text.DESCRIPTION)
    parser.add_argument("test", help=text.HELP_TEST)
    parser.add_argument("--port", default=DEFAULT_PORT, help=text.HELP_PORT)
    parser.add_argument("--baud", type=int, default=DEFAULT_BAUD, help=text.HELP_BAUD)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUTPUT, help=text.HELP_OUT)
    parser.add_argument("--minutes", type=float, help=text.HELP_MINUTES)
    parser.add_argument("--reset", action="store_true", help=text.HELP_RESET)
    parser.add_argument("--min", type=float, dest="safe_min", help=text.HELP_MIN)
    parser.add_argument("--max", type=float, dest="safe_max", help=text.HELP_MAX)
    return parser.parse_args()


def open_port(port: str, baud: int, reset: bool) -> serial.Serial:
    connection = serial.Serial()
    connection.port = port
    connection.baudrate = baud
    connection.timeout = 0.2
    connection.open()
    if reset:
        connection.dtr = False
        connection.rts = True
        time.sleep(RESET_PULSE_S)
        connection.rts = False
    return connection


def forward_keyboard(connection: serial.Serial, stop: threading.Event) -> None:
    for line in sys.stdin:
        if stop.is_set():
            return
        message = line.strip()
        if message:
            connection.write((message + "\n").encode())
            print(text.SENT.format(text=message), flush=True)


def describe(reading: Reading) -> str:
    values = reading.values
    alarm = values["alarm_reason"] if values["alarm"] == "1" else ""
    return text.READING.format(
        t_s=values["t_s"],
        t_in=values["t_in_c"] or text.NO_VALUE,
        t_out=values["t_out_c"] or text.NO_VALUE,
        hum=values["hum_pct"] or text.NO_VALUE,
        occ=values["occupancy_pct"],
        fan=text.FAN_ON if values["fan_on"] == "1" else text.FAN_OFF,
        door=text.DOOR_OPEN if values["door_open"] == "1" else text.DOOR_CLOSED,
        alarm=alarm,
    )


def print_summary(
    test: str, summary: Summary, readings_path: Path, events_path: Path
) -> None:
    print()
    print(text.SUMMARY_TITLE.format(test=test))
    print(
        text.SUMMARY_DURATION.format(
            minutes=summary.duration_s / 60, readings=summary.readings
        )
    )
    pct = summary.in_range_pct
    if pct is None:
        print(text.SUMMARY_RANGE_UNKNOWN)
    else:
        low, high = summary.last_band_c or (0.0, 0.0)
        print(text.SUMMARY_RANGE.format(low=low, high=high, pct=pct))
    if summary.min_c is not None and summary.max_c is not None:
        print(text.SUMMARY_MIN_MAX.format(low=summary.min_c, high=summary.max_c))
    if summary.events:
        listed = ", ".join(
            f"{name} x{count}" for name, count in summary.events.most_common()
        )
        print(text.SUMMARY_EVENTS.format(events=listed))
    else:
        print(text.SUMMARY_NO_EVENTS)
    print(
        text.SUMMARY_FILES.format(readings_file=readings_path, events_file=events_path)
    )


def run() -> int:
    arguments = parse_arguments()
    arguments.out.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    base = f"{arguments.test}_{stamp}"
    readings_path = arguments.out / f"{base}_readings.csv"
    events_path = arguments.out / f"{base}_events.csv"
    raw_path = arguments.out / f"{base}_raw.log"
    try:
        connection = open_port(arguments.port, arguments.baud, arguments.reset)
    except serial.SerialException as error:
        print(text.PORT_ERROR.format(port=arguments.port, error=error), file=sys.stderr)
        return 1

    override = None
    if arguments.safe_min is not None and arguments.safe_max is not None:
        override = (arguments.safe_min, arguments.safe_max)
    summary = Summary(band_override_c=override)
    stop = threading.Event()
    threading.Thread(
        target=forward_keyboard, args=(connection, stop), daemon=True
    ).start()
    deadline = time.monotonic() + arguments.minutes * 60 if arguments.minutes else None
    print(
        text.STARTED.format(
            test=arguments.test, port=arguments.port, folder=arguments.out
        )
    )
    print(text.INPUT_HINT)

    with (
        readings_path.open("w", newline="") as readings_file,
        events_path.open("w", newline="") as events_file,
        raw_path.open("w") as raw_file,
    ):
        readings_csv = csv.writer(readings_file)
        events_csv = csv.writer(events_file)
        readings_csv.writerow(("pc_time", *READING_COLUMNS))
        events_csv.writerow(("pc_time", "t_s", "type", "detail"))
        try:
            while deadline is None or time.monotonic() < deadline:
                raw = connection.readline().decode(errors="replace").rstrip()
                if not raw:
                    continue
                now = datetime.now().isoformat(timespec="milliseconds")
                raw_file.write(f"{now} {raw}\n")
                parsed = parse_line(raw)
                if isinstance(parsed, Reading):
                    readings_csv.writerow(
                        (now, *(parsed.values[column] for column in READING_COLUMNS))
                    )
                    readings_file.flush()
                    summary.add_reading(parsed)
                    print(describe(parsed), flush=True)
                elif isinstance(parsed, Event):
                    events_csv.writerow(
                        (now, parsed.uptime_s, parsed.type, parsed.detail)
                    )
                    events_file.flush()
                    summary.add_event(parsed)
                    print(
                        text.EVENT.format(type=parsed.type, detail=parsed.detail),
                        flush=True,
                    )
                elif isinstance(parsed, Log):
                    print(parsed.text, flush=True)
        except KeyboardInterrupt:
            pass
        finally:
            stop.set()
            connection.close()
    print_summary(arguments.test, summary, readings_path, events_path)
    return 0


if __name__ == "__main__":
    sys.exit(run())
