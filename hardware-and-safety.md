# Third-party notices

## Modbus library source

This repository contains an ESP32 transport adaptation derived from:

- **Project:** Modbus Library for ESP8266
- **Original author:** André Sarmento Barbosa
- **Original repository:** https://github.com/andresarmento/modbus-esp8266
- **License:** BSD 3-Clause License

The following implementation lineage is retained:

- `firmware/lib/ModbusCore/src/Modbus.h`
- `firmware/lib/ModbusCore/src/Modbus.cpp`
- the protocol design of `firmware/lib/ModbusCore/src/ModbusIP_ESP32.*`

Changes in this repository include ESP32 Wi-Fi support, safer request-length checks, a configurable server instance, direct response writes and gateway-specific telemetry integration.

This project is independent and is not endorsed by the original author.
