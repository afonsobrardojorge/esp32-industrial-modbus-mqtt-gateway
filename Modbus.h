#pragma once

// Copy this file to firmware/include/config.h and set your local credentials.
// Do not commit config.h to a public repository.

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

#define MQTT_HOST "192.168.1.10"
#define MQTT_PORT 1883
#define MQTT_TOPIC_TELEMETRY "industrial/gateway-01/telemetry"
#define MQTT_TOPIC_STATUS "industrial/gateway-01/status"

#define MODBUS_TCP_PORT 502
#define PUBLISH_INTERVAL_MS 5000UL

// Use true for a demo with deterministic simulated telemetry.
#define DEMO_MODE true
