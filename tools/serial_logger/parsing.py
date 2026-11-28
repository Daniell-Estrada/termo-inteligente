from __future__ import annotations

from collections import Counter
from dataclasses import dataclass, field

READING_COLUMNS = (
    "t_s",
    "t_in_c",
    "t_out_c",
    "hum_pct",
    "dist_cm",
    "occupancy_pct",
    "door_open",
    "fan_on",
    "locked",
    "alarm",
    "alarm_reason",
    "safe_min_c",
    "safe_max_c",
    "dist_lower_cm",
    "occupancy_upper_pct",
    "occupancy_lower_pct",
)
EVENT_PREFIX = "EVENT,"
LOG_PREFIX = "LOG,"
RESULT_PREFIX = "RESULT,"


@dataclass(frozen=True)
class Reading:
    values: dict[str, str]

    @property
    def uptime_s(self) -> int:
        return int(self.values["t_s"])

    @property
    def inside_c(self) -> float | None:
        raw = self.values["t_in_c"]
        return float(raw) if raw else None

    @property
    def alarm_reason(self) -> str:
        return self.values["alarm_reason"]

    @property
    def safe_band_c(self) -> tuple[float, float]:
        return float(self.values["safe_min_c"]), float(self.values["safe_max_c"])


@dataclass(frozen=True)
class Event:
    uptime_s: int
    type: str
    detail: str


@dataclass(frozen=True)
class Log:
    text: str


@dataclass(frozen=True)
class Header:
    pass


Line = Reading | Event | Log | Header | None


def parse_line(line: str) -> Line:
    text = line.strip()
    if not text:
        return None
    if text == ",".join(READING_COLUMNS):
        return Header()
    if text.startswith(EVENT_PREFIX):
        parts = text.split(",", 3)
        if len(parts) < 3 or not parts[1].isdigit():
            return None
        return Event(int(parts[1]), parts[2], parts[3] if len(parts) > 3 else "")
    if text.startswith((LOG_PREFIX, RESULT_PREFIX)):
        return Log(text)
    fields = text.split(",")
    if len(fields) != len(READING_COLUMNS) or not fields[0].isdigit():
        return None
    return Reading(dict(zip(READING_COLUMNS, fields)))


@dataclass
class Summary:
    band_override_c: tuple[float, float] | None = None
    readings: int = 0
    observed_s: float = 0.0
    in_range_s: float = 0.0
    min_c: float | None = None
    max_c: float | None = None
    first_uptime_s: int | None = None
    last_uptime_s: int | None = None
    last_band_c: tuple[float, float] | None = None
    events: Counter[str] = field(default_factory=Counter)
    _previous: Reading | None = None

    def add_reading(self, reading: Reading) -> None:
        self.readings += 1
        if self.first_uptime_s is None:
            self.first_uptime_s = reading.uptime_s
        self.last_uptime_s = reading.uptime_s
        self.last_band_c = self.band_override_c or reading.safe_band_c
        celsius = reading.inside_c
        if celsius is not None:
            self.min_c = celsius if self.min_c is None else min(self.min_c, celsius)
            self.max_c = celsius if self.max_c is None else max(self.max_c, celsius)
        previous = self._previous
        if previous is not None and reading.uptime_s > previous.uptime_s:
            elapsed = reading.uptime_s - previous.uptime_s
            self.observed_s += elapsed
            if self._in_range(previous):
                self.in_range_s += elapsed
        self._previous = reading

    def add_event(self, event: Event) -> None:
        self.events[event.type] += 1

    def _in_range(self, reading: Reading) -> bool:
        celsius = reading.inside_c
        low, high = self.band_override_c or reading.safe_band_c
        return celsius is not None and low <= celsius <= high

    @property
    def in_range_pct(self) -> float | None:
        if self.observed_s <= 0:
            return None
        return self.in_range_s * 100.0 / self.observed_s

    @property
    def duration_s(self) -> int:
        if self.first_uptime_s is None or self.last_uptime_s is None:
            return 0
        return self.last_uptime_s - self.first_uptime_s
