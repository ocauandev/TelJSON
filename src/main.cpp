#include <Arduino.h>
#include <TeleJSON.h>

using namespace telejson;

TeleJSON telemetry;

bool buildTelemetry(JsonObject body, void*) {
  body["temperature"] = 24.5;
  body["heap"] = ESP.getFreeHeap();
  return true;
}

void setup() {
  Serial.begin(115200);

  TeleConfig config;
  config.moduleId = "mod1";
  config.ssid = "MINHA_REDE";
  config.password = "MINHA_SENHA";
  config.ip = IPAddress(192, 168, 1, 64);
  config.gateway = IPAddress(192, 168, 1, 1);
  config.subnet = IPAddress(255, 255, 255, 0);
  config.dns = config.gateway;
  config.telnetPort = 23;
  config.maxClients = 2;
  config.queueSize = 4;
  config.jsonCapacity = 1024;
  config.bodyMode = BodyMode::Data;

  if (!telemetry.begin(config)) {
    Serial.println("Falha ao iniciar TeleJSON");
    return;
  }

  telemetry.everyMs(1000, buildTelemetry);
}

void loop() {
  telemetry.loop();
}