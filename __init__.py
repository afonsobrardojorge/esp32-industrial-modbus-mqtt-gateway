/*
    ModbusIP_ESP32.h - ESP32 transport adapter for the Modbus base library.
    Derived from ModbusIP_ESP8266 by André Sarmento Barbosa.
    Original project: https://github.com/andresarmento/modbus-esp8266
    Original copyright and BSD 3-Clause license retained in THIRD_PARTY_NOTICES.md.
*/
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <Modbus.h>

class ModbusIP_ESP32 : public Modbus {
  public:
    explicit ModbusIP_ESP32(uint16_t port = 502);

    // Starts Modbus/TCP server. Wi-Fi must already be connected.
    void begin();

    // Handles at most one client request and sends a Modbus/TCP response.
    void task();

  private:
    WiFiServer _server;
    uint16_t _port;
    uint8_t _mbap[7] = {0};
    static constexpr uint16_t kMaxPdu = 200;
    static constexpr uint32_t kReadTimeoutMs = 350;

    bool readExact(WiFiClient& client, uint8_t* buffer, size_t length);
};
