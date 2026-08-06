#include <unity.h>
#include <string.h>
#include "config_validate.h"

void make_valid(DeviceConfig* c) {
  memset(c, 0, sizeof(*c));
  strcpy(c->ssid, "HomeWiFi");
  strcpy(c->password, "pass123");
  strcpy(c->mqtt_broker, "192.168.1.100");
  c->mqtt_port = 1883;
  strcpy(c->mqtt_topic, "cyd/alert/notify");
}

void test_valid_config() {
  DeviceConfig c;
  make_valid(&c);
  TEST_ASSERT_EQUAL(CFG_OK, validate_config(&c));
}

void test_missing_ssid() {
  DeviceConfig c;
  make_valid(&c);
  c.ssid[0] = '\0';
  TEST_ASSERT_EQUAL(CFG_ERR_NO_SSID, validate_config(&c));
}

void test_missing_broker() {
  DeviceConfig c;
  make_valid(&c);
  c.mqtt_broker[0] = '\0';
  TEST_ASSERT_EQUAL(CFG_ERR_NO_BROKER, validate_config(&c));
}

void test_bad_port_zero() {
  DeviceConfig c;
  make_valid(&c);
  c.mqtt_port = 0;
  TEST_ASSERT_EQUAL(CFG_ERR_BAD_PORT, validate_config(&c));
}

void test_bad_port_negative() {
  DeviceConfig c;
  make_valid(&c);
  c.mqtt_port = -1;
  TEST_ASSERT_EQUAL(CFG_ERR_BAD_PORT, validate_config(&c));
}

void test_bad_port_too_high() {
  DeviceConfig c;
  make_valid(&c);
  c.mqtt_port = 70000;
  TEST_ASSERT_EQUAL(CFG_ERR_BAD_PORT, validate_config(&c));
}

void test_empty_auth_ok() {
  DeviceConfig c;
  make_valid(&c);
  c.mqtt_user[0] = '\0';
  c.mqtt_pass[0] = '\0';
  TEST_ASSERT_EQUAL(CFG_OK, validate_config(&c));
}

void test_mask_secret_long() {
  char buf[32];
  const char* r = mask_secret("sk-abcdef123456", buf, sizeof(buf));
  TEST_ASSERT_EQUAL_STRING("sk-a...3456", r);
}

void test_mask_secret_unset() {
  char buf[32];
  const char* r = mask_secret("", buf, sizeof(buf));
  TEST_ASSERT_EQUAL_STRING("(unset)", r);
}

void test_mask_secret_short() {
  char buf[32];
  const char* r = mask_secret("short", buf, sizeof(buf));
  TEST_ASSERT_EQUAL_STRING("****", r);
}

int main(int argc, char** argv) {
  (void)argc; (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_valid_config);
  RUN_TEST(test_missing_ssid);
  RUN_TEST(test_missing_broker);
  RUN_TEST(test_bad_port_zero);
  RUN_TEST(test_bad_port_negative);
  RUN_TEST(test_bad_port_too_high);
  RUN_TEST(test_empty_auth_ok);
  RUN_TEST(test_mask_secret_long);
  RUN_TEST(test_mask_secret_unset);
  RUN_TEST(test_mask_secret_short);
  return UNITY_END();
}
