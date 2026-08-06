#include <unity.h>
#include <string.h>
#include <cstdio>
#include "list_model.h"

void test_init_empty() {
  ListModel m;
  list_init(&m);
  TEST_ASSERT_EQUAL(0, list_count(&m));
  TEST_ASSERT_NULL(list_get(&m, 0));
}

void test_add_one() {
  ListModel m;
  list_init(&m);
  Notification n = {"Title", "Body", LEVEL_NORMAL, 1000};
  list_add(&m, &n);
  TEST_ASSERT_EQUAL(1, list_count(&m));
  TEST_ASSERT_EQUAL_STRING("Title", list_get(&m, 0)->title);
  TEST_ASSERT_EQUAL_STRING("Body", list_get(&m, 0)->body);
  TEST_ASSERT_EQUAL(LEVEL_NORMAL, list_get(&m, 0)->level);
}

void test_add_multiple_newest_first() {
  ListModel m;
  list_init(&m);
  Notification a = {"A", "a", LEVEL_NORMAL, 1000};
  Notification b = {"B", "b", LEVEL_WARNING, 2000};
  Notification c = {"C", "c", LEVEL_CRITICAL, 3000};
  list_add(&m, &a);
  list_add(&m, &b);
  list_add(&m, &c);
  TEST_ASSERT_EQUAL(3, list_count(&m));
  TEST_ASSERT_EQUAL_STRING("C", list_get(&m, 0)->title);  // newest first
  TEST_ASSERT_EQUAL_STRING("B", list_get(&m, 1)->title);
  TEST_ASSERT_EQUAL_STRING("A", list_get(&m, 2)->title);
}

void test_overflow_drops_oldest() {
  ListModel m;
  list_init(&m);
  for (int i = 0; i < LIST_MAX + 5; i++) {
    char t[16];
    snprintf(t, sizeof(t), "T%d", i);
    Notification n = {"", "", LEVEL_NORMAL, (uint32_t)i};
    strncpy(n.title, t, sizeof(n.title) - 1);
    list_add(&m, &n);
  }
  TEST_ASSERT_EQUAL(LIST_MAX, list_count(&m));
  // Last added should be newest (index 0)
  TEST_ASSERT_EQUAL_STRING("T24", list_get(&m, 0)->title);
  // Oldest surviving should be T5 (T0-T4 were dropped)
  TEST_ASSERT_EQUAL_STRING("T5", list_get(&m, LIST_MAX - 1)->title);
}

void test_clear() {
  ListModel m;
  list_init(&m);
  Notification n = {"X", "y", LEVEL_NORMAL, 0};
  list_add(&m, &n);
  list_add(&m, &n);
  list_clear(&m);
  TEST_ASSERT_EQUAL(0, list_count(&m));
  TEST_ASSERT_NULL(list_get(&m, 0));
}

void test_get_out_of_range() {
  ListModel m;
  list_init(&m);
  Notification n = {"X", "y", LEVEL_NORMAL, 0};
  list_add(&m, &n);
  TEST_ASSERT_NULL(list_get(&m, 1));
  TEST_ASSERT_NULL(list_get(&m, -1));
}

int main(int argc, char** argv) {
  (void)argc; (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_init_empty);
  RUN_TEST(test_add_one);
  RUN_TEST(test_add_multiple_newest_first);
  RUN_TEST(test_overflow_drops_oldest);
  RUN_TEST(test_clear);
  RUN_TEST(test_get_out_of_range);
  return UNITY_END();
}
