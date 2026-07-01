# Project status and validation boundary

## Implemented in this repository

- ESP32 firmware structure for a Modbus/TCP server and MQTT telemetry publisher;
- protocol register map and command workflow;
- deterministic simulation mode;
- dashboard and generated demo dataset;
- telemetry-payload validation tests.

## Verified in this release

`python -m pytest -q` passes **5 tests**. These tests validate the telemetry payload contract and not physical hardware operation.

## Not yet hardware-validated

- compilation/upload against a specific ESP32 board;
- Modbus interoperability with a production SCADA client;
- MQTT broker deployment;
- sensor accuracy, electrical isolation or metrological calibration;
- RS-485 / Modbus RTU extension.

The repository should be presented as an **educational engineering prototype**, not a finished industrial product.
