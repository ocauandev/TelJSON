#include <TeleJSON.h>
using namespace telejson;

TeleJSON telemetry;

bool buildPayload(JsonObject body, void*) {
  body["temp"] = 24.5;
  body["batt"]["v"] = 3.91;
  body["batt"]["pct"] = 82;
  return true;
}

void setup() {
  TeleConfig config;
  config.moduleId = "mod-flat";
  config.ssid = "wifi";
  config.password = "password";
  config.ip = IPAddress(192, 168, 1, 51);
  config.gateway = IPAddress(192, 168, 1, 1);
  config.subnet = IPAddress(255, 255, 255, 0);
  config.bodyMode = BodyMode::Flat;
  telemetry.begin(config);
  telemetry.publish(buildPayload);
}

void loop() { telemetry.loop(); }
