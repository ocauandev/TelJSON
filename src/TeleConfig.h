#pragma once

#include <Arduino.h>
#ifdef ARDUINO
#include <IPAddress.h>
#else
class IPAddress {
 public:
  IPAddress() = default;
  IPAddress(uint8_t, uint8_t, uint8_t, uint8_t) {}
};
#endif

namespace telejson {

enum class BodyMode : uint8_t { Data = 0, Flat = 1 };

struct TeleConfig {
  const char* moduleId = "module";
  const char* ssid = nullptr;
  const char* password = nullptr;
  IPAddress ip;
  IPAddress gateway;
  IPAddress subnet;
  IPAddress dns;
  uint16_t telnetPort = 23;
  uint8_t maxClients = 2;
  uint8_t queueSize = 4;
  size_t jsonCapacity = 1024;
  BodyMode bodyMode = BodyMode::Data;
  uint32_t wifiBackoffMinMs = 1000;
  uint32_t wifiBackoffMaxMs = 30000;
};

}  // namespace telejson
