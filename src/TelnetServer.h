#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "TeleConfig.h"

namespace telejson {

class TelnetServer {
 public:
  using ErrorSink = void (*)(const char* code, const char* message, const char* operation,
                             const char* details, bool recoverable, void* context);

  TelnetServer();
  ~TelnetServer();
  bool begin(const TeleConfig& config, ErrorSink sink, void* context);
  void loop();
  bool enqueue(const char* message, size_t length);
  uint32_t sentCount() const { return sent_; }
  uint32_t queueDrops() const { return queueDrops_; }
  uint32_t oversizeDrops() const { return oversizeDrops_; }
  uint16_t connectedClients() const;
  bool wifiConnected() const { return WiFi.status() == WL_CONNECTED; }

 private:
  static TelnetServer* activeOwner_;
  WiFiServer* server_;
  WiFiClient* clients_;
  char* queue_;
  size_t slotSize_;
  uint8_t queueSize_;
  uint8_t maxClients_;
  uint8_t head_;
  uint8_t count_;
  uint32_t sent_ = 0;
  uint32_t queueDrops_ = 0;
  uint32_t oversizeDrops_ = 0;
  uint32_t nextWifiAttempt_ = 0;
  uint32_t backoffMs_ = 1000;
  TeleConfig config_;
  ErrorSink errorSink_ = nullptr;
  void* errorContext_ = nullptr;
  bool started_ = false;

  void report(const char* code, const char* message, const char* operation,
              const char* details, bool recoverable);
  void connectWifiIfDue();
  void acceptClients();
  void discardIncoming();
  void flushQueue();
};

}  // namespace telejson
