#include <unity.h>
#include "Messages.h"
#include <ArduinoJson.h>

void setUp() {}
void tearDown() {}

void test_formatStatus_has_all_fields() {
    Status s{1.23f, -4.56f, 12.1f, 4800};
    char buf[256];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));
    TEST_ASSERT_GREATER_THAN(0, n);

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, buf, n));
    TEST_ASSERT_TRUE(doc["tilt"].is<float>());
    TEST_ASSERT_TRUE(doc["tiltRate"].is<float>());
    TEST_ASSERT_TRUE(doc["batteryV"].is<float>());
    TEST_ASSERT_TRUE(doc["worstUs"].is<unsigned int>());
}

void test_formatStatus_values() {
    Status s{2.5f, -1.0f, 11.8f, 5000};
    char buf[256];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));

    JsonDocument doc;
    deserializeJson(doc, buf, n);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.5f, doc["tilt"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -1.0f, doc["tiltRate"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.8f, doc["batteryV"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(5000, doc["worstUs"].as<uint32_t>());
}

void test_formatStatus_no_fault_omits_key() {
    Status s{1.0f, 0.0f, 12.0f, 5000, nullptr};
    char buf[256];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));

    JsonDocument doc;
    deserializeJson(doc, buf, n);
    TEST_ASSERT_FALSE(doc.containsKey("fault"));
}

void test_formatStatus_with_fault() {
    Status s{0.0f, 0.0f, 0.0f, 0, "IMU init failed"};
    char buf[256];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));

    JsonDocument doc;
    deserializeJson(doc, buf, n);
    TEST_ASSERT_TRUE(doc.containsKey("fault"));
    TEST_ASSERT_EQUAL_STRING("IMU init failed", doc["fault"].as<const char*>());
}

void test_parseCommand_garbage_returns_none() {
    Messages::Command cmd = Messages::parseCommand("not json", 8);
    TEST_ASSERT_EQUAL(Messages::Command::kNone, cmd.type);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_formatStatus_has_all_fields);
    RUN_TEST(test_formatStatus_values);
    RUN_TEST(test_formatStatus_no_fault_omits_key);
    RUN_TEST(test_formatStatus_with_fault);
    RUN_TEST(test_parseCommand_garbage_returns_none);
    return UNITY_END();
}
