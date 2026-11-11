#include "TeleProtocol.h"
#include <string.h>

namespace telejson {

const char* eventLevelName(EventLevel level) {
  switch (level) {
    case EventLevel::Debug: return "debug";
    case EventLevel::Info: return "info";
    case EventLevel::Warn: return "warn";
    case EventLevel::Error: return "error";
    case EventLevel::Fatal: return "fatal";
  }
  return "error";
}

bool isReservedKey(const char* key) {
  return key && (!strcmp(key, "v") || !strcmp(key, "mod") || !strcmp(key, "seq") ||
                 !strcmp(key, "ts"));
}

static void sanitizeObject(JsonObject object, uint32_t& renamedCount) {
  char reservedKeys[8][8] = {};
  uint8_t reservedCount = 0;
  for (JsonPair pair : object) {
    JsonVariant value = pair.value();
    if (value.is<JsonObject>()) sanitizeObject(value.as<JsonObject>(), renamedCount);
    if (value.is<JsonArray>()) {
      for (JsonVariant item : value.as<JsonArray>()) {
        if (item.is<JsonObject>()) sanitizeObject(item.as<JsonObject>(), renamedCount);
      }
    }
    if (!isReservedKey(pair.key().c_str()) || reservedCount >= 8) continue;
    strncpy(reservedKeys[reservedCount++], pair.key().c_str(), sizeof(reservedKeys[0]) - 1);
  }
  for (uint8_t i = 0; i < reservedCount; ++i) {
    const char* key = reservedKeys[i];
    JsonVariant value = object[key];
    char replacement[20];
    snprintf(replacement, sizeof(replacement), "_user_%s", key);
    if (object[replacement].isNull()) {
      object[replacement].set(value);
    } else {
      uint8_t suffix = 1;
      do {
        snprintf(replacement, sizeof(replacement), "_user_%s_%u", key, suffix++);
      } while (!object[replacement].isNull() && suffix < 250);
      object[replacement].set(value);
    }
    object.remove(key);
    ++renamedCount;
  }
}

bool sanitizeReservedKeys(JsonVariant value, uint32_t& renamedCount) {
  if (value.is<JsonObject>()) sanitizeObject(value.as<JsonObject>(), renamedCount);
  return true;
}

}  // namespace telejson
