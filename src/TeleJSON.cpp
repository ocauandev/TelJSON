#include "TeleJSON.h"
#include <string.h>

namespace telejson {

TeleJSON::TeleJSON() = default;
TeleJSON::~TeleJSON() { delete[] serializationBuffer_; }

bool TeleJSON::begin(const TeleConfig& config) {
  if (started_) {
    reportError("ALREADY_STARTED", "TeleJSON already started", "begin", nullptr, false);
    return false;
  }
  config_ = config;
  strncpy(moduleId_, config.moduleId ? config.moduleId : "", TELE_MODULE_ID_MAX);
  moduleId_[TELE_MODULE_ID_MAX] = '\0';
  serializationBuffer_ = new char[config.jsonCapacity + 1];
  if (!serializationBuffer_) {
    reportError("ALLOC_FAILED", "Message buffer allocation failed", "begin",
               "Reduce jsonCapacity", false);
    return false;
  }
  started_ = telnet_.begin(config_, errorSink, this);
  if (!started_) {
    delete[] serializationBuffer_;
    serializationBuffer_ = nullptr;
  }
  return started_;
}

void TeleJSON::errorSink(const char* code, const char* message, const char* operation,
                         const char* details, bool recoverable, void* context) {
  static_cast<TeleJSON*>(context)->reportError(code, message, operation, details, recoverable);
}

void TeleJSON::reportError(const char* code, const char* message, const char* operation,
                           const char* details, bool recoverable) {
  strncpy(lastErrorCode_, code ? code : "UNKNOWN", sizeof(lastErrorCode_) - 1);
  lastErrorCode_[sizeof(lastErrorCode_) - 1] = '\0';
  JsonDocument envelope;
  JsonObject data = envelope["data"].to<JsonObject>();
  data["message"] = message ? message : "unknown error";
  data["operation"] = operation ? operation : "unknown";
  data["recoverable"] = recoverable;
  if (details) data["details"] = details;
  envelope["v"] = TELE_PROTOCOL_VERSION;
  envelope["mod"] = moduleId_;
  envelope["seq"] = ++seq_;
  envelope["ts"] = millis();
  envelope["type"] = "evt";
  envelope["level"] = "error";
  envelope["code"] = code ? code : "UNKNOWN";
  if (started_) {
    envelope["data"] = data;
    char buffer[1024];
    size_t length = serializeJson(envelope, buffer, sizeof(buffer) - 1);
    if (length && length < sizeof(buffer) - 1 && telnet_.enqueue(buffer, length)) return;
  }
  serializeJson(envelope, Serial);
  Serial.println();
}

bool TeleJSON::publish(const JsonDocument& body) {
  return publishInternal(nullptr, EventLevel::Info, nullptr, nullptr, nullptr, &body);
}

bool TeleJSON::publish(Builder builder, void* context) {
  return publishInternal(nullptr, EventLevel::Info, nullptr, builder, context, nullptr);
}

bool TeleJSON::publishTelemetry(Builder builder, void* context) {
  return publishInternal("tlm", EventLevel::Info, nullptr, builder, context, nullptr);
}

bool TeleJSON::publishEvent(EventLevel level, const char* code, Builder builder, void* context) {
  return publishInternal("evt", level, code, builder, context, nullptr);
}

bool TeleJSON::publishInternal(const char* type, EventLevel level, const char* code,
                               Builder builder, void* context, const JsonDocument* source) {
  if (!started_) {
    ++discarded_;
    reportError("NOT_STARTED", "publish called before begin", "publish", nullptr, false);
    return false;
  }
  JsonDocument bodyDoc;
  JsonObject body = bodyDoc.to<JsonObject>();
  if (source) body.set(source->as<JsonVariantConst>());
  if (builder && !builder(body, context)) {
    ++discarded_;
    reportError("BUILDER_FAILED", "Payload builder rejected the message", "publish", nullptr, true);
    return false;
  }
  uint32_t renamed = 0;
  sanitizeReservedKeys(body, renamed);
  reservedRenamed_ += renamed;

  JsonDocument envelope;
  envelope["v"] = TELE_PROTOCOL_VERSION;
  envelope["mod"] = moduleId_;
  envelope["seq"] = ++seq_;
  envelope["ts"] = millis();
  if (type) envelope["type"] = type;
  if (type && !strcmp(type, "evt")) {
    envelope["level"] = eventLevelName(level);
    if (code) envelope["code"] = code;
  }
  if (config_.bodyMode == BodyMode::Data) envelope["data"] = body;
  else {
    for (JsonPair pair : body) envelope[pair.key()] = pair.value();
  }
  size_t length = serializeJson(envelope, serializationBuffer_, config_.jsonCapacity);
  if (!length || length >= config_.jsonCapacity) {
    ++discarded_;
    reportError("JSON_TOO_LARGE", "Serialized JSON exceeds configured capacity", "publish",
               "Message was discarded without truncation", true);
    return false;
  }
  serializationBuffer_[length++] = '\n';
  bool accepted = telnet_.enqueue(serializationBuffer_, length);
  if (!accepted) {
    ++discarded_;
    reportError("QUEUE_REJECTED", "Message was rejected by the output queue", "publish",
               "The message remains available through diagnostics", true);
  }
  return accepted;
}

void TeleJSON::everyMs(uint32_t intervalMs, Builder builder, void* context) {
  periodicInterval_ = intervalMs;
  periodicBuilder_ = builder;
  periodicContext_ = context;
  nextPeriodic_ = millis() + intervalMs;
}

void TeleJSON::loop() {
  if (!started_) return;
  telnet_.loop();
  if (periodicBuilder_ && periodicInterval_ &&
      (int32_t)(millis() - nextPeriodic_) >= 0) {
    nextPeriodic_ = millis() + periodicInterval_;
    publishTelemetry(periodicBuilder_, periodicContext_);
  }
}

}  // namespace telejson
