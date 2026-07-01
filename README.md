from tools.telemetry_contract import demo_payload, validate_payload


def test_demo_payload_is_valid():
    assert validate_payload(demo_payload()) == []


def test_missing_field_is_reported():
    payload = demo_payload()
    del payload["gateway"]
    assert "missing field: gateway" in validate_payload(payload)


def test_invalid_status_is_rejected():
    payload = demo_payload()
    payload["status"] = 9
    assert "status must be one of 0, 1, 2, 3" in validate_payload(payload)


def test_negative_measurement_is_rejected():
    payload = demo_payload()
    payload["current_a"] = -1.0
    assert "electrical measurements must be non-negative" in validate_payload(payload)


def test_alarm_flags_must_fit_uint16():
    payload = demo_payload()
    payload["alarm_flags"] = 99999
    assert "alarm_flags must fit in uint16" in validate_payload(payload)
