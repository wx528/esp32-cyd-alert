#include <unity.h>
#include <string.h>
#include "display_state.h"

void test_init_starts_in_setup() {
  DisplayState ds;
  display_state_init(&ds);
  TEST_ASSERT_EQUAL(STATE_SETUP, ds.state);
}

void test_setup_to_list() {
  DisplayState ds;
  display_state_init(&ds);
  display_state_goto_list(&ds);
  TEST_ASSERT_EQUAL(STATE_LIST, ds.state);
}

void test_list_to_alert() {
  DisplayState ds;
  display_state_init(&ds);
  display_state_goto_list(&ds);
  Notification n = {"Title", "Body", LEVEL_CRITICAL, 1000};
  TEST_ASSERT_TRUE(display_state_show_alert(&ds, &n, 2000));
  TEST_ASSERT_EQUAL(STATE_FULLSCREEN_ALERT, ds.state);
  TEST_ASSERT_EQUAL_STRING("Title", ds.currentAlert.title);
  TEST_ASSERT_EQUAL(2000, ds.alertStartMs);
}

void test_alert_timeout_to_list() {
  DisplayState ds;
  display_state_init(&ds);
  display_state_goto_list(&ds);
  Notification n = {"X", "y", LEVEL_NORMAL, 0};
  display_state_show_alert(&ds, &n, 1000);
  // 4999ms - not yet
  TEST_ASSERT_FALSE(display_state_update(&ds, 1000 + 4999));
  TEST_ASSERT_EQUAL(STATE_FULLSCREEN_ALERT, ds.state);
  // 5000ms - timeout
  TEST_ASSERT_TRUE(display_state_update(&ds, 1000 + 5000));
  TEST_ASSERT_EQUAL(STATE_LIST, ds.state);
}

void test_dismiss_alert() {
  DisplayState ds;
  display_state_init(&ds);
  display_state_goto_list(&ds);
  Notification n = {"X", "y", LEVEL_NORMAL, 0};
  display_state_show_alert(&ds, &n, 1000);
  TEST_ASSERT_TRUE(display_state_dismiss(&ds));
  TEST_ASSERT_EQUAL(STATE_LIST, ds.state);
}

void test_dismiss_in_list_noop() {
  DisplayState ds;
  display_state_init(&ds);
  display_state_goto_list(&ds);
  TEST_ASSERT_FALSE(display_state_dismiss(&ds));
  TEST_ASSERT_EQUAL(STATE_LIST, ds.state);
}

void test_new_alert_replaces_current_and_resets_timer() {
  DisplayState ds;
  display_state_init(&ds);
  display_state_goto_list(&ds);
  Notification a = {"A", "a", LEVEL_NORMAL, 0};
  Notification b = {"B", "b", LEVEL_WARNING, 0};
  display_state_show_alert(&ds, &a, 1000);
  // New alert at 3000ms
  TEST_ASSERT_TRUE(display_state_show_alert(&ds, &b, 3000));
  TEST_ASSERT_EQUAL_STRING("B", ds.currentAlert.title);
  TEST_ASSERT_EQUAL(3000, ds.alertStartMs);
  // 3000 + 4999 should still be alert (timer reset)
  TEST_ASSERT_FALSE(display_state_update(&ds, 3000 + 4999));
  // 3000 + 5000 should timeout
  TEST_ASSERT_TRUE(display_state_update(&ds, 3000 + 5000));
}

void test_show_alert_in_setup_ignored() {
  DisplayState ds;
  display_state_init(&ds);
  // Still in SETUP
  Notification n = {"X", "y", LEVEL_NORMAL, 0};
  TEST_ASSERT_FALSE(display_state_show_alert(&ds, &n, 1000));
  TEST_ASSERT_EQUAL(STATE_SETUP, ds.state);
}

int main(int argc, char** argv) {
  (void)argc; (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_init_starts_in_setup);
  RUN_TEST(test_setup_to_list);
  RUN_TEST(test_list_to_alert);
  RUN_TEST(test_alert_timeout_to_list);
  RUN_TEST(test_dismiss_alert);
  RUN_TEST(test_dismiss_in_list_noop);
  RUN_TEST(test_new_alert_replaces_current_and_resets_timer);
  RUN_TEST(test_show_alert_in_setup_ignored);
  return UNITY_END();
}
