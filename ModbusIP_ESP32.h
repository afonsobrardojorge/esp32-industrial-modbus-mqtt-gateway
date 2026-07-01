#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "config.h"
#include <ModbusIP_ESP32.h>

// Holding-register map. Values are scaled integers to keep Modbus values portable.
constexpr uint16_t HREG_DEVICE_STATUS     = 0;   // 0 = offline, 1 = ready, 2 = warning, 3 = alarm
constexpr uint16_t HREG_TEMPERATURE_X10   = 1;   // °C × 10
constexpr uint16_t HREG_CURRENT_X100      = 2;   // A × 100
constexpr uint16_t HREG_VOLTAGE_X10       = 3;   // V × 10
constexpr uint16_t HREG_POWER_W           = 4;   // W
constexpr uint16_t HREG_ALARM_FLAGS       = 5;   // bit 0: temperature, bit 1: current, bit 2: comms
constexpr uint16_t HREG_UPTIME_MINUTES    = 6;   // minutes
constexpr uint16_t HREG_COMMAND           = 10;  // 1 = clear alarms, 2 = force demo alarm

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
ModbusIP_ESP32 mb(MODBUS_TCP_PORT);

unsigned long lastPublish = 0;
unsigned long lastTelemetryUpdate = 0;

static uint16_t clampU16(long value) {
  if (value < 0) return 0;
  if (value > 65535) return 65535;
  return static_cast<uint16_t>(value);
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.printf("Connecting to Wi-Fi SSID '%s'...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000UL) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out; Modbus/MQTT will retry.");
  }
}

void publishStatus(const char* state) {
  if (!mqtt.connected()) return;
  mqtt.publish(MQTT_TOPIC_STATUS, state, true);
}

void connectMqtt() {
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;

  const String clientId = String("esp32-industrial-gateway-") + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(clientId.c_str())) {
    publishStatus("online");
    Serial.println("MQTT connected.");
  } else {
    Serial.printf("MQTT connection failed, rc=%d\n", mqtt.state());
  }
}

void initialiseRegisters() {
  mb.addHreg(HREG_DEVICE_STATUS, 1);
  mb.addHreg(HREG_TEMPERATURE_X10, 245);
  mb.addHreg(HREG_CURRENT_X100, 125);
  mb.addHreg(HREG_VOLTAGE_X10, 2300);
  mb.addHreg(HREG_POWER_W, 287);
  mb.addHreg(HREG_ALARM_FLAGS, 0);
  mb.addHreg(HREG_UPTIME_MINUTES, 0);
  mb.addHreg(HREG_COMMAND, 0);
}

void updateTelemetry() {
  if (millis() - lastTelemetryUpdate < 1000UL) return;
  lastTelemetryUpdate = millis();

#if DEMO_MODE
  const float t = millis() / 1000.0f;
  const float temperature = 24.5f + 4.0f * sinf(t / 9.0f);
  const float current = 1.25f + 0.30f * sinf(t / 4.0f);
  const float voltage = 230.0f + 2.0f * sinf(t / 12.0f);
#else
  // Replace this section with sensor/Modbus RTU acquisition code.
  const float temperature = 24.5f;
  const float current = 1.25f;
  const float voltage = 230.0f;
#endif

  const float power = voltage * current;
  uint16_t alarms = 0;
  if (temperature > 28.0f) alarms |= 0x0001;
  if (current > 1.45f) alarms |= 0x0002;
  const uint16_t deviceStatus = alarms ? 2 : 1;

  // Command register allows a Modbus supervisory client to test the alarm workflow.
  const uint16_t command = mb.Hreg(HREG_COMMAND);
  if (command == 1) {
    alarms = 0;
    mb.Hreg(HREG_COMMAND, 0);
  } else if (command == 2) {
    alarms |= 0x0004;
    mb.Hreg(HREG_COMMAND, 0);
  }

  mb.Hreg(HREG_DEVICE_STATUS, deviceStatus);
  mb.Hreg(HREG_TEMPERATURE_X10, clampU16(lroundf(temperature * 10)));
  mb.Hreg(HREG_CURRENT_X100, clampU16(lroundf(current * 100)));
  mb.Hreg(HREG_VOLTAGE_X10, clampU16(lroundf(voltage * 10)));
  mb.Hreg(HREG_POWER_W, clampU16(lroundf(power)));
  mb.Hreg(HREG_ALARM_FLAGS, alarms);
  mb.Hreg(HREG_UPTIME_MINUTES, static_cast<uint16_t>(millis() / 60000UL));
}

void publishTelemetry() {
  if (!mqtt.connected() || millis() - lastPublish < PUBLISH_INTERVAL_MS) return;
  lastPublish = millis();

  char payload[256];
  snprintf(
      payload,
      sizeof(payload),
      "{\"gateway\":\"gateway-01\",\"status\":%u,\"temperature_c\":%.1f,"
      "\"current_a\":%.2f,\"voltage_v\":%.1f,\"power_w\":%u,\"alarm_flags\":%u,"
      "\"uptime_minutes\":%u}",
      mb.Hreg(HREG_DEVICE_STATUS),
      mb.Hreg(HREG_TEMPERATURE_X10) / 10.0f,
      mb.Hreg(HREG_CURRENT_X100) / 100.0f,
      mb.Hreg(HREG_VOLTAGE_X10) / 10.0f,
      mb.Hreg(HREG_POWER_W),
      mb.Hreg(HREG_ALARM_FLAGS),
      mb.Hreg(HREG_UPTIME_MINUTES));

  mqtt.publish(MQTT_TOPIC_TELEMETRY, payload);
  Serial.print("Telemetry published: ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  initialiseRegisters();
  connectWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
}

void loop() {
  connectWiFi();

  // Start the Modbus server when Wi-Fi recovers after an outage.
  static bool modbusStarted = false;
  if (WiFi.status() == WL_CONNECTED && !modbusStarted) {
    mb.begin();
    Serial.printf("Modbus/TCP server listening on port %u\n", MODBUS_TCP_PORT);
    modbusStarted = true;
  } else if (WiFi.status() != WL_CONNECTED) {
    modbusStarted = false;
  }

  connectMqtt();
  mqtt.loop();

  updateTelemetry();
  mb.task();
  publishTelemetry();

  delay(2);
}
