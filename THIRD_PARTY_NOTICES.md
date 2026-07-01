"""Small, dependency-free contract checker for the gateway's MQTT telemetry."""
from __future__ import annotations

from dataclasses import dataclass, asdict
from typing import Any


REQUIRED_FIELDS = {
    "gateway": str,
    "status": int,
    "temperature_c": (int, float),
    "current_a": (int, float),
    "voltage_v": (int, float),
    "power_w": int,
    "alarm_flags": int,
    "uptime_minutes": int,
}


@dataclass(frozen=True)
class Telemetry:
    gateway: str
    status: int
    temperature_c: float
    current_a: float
    voltage_v: float
    power_w: int
    alarm_flags: int
    uptime_minutes: int

    def as_dict(self) -> dict[str, Any]:
        return asdict(self)


def validate_payload(payload: dict[str, Any]) -> list[str]:
    """Return contract violations. An empty list means that the payload is valid."""
    errors: list[str] = []
    for field, expected_type in REQUIRED_FIELDS.items():
        if field not in payload:
            errors.append(f"missing field: {field}")
            continue
        if not isinstance(payload[field], expected_type):
            errors.append(f"{field} must be {expected_type}, got {type(payload[field])}")

    if errors:
        return errors

    if payload["status"] not in (0, 1, 2, 3):
        errors.append("status must be one of 0, 1, 2, 3")
    if payload["temperature_c"] < -40 or payload["temperature_c"] > 180:
        errors.append("temperature_c outside expected industrial prototype range")
    if payload["current_a"] < 0 or payload["voltage_v"] < 0 or payload["power_w"] < 0:
        errors.append("electrical measurements must be non-negative")
    if payload["alarm_flags"] < 0 or payload["alarm_flags"] > 65535:
        errors.append("alarm_flags must fit in uint16")
    return errors


def demo_payload() -> dict[str, Any]:
    return Telemetry(
        gateway="gateway-01",
        status=1,
        temperature_c=24.5,
        current_a=1.25,
        voltage_v=230.0,
        power_w=288,
        alarm_flags=0,
        uptime_minutes=12,
    ).as_dict()
