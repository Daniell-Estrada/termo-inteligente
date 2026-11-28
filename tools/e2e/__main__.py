from __future__ import annotations

import itertools
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass
from pathlib import Path

import serial

from . import text_es as text

ROOT = Path(__file__).resolve().parents[2]
SECRETS = ROOT / "firmware" / "include" / "secrets.h"
APP_ENV = ROOT / "apps" / "mobile" / ".env"
SERIAL_PORT = os.environ.get("E2E_PORT", "/dev/ttyUSB0")
CONFIRM_TIMEOUT_S = 15
POLL_S = 0.5
OFFLINE_AFTER_S = 15
AUTHORIZED_CARD = "D4459509"
UNKNOWN_CARD = "FFFFFFFF"
DOOR_SETTLE_S = 4
READING_FIELDS = {
    "v",
    "ts",
    "seq",
    "occupancy",
    "door_open",
    "fan_on",
    "locked",
    "alarm",
    "alarm_reason",
    "sensor_error",
    "in_range_pct",
    "profile",
    "safe_min",
    "safe_max",
    "uptime",
}


@dataclass
class Context:
    database_url: str
    secret: str
    api_key: str
    id_token: str
    uid: str
    name: str


class Report:
    def __init__(self) -> None:
        self.results: list[bool] = []

    def check(self, ok: bool, message: str) -> bool:
        self.results.append(ok)
        print(f"{text.PASS if ok else text.FAIL} {message}", flush=True)
        return ok


def http(method: str, url: str, body: object | None = None) -> tuple[int, object]:
    data = None if body is None else json.dumps(body).encode()
    request = urllib.request.Request(
        url, data=data, method=method, headers={"Content-Type": "application/json"}
    )
    try:
        with urllib.request.urlopen(request, timeout=15) as response:
            return response.status, json.load(response)
    except urllib.error.HTTPError as error:
        return error.code, None


def secret_value(name: str) -> str:
    match = re.search(rf'{name} = "([^"]*)"', SECRETS.read_text(encoding="utf-8"))
    return match.group(1) if match else ""


def env_value(name: str) -> str:
    for line in APP_ENV.read_text(encoding="utf-8").splitlines():
        if line.startswith(f"{name}="):
            return line.split("=", 1)[1].strip()
    return ""


def sign_in(api_key: str, email: str, password: str) -> tuple[str, str]:
    url = f"https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key={api_key}"
    status, body = http(
        "POST", url, {"email": email, "password": password, "returnSecureToken": True}
    )
    if status != 200 or not isinstance(body, dict):
        raise SystemExit(text.MISSING_CREDENTIALS)
    return body["idToken"], body["localId"]


def path_url(
    context: Context, path: str, auth: str | None, query: dict[str, str] | None = None
) -> str:
    params = dict(query or {})
    if auth:
        params["auth"] = auth
    suffix = f"?{urllib.parse.urlencode(params)}" if params else ""
    return f"{context.database_url}/{path}.json{suffix}"


def admin_get(
    context: Context, path: str, query: dict[str, str] | None = None
) -> object:
    return http("GET", path_url(context, path, context.secret, query))[1]


def latest_events(context: Context, count: int = 10) -> list[dict]:
    data = admin_get(
        context, "thermo/events", {"orderBy": '"$key"', "limitToLast": str(count)}
    )
    return [data[key] for key in sorted(data)] if isinstance(data, dict) else []


def wait_for_event(
    context: Context, event_type: str, detail_prefix: str, since_ms: int
) -> tuple[dict | None, float]:
    started = time.monotonic()
    while time.monotonic() - started < CONFIRM_TIMEOUT_S:
        for event in reversed(latest_events(context)):
            if (
                event.get("type") == event_type
                and str(event.get("detail", "")).startswith(detail_prefix)
                and event.get("ts", 0) >= since_ms
            ):
                return event, time.monotonic() - started
        time.sleep(POLL_S)
    return None, time.monotonic() - started


def server_now_ms(context: Context) -> int:
    current = admin_get(context, "thermo/current")
    return int(current["ts"]) if isinstance(current, dict) else int(time.time() * 1000)


def send_command(
    context: Context, command: str, by: str | None = None, uid: str | None = None
) -> int:
    body = {
        "type": command,
        "uid": uid or context.uid,
        "by": by or context.name,
        "ts": {".sv": "timestamp"},
    }
    return http("POST", path_url(context, "thermo/commands", context.id_token), body)[0]


def check_device_publishing(context: Context, report: Report) -> bool:
    current = admin_get(context, "thermo/current")
    age = time.time() - current["ts"] / 1000 if isinstance(current, dict) else 999
    online = report.check(age < OFFLINE_AFTER_S, text.CURRENT_FRESH.format(age=age))
    missing = (
        sorted(READING_FIELDS - set(current)) if isinstance(current, dict) else ["todo"]
    )
    report.check(
        not missing,
        text.CURRENT_SCHEMA.format(
            missing=", ".join(missing) or "sin campos faltantes"
        ),
    )
    return online


def check_security(context: Context, report: Report) -> None:
    anonymous = http("GET", path_url(context, "thermo/current", None))[0]
    report.check(anonymous == 401, text.ANONYMOUS_DENIED.format(status=anonymous))
    user = http("GET", path_url(context, "thermo/current", context.id_token))[0]
    report.check(user == 200, text.USER_CAN_READ.format(status=user))
    foreign = send_command(context, "SILENCE", uid="someone-else")
    report.check(foreign == 401, text.FOREIGN_UID_DENIED.format(status=foreign))


def check_command(
    context: Context, report: Report, command: str, event_type: str, prefix: str
) -> None:
    since = server_now_ms(context) - 2_000
    send_command(context, command)
    event, latency = wait_for_event(context, event_type, prefix, since)
    if event:
        report.check(
            True,
            text.COMMAND_CONFIRMED.format(
                command=command, latency=latency, event=event["detail"]
            ),
        )
    else:
        report.check(
            False,
            text.COMMAND_TIMEOUT.format(command=command, timeout=CONFIRM_TIMEOUT_S),
        )


def check_profile_round_trip(context: Context, report: Report) -> None:
    for command, profile in (
        ("USE_COLD_CHAIN", "COLD_CHAIN"),
        ("USE_CONTROLLED_ROOM", "CONTROLLED_ROOM"),
    ):
        check_command(context, report, command, "PROFILE_CHANGED", profile)
        time.sleep(6)
        current = admin_get(context, "thermo/current")
        applied = isinstance(current, dict) and current.get("profile") == profile
        report.check(applied, text.PROFILE_APPLIED.format(profile=profile))


def swipe_card(
    context: Context, report: Report, port: serial.Serial, uid: str, event_type: str
) -> None:
    since = server_now_ms(context) - 2_000
    port.write(f"{uid}\n".encode())
    event, _ = wait_for_event(context, event_type, "", since)
    if event:
        report.check(
            True,
            text.CARD_EVENT.format(
                uid=uid, event=f"{event_type} {event['detail']}".strip()
            ),
        )
    else:
        report.check(False, text.CARD_TIMEOUT.format(uid=uid, event=event_type))


def check_cards(context: Context, report: Report) -> None:
    with serial.Serial() as port:
        port.port = SERIAL_PORT
        port.baudrate = 115200
        port.timeout = 0.2
        port.open()
        swipe_card(context, report, port, UNKNOWN_CARD, "ACCESS_DENIED")
        swipe_card(context, report, port, AUTHORIZED_CARD, "ACCESS_GRANTED")
        time.sleep(DOOR_SETTLE_S)
        swipe_card(context, report, port, AUTHORIZED_CARD, "LOCKED")


def check_history(context: Context, report: Report) -> None:
    data = admin_get(
        context, "thermo/history", {"orderBy": '"$key"', "limitToLast": "20"}
    )
    readings = [data[key] for key in sorted(data)] if isinstance(data, dict) else []
    since_boot: list[int] = []
    for reading in reversed(readings):
        if since_boot and reading["seq"] >= since_boot[-1]:
            break
        since_boot.append(reading["seq"])
    sequences = sorted(since_boot)
    missing = sum(
        later - earlier - 1 for earlier, later in itertools.pairwise(sequences)
    )
    report.check(
        len(sequences) >= 2 and missing == 0,
        text.HISTORY_SEQUENCE.format(count=len(sequences), missing=missing),
    )


def main() -> int:
    email, password = os.environ.get("E2E_EMAIL"), os.environ.get("E2E_PASSWORD")
    if not email or not password:
        print(text.MISSING_CREDENTIALS, file=sys.stderr)
        return 2
    api_key = env_value("EXPO_PUBLIC_FIREBASE_API_KEY")
    id_token, uid = sign_in(api_key, email, password)
    database_url = secret_value("FIREBASE_URL").rstrip("/")
    secret = secret_value("FIREBASE_SECRET")
    users = http("GET", f"{database_url}/users/{uid}.json?auth={secret}")[1]
    name = users["name"] if isinstance(users, dict) else email
    context = Context(database_url, secret, api_key, id_token, uid, name)
    report = Report()
    print(text.TITLE)
    online = check_device_publishing(context, report)
    check_security(context, report)
    if not online:
        print(text.DEVICE_OFFLINE)
    else:
        check_command(context, report, "SILENCE", "BUZZER_SILENCED", f"App/{name}")
        check_profile_round_trip(context, report)
        check_cards(context, report)
        check_command(context, report, "UNLOCK", "REMOTE_UNLOCK", f"App/{name}")
        time.sleep(DOOR_SETTLE_S)
        current = admin_get(context, "thermo/current")
        if isinstance(current, dict) and not current.get("locked", True):
            with serial.Serial() as port:
                port.port = SERIAL_PORT
                port.baudrate = 115200
                port.open()
                port.write(f"{AUTHORIZED_CARD}\n".encode())
            time.sleep(2)
        check_history(context, report)
    print(text.SUMMARY.format(passed=sum(report.results), total=len(report.results)))
    return 0 if all(report.results) else 1


if __name__ == "__main__":
    sys.exit(main())
