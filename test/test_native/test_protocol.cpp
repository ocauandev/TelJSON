#include <stdint.h>
#include <unity.h>
#include <ArduinoJson.h>
#include "../../src/TeleProtocol.cpp"

void test_reserved_keys_are_renamed() {
  JsonDocument doc;
  JsonObject object = doc.to<JsonObject>();
  object["v"] = 99;
  object["nested"]["seq"] = 10;
  uint32_t count = 0;
  TEST_ASSERT_TRUE(telejson::sanitizeReservedKeys(object, count));
  TEST_ASSERT_EQUAL_UINT32(2, count);
  TEST_ASSERT_TRUE(object["_user_v"].is<int>());
  TEST_ASSERT_TRUE(object["nested"]["_user_seq"].is<int>());
  TEST_ASSERT_TRUE(object["v"].isNull());
}

void test_non_reserved_keys_are_preserved() {
  JsonDocument doc;
  JsonObject object = doc.to<JsonObject>();
  object["temperature"] = 24.5;
  uint32_t count = 0;
  telejson::sanitizeReservedKeys(object, count);
  TEST_ASSERT_EQUAL_UINT32(0, count);
  TEST_ASSERT_FLOAT_WITHIN(0.01, 24.5, object["temperature"].as<float>());
}

void setup() {
  UNITY_BEGIN();
  RUN_TEST(test_reserved_keys_are_renamed);
  RUN_TEST(test_non_reserved_keys_are_preserved);
  UNITY_END();
}

void loop() {}
