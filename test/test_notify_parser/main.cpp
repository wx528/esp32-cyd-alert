#include <unity.h>
#include <string.h>
#include "notify_parser.h"

void test_json_full() {
  Notification n;
  const char* json = "{\"title\":\"Build Failed\",\"body\":\"main #42 failed\",\"level\":\"critical\"}";
  TEST_ASSERT_TRUE(parse_notify_json(json, &n));
  TEST_ASSERT_EQUAL_STRING("Build Failed", n.title);
  TEST_ASSERT_EQUAL_STRING("main #42 failed", n.body);
  TEST_ASSERT_EQUAL(LEVEL_CRITICAL, n.level);
}

void test_json_default_level() {
  Notification n;
  const char* json = "{\"title\":\"Hello\",\"body\":\"world\"}";
  TEST_ASSERT_TRUE(parse_notify_json(json, &n));
  TEST_ASSERT_EQUAL_STRING("Hello", n.title);
  TEST_ASSERT_EQUAL_STRING("world", n.body);
  TEST_ASSERT_EQUAL(LEVEL_NORMAL, n.level);
}

void test_json_missing_body() {
  Notification n;
  const char* json = "{\"title\":\"Alert\"}";
  TEST_ASSERT_TRUE(parse_notify_json(json, &n));
  TEST_ASSERT_EQUAL_STRING("Alert", n.title);
  TEST_ASSERT_EQUAL_STRING("", n.body);
  TEST_ASSERT_EQUAL(LEVEL_NORMAL, n.level);
}

void test_json_invalid_level_falls_back() {
  Notification n;
  const char* json = "{\"title\":\"X\",\"level\":\"bogus\"}";
  TEST_ASSERT_TRUE(parse_notify_json(json, &n));
  TEST_ASSERT_EQUAL(LEVEL_NORMAL, n.level);
}

void test_json_no_title_fails() {
  Notification n;
  const char* json = "{\"body\":\"no title\"}";
  TEST_ASSERT_FALSE(parse_notify_json(json, &n));
}

void test_json_malformed() {
  Notification n;
  TEST_ASSERT_FALSE(parse_notify_json("not json", &n));
  TEST_ASSERT_FALSE(parse_notify_json("", &n));
  TEST_ASSERT_FALSE(parse_notify_json("{}", &n));
}

void test_serial_title_body() {
  Notification n;
  TEST_ASSERT_TRUE(parse_notify_serial("Build Failed:main #42 failed", &n));
  TEST_ASSERT_EQUAL_STRING("Build Failed", n.title);
  TEST_ASSERT_EQUAL_STRING("main #42 failed", n.body);
  TEST_ASSERT_EQUAL(LEVEL_NORMAL, n.level);
}

void test_serial_title_body_level() {
  Notification n;
  TEST_ASSERT_TRUE(parse_notify_serial("Alert:disk full:critical", &n));
  TEST_ASSERT_EQUAL_STRING("Alert", n.title);
  TEST_ASSERT_EQUAL_STRING("disk full", n.body);
  TEST_ASSERT_EQUAL(LEVEL_CRITICAL, n.level);
}

void test_serial_title_only() {
  Notification n;
  TEST_ASSERT_TRUE(parse_notify_serial("Just a title", &n));
  TEST_ASSERT_EQUAL_STRING("Just a title", n.title);
  TEST_ASSERT_EQUAL_STRING("", n.body);
  TEST_ASSERT_EQUAL(LEVEL_NORMAL, n.level);
}

void test_serial_body_with_colons() {
  Notification n;
  // "title:body:level" where body has colons - body takes everything between first and last colon
  TEST_ASSERT_TRUE(parse_notify_serial("Title:body:with:colons:warning", &n));
  TEST_ASSERT_EQUAL_STRING("Title", n.title);
  TEST_ASSERT_EQUAL_STRING("body:with:colons", n.body);
  TEST_ASSERT_EQUAL(LEVEL_WARNING, n.level);
}

void test_serial_empty_fails() {
  Notification n;
  TEST_ASSERT_FALSE(parse_notify_serial("", &n));
}

int main(int argc, char** argv) {
  (void)argc; (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_json_full);
  RUN_TEST(test_json_default_level);
  RUN_TEST(test_json_missing_body);
  RUN_TEST(test_json_invalid_level_falls_back);
  RUN_TEST(test_json_no_title_fails);
  RUN_TEST(test_json_malformed);
  RUN_TEST(test_serial_title_body);
  RUN_TEST(test_serial_title_body_level);
  RUN_TEST(test_serial_title_only);
  RUN_TEST(test_serial_body_with_colons);
  RUN_TEST(test_serial_empty_fails);
  return UNITY_END();
}
