#include <unity.h>
#include <cstring>
#include "Messages.h"
#include <ArduinoJson.h>

void setUp() {}
void tearDown() {}

void test_formatStatus_has_all_fields() {
    Status s{1.23f, -4.56f, 12.1f, 0.0f, 0.0f, 0.0f, 0, 0, 4800, nullptr, Mode::kResting, StopReason::kNone, false, false};
    char buf[320];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));
    TEST_ASSERT_GREATER_THAN(0, n);

    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, buf, n));
    TEST_ASSERT_TRUE(doc["tilt"].is<float>());
    TEST_ASSERT_TRUE(doc["tiltRate"].is<float>());
    TEST_ASSERT_TRUE(doc["batteryV"].is<float>());
    TEST_ASSERT_TRUE(doc["leftSpeed"].is<float>());
    TEST_ASSERT_TRUE(doc["rightSpeed"].is<float>());
    TEST_ASSERT_TRUE(doc["leftPos"].is<int>());
    TEST_ASSERT_TRUE(doc["rightPos"].is<int>());
    TEST_ASSERT_TRUE(doc["worstUs"].is<unsigned int>());
    TEST_ASSERT_TRUE(doc["mode"].is<const char*>());
    TEST_ASSERT_TRUE(doc["stopReason"].is<const char*>());
    TEST_ASSERT_TRUE(doc["batteryWarning"].is<bool>());
}

void test_formatStatus_values() {
    Status s{2.5f, -1.0f, 11.8f, 0.12f, 0.15f, 0.09f, 1000, -800, 5000, nullptr, Mode::kBalancing, StopReason::kNone, true, false};
    char buf[320];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));

    JsonDocument doc;
    deserializeJson(doc, buf, n);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.5f, doc["tilt"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -1.0f, doc["tiltRate"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 11.8f, doc["batteryV"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.12f, doc["wheelSpeed"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.15f, doc["leftSpeed"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.09f, doc["rightSpeed"].as<float>());
    TEST_ASSERT_EQUAL_INT32(1000, doc["leftPos"].as<int32_t>());
    TEST_ASSERT_EQUAL_INT32(-800, doc["rightPos"].as<int32_t>());
    TEST_ASSERT_EQUAL_UINT32(5000, doc["worstUs"].as<uint32_t>());
    TEST_ASSERT_EQUAL_STRING("balancing", doc["mode"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("none", doc["stopReason"].as<const char*>());
    TEST_ASSERT_TRUE(doc["batteryWarning"].as<bool>());
}

void test_formatStatus_mode_and_stop_reason() {
    Status s{0.0f, 0.0f, 12.0f, 0.0f, 0.0f, 0.0f, 0, 0, 5000, nullptr, Mode::kResting, StopReason::kTiltCutoff, false, false};
    char buf[320];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));

    JsonDocument doc;
    deserializeJson(doc, buf, n);
    TEST_ASSERT_EQUAL_STRING("resting", doc["mode"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("tilt_cutoff", doc["stopReason"].as<const char*>());
    TEST_ASSERT_FALSE(doc["batteryWarning"].as<bool>());
}

void test_formatStatus_no_fault_omits_key() {
    Status s{1.0f, 0.0f, 12.0f, 0.0f, 0.0f, 0.0f, 0, 0, 5000, nullptr, Mode::kResting, StopReason::kNone, false, false};
    char buf[320];
    size_t n = Messages::formatStatus(s, buf, sizeof(buf));

    JsonDocument doc;
    deserializeJson(doc, buf, n);
    TEST_ASSERT_FALSE(doc.containsKey("fault"));
}

void test_formatStatus_with_fault() {
    Status s{0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, "IMU init failed", Mode::kFault, StopReason::kImuFault, false, false};
    char buf[320];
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

void test_parseCommand_stand_up() {
    const char* json = R"({"cmd":"standUp"})";
    Messages::Command cmd = Messages::parseCommand(json, strlen(json));
    TEST_ASSERT_EQUAL(Messages::Command::kStandUp, cmd.type);
}

void test_parseCommand_stop() {
    const char* json = R"({"cmd":"stop"})";
    Messages::Command cmd = Messages::parseCommand(json, strlen(json));
    TEST_ASSERT_EQUAL(Messages::Command::kStop, cmd.type);
}

void test_parseCommand_gains() {
    const char* json = R"({"cmd":"gains","tiltKp":2.5,"tiltKd":0.1,"speedKp":1.0,"speedKi":0.05})";
    Messages::Command cmd = Messages::parseCommand(json, strlen(json));
    TEST_ASSERT_EQUAL(Messages::Command::kGains, cmd.type);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.5f, cmd.gains.tilt_kp);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, cmd.gains.tilt_kd);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, cmd.gains.speed_kp);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.05f, cmd.gains.speed_ki);
}

void test_parseCommand_unknown_cmd_returns_none() {
    const char* json = R"({"cmd":"dance"})";
    Messages::Command cmd = Messages::parseCommand(json, strlen(json));
    TEST_ASSERT_EQUAL(Messages::Command::kNone, cmd.type);
}

void test_parseCommand_missing_cmd_returns_none() {
    const char* json = R"({"tiltKp":1.0})";
    Messages::Command cmd = Messages::parseCommand(json, strlen(json));
    TEST_ASSERT_EQUAL(Messages::Command::kNone, cmd.type);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_formatStatus_has_all_fields);
    RUN_TEST(test_formatStatus_values);
    RUN_TEST(test_formatStatus_mode_and_stop_reason);
    RUN_TEST(test_formatStatus_no_fault_omits_key);
    RUN_TEST(test_formatStatus_with_fault);
    RUN_TEST(test_parseCommand_garbage_returns_none);
    RUN_TEST(test_parseCommand_stand_up);
    RUN_TEST(test_parseCommand_stop);
    RUN_TEST(test_parseCommand_gains);
    RUN_TEST(test_parseCommand_unknown_cmd_returns_none);
    RUN_TEST(test_parseCommand_missing_cmd_returns_none);
    return UNITY_END();
}
