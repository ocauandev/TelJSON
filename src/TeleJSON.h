#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "TeleConfig.h"
#include "TeleProtocol.h"
#include "TelnetServer.h"

namespace telejson {

class TeleJSON {
 public:
  using Builder = bool (*)(JsonObject body, void* context);

  TeleJSON();
  ~TeleJSON();
  bool begin(const TeleConfig& config);
  bool publish(const JsonDocument& body);
  bool publish(Builder builder, void* context = nullptr);
  bool publishTelemetry(Builder builder, void* context = nullptr);
  bool publishEvent(EventLevel level, const char* code, Builder builder = nullptr,
                    void* context = nullptr);
  void everyMs(uint32_t intervalMs, Builder builder, void* context = nullptr);
  void loop();

  uint32_t messagesSent() const { return telnet_.sentCount(); }
  uint32_t messagesDiscarded() const { return discarded_; }
  uint32_t queueDrops() const { return telnet_.queueDrops(); }
  uint32_t oversizeDrops() const { return telnet_.oversizeDrops(); }
  uint32_t reservedRenamed() const { return reservedRenamed_; }
  uint16_t connectedClients() const { return telnet_.connectedClients(); }
  bool wifiConnected() const { return telnet_.wifiConnected(); }
  const char* lastErrorCode() const { return lastErrorCode_; }

 private:
  TeleConfig config_;
  TelnetServer telnet_;
  char moduleId_[TELE_MODULE_ID_MAX + 1] = {};
  uint32_t seq_ = 0;
  uint32_t discarded_ = 0;
  uint32_t reservedRenamed_ = 0;
  uint32_t periodicInterval_ = 0;
  uint32_t nextPeriodic_ = 0;
  Builder periodicBuilder_ = nullptr;
  void* periodicContext_ = nullptr;
  bool started_ = false;
  char* serializationBuffer_ = nullptr;
  char lastErrorCode_[32] = {};

  static void errorSink(const char*, const char*, const char*, const char*, bool, void*);
  void reportError(const char* code, const char* message, const char* operation,
                   const char* details, bool recoverable);
  bool publishInternal(const char* type, EventLevel level, const char* code,
                       Builder builder, void* context, const JsonDocument* source);
};

}  // namespace telejson
