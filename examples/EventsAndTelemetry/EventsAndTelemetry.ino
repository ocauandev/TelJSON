#include <TeleJSON.h>
using namespace telejson;

TeleJSON telemetry;

bool buildTelemetry(JsonObject body, void*) {
  body["pressure"] = 1013.2;
  return true;
}

bool buildEvent(JsonObject body, void*) {
  body["sensor"] = "imu";
  return true;
}

void setup() {
  TeleConfig config;
  config.moduleId = "mod-events";
  config.ssid = "wifi";
  config.password = "password";
  config.ip = IPAddress(192, 168, 1, 52);
  config.gateway = IPAddress(192, 168, 1, 1);
  config.subnet = IPAddress(255, 255, 255, 0);
  telemetry.begin(config);
  telemetry.publishEvent(EventLevel::Error, "SENSOR_TIMEOUT", buildEvent);
  telemetry.everyMs(1000, buildTelemetry);
}

void loop() { telemetry.loop(); }
