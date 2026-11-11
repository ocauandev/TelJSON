#pragma once

#include <ArduinoJson.h>
#include "TeleConfig.h"

namespace telejson {

constexpr uint16_t TELE_PROTOCOL_VERSION = 1;
constexpr size_t TELE_MODULE_ID_MAX = 32;

enum class EventLevel : uint8_t { Debug, Info, Warn, Error, Fatal };

const char* eventLevelName(EventLevel level);
bool isReservedKey(const char* key);
bool sanitizeReservedKeys(JsonVariant value, uint32_t& renamedCount);

}  // namespace telejson
