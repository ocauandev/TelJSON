#include <TeleJSON.h>
using namespace telejson;

TeleJSON telemetry;

bool buildTelemetry(JsonObject body, void*) {
  body["temp"] = 24.5;
  body["heap"] = ESP.getFreeHeap();
  return true;
}

void setup() {
  TeleConfig config;
  config.moduleId = "mod1";
  config.ssid = "wifi";
  config.password = "password";
  config.ip = IPAddress(192, 168, 1, 50);
  config.gateway = IPAddress(192, 168, 1, 1);
  config.subnet = IPAddress(255, 255, 255, 0);
  config.dns = config.gateway;
  telemetry.begin(config);
  telemetry.everyMs(1000, buildTelemetry);
}

void loop() {
  telemetry.loop();
}
