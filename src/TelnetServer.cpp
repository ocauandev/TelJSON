#include "TelnetServer.h"
#include <string.h>

namespace telejson {

TelnetServer* TelnetServer::activeOwner_ = nullptr;
static portMUX_TYPE queueMux = portMUX_INITIALIZER_UNLOCKED;

TelnetServer::TelnetServer() : server_(nullptr), clients_(nullptr), queue_(nullptr),
                               slotSize_(0), queueSize_(0), maxClients_(0), head_(0), count_(0) {}

TelnetServer::~TelnetServer() {
  if (server_) server_->stop();
  delete server_;
  delete[] clients_;
  delete[] queue_;
  if (activeOwner_ == this) activeOwner_ = nullptr;
}

bool TelnetServer::begin(const TeleConfig& config, ErrorSink sink, void* context) {
  if (started_ || (activeOwner_ && activeOwner_ != this)) {
    report("TELNET_SINGLETON", "A Telnet server is already active", "begin",
           "Only one server is allowed per device", false);
    return false;
  }
  if (!config.ssid || !config.moduleId || config.telnetPort == 0 ||
      config.maxClients == 0 || config.maxClients > 4 || config.queueSize == 0 ||
      config.jsonCapacity < 64) {
    report("INVALID_CONFIG", "Invalid TeleConfig", "begin",
           "Check moduleId, Wi-Fi, port, client, queue and JSON limits", false);
    return false;
  }
  config_ = config;
  errorSink_ = sink;
  errorContext_ = context;
  maxClients_ = config.maxClients;
  queueSize_ = config.queueSize;
  slotSize_ = config.jsonCapacity + 2;
  clients_ = new WiFiClient[maxClients_];
  queue_ = new char[slotSize_ * queueSize_];
  if (!clients_ || !queue_) {
    report("ALLOC_FAILED", "Could not allocate Telnet buffers", "begin",
           "Reduce queueSize or jsonCapacity", false);
    return false;
  }
  server_ = new WiFiServer(config.telnetPort);
  if (!server_) {
    report("ALLOC_FAILED", "Could not allocate Telnet server", "begin", nullptr, false);
    return false;
  }
  if (!WiFi.config(config.ip, config.gateway, config.subnet, config.dns)) {
    report("WIFI_CONFIG_FAILED", "Static Wi-Fi configuration failed", "begin",
           "WiFi.config returned false", true);
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(config.ssid, config.password ? config.password : "");
  nextWifiAttempt_ = millis();
  backoffMs_ = config.wifiBackoffMinMs;
  server_->begin();
  activeOwner_ = this;
  started_ = true;
  return true;
}

void TelnetServer::report(const char* code, const char* message, const char* operation,
                          const char* details, bool recoverable) {
  if (errorSink_) errorSink_(code, message, operation, details, recoverable, errorContext_);
  else Serial.printf("{\"v\":1,\"type\":\"evt\",\"level\":\"error\",\"code\":\"%s\","
                     "\"data\":{\"message\":\"%s\"}}\n", code, message);
}

void TelnetServer::connectWifiIfDue() {
  if (WiFi.status() == WL_CONNECTED) {
    backoffMs_ = config_.wifiBackoffMinMs;
    return;
  }
  if ((int32_t)(millis() - nextWifiAttempt_) < 0) return;
  WiFi.disconnect();
  WiFi.begin(config_.ssid, config_.password ? config_.password : "");
  nextWifiAttempt_ = millis() + backoffMs_;
  backoffMs_ = min(config_.wifiBackoffMaxMs, backoffMs_ * 2);
}

void TelnetServer::acceptClients() {
  if (!server_ || WiFi.status() != WL_CONNECTED) return;
  WiFiClient incoming = server_->available();
  if (!incoming) return;
  for (uint8_t i = 0; i < maxClients_; ++i) {
    if (!clients_[i] || !clients_[i].connected()) {
      clients_[i] = incoming;
      return;
    }
  }
  incoming.stop();
  report("CLIENT_LIMIT", "Telnet client limit reached", "accept", "Connection refused", true);
}

void TelnetServer::discardIncoming() {
  for (uint8_t i = 0; i < maxClients_; ++i) {
    if (!clients_[i]) continue;
    while (clients_[i].available() > 0) clients_[i].read();
    if (!clients_[i].connected()) clients_[i].stop();
  }
}

void TelnetServer::flushQueue() {
  if (!count_) return;
  char* message = queue_ + (head_ * slotSize_);
  bool delivered = false;
  for (uint8_t i = 0; i < maxClients_; ++i) {
    if (!clients_[i] || !clients_[i].connected()) continue;
    size_t length = strlen(message);
    if (clients_[i].write(reinterpret_cast<const uint8_t*>(message), length) == length) delivered = true;
  }
  if (delivered) ++sent_;
  head_ = (head_ + 1) % queueSize_;
  --count_;
}

bool TelnetServer::enqueue(const char* message, size_t length) {
  if (!started_ || !message || length + 1 > slotSize_) {
    ++oversizeDrops_;
    return false;
  }
  portENTER_CRITICAL(&queueMux);
  if (count_ == queueSize_) {
    head_ = (head_ + 1) % queueSize_;
    --count_;
    ++queueDrops_;
  }
  uint8_t tail = (head_ + count_) % queueSize_;
  memcpy(queue_ + tail * slotSize_, message, length);
  queue_[tail * slotSize_ + length] = '\0';
  ++count_;
  portEXIT_CRITICAL(&queueMux);
  return true;
}

void TelnetServer::loop() {
  if (!started_) return;
  connectWifiIfDue();
  acceptClients();
  discardIncoming();
  flushQueue();
}

uint16_t TelnetServer::connectedClients() const {
  uint16_t result = 0;
  for (uint8_t i = 0; i < maxClients_; ++i) if (clients_[i] && clients_[i].connected()) ++result;
  return result;
}

}  // namespace telejson
