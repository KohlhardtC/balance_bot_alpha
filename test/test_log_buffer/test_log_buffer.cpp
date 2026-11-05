// Laptop tests for LogBuffer (docs/slices.md, slice 2.5, check 1).
#include <unity.h>

#include <string>

#include "LogBuffer.h"

void setUp() {}
void tearDown() {}

template <size_t Bytes>
static std::string textOf(const LogBuffer<Bytes>& buffer) {
  return std::string(buffer.text());
}

void test_starts_empty() {
  LogBuffer<16> buffer;
  TEST_ASSERT_EQUAL_STRING("", textOf(buffer).c_str());
}

void test_keeps_lines_in_order() {
  LogBuffer<16> buffer;
  buffer.add("one");
  buffer.add("two");
  TEST_ASSERT_EQUAL_STRING("one\ntwo\n", textOf(buffer).c_str());
}

void test_fills_exactly_without_dropping() {
  LogBuffer<8> buffer;
  buffer.add("one");
  buffer.add("two");  // 4 + 4 bytes
  TEST_ASSERT_EQUAL_STRING("one\ntwo\n", textOf(buffer).c_str());
}

void test_drops_the_oldest_whole_line() {
  LogBuffer<8> buffer;
  buffer.add("one");
  buffer.add("two");
  buffer.add("3");
  TEST_ASSERT_EQUAL_STRING("two\n3\n", textOf(buffer).c_str());
}

void test_drops_as_many_lines_as_it_needs() {
  LogBuffer<12> buffer;
  buffer.add("a");
  buffer.add("b");
  buffer.add("c");
  buffer.add("01234567");  // 6 used, 9 needed: a and b go, c stays
  TEST_ASSERT_EQUAL_STRING("c\n01234567\n", textOf(buffer).c_str());
}

void test_cuts_an_overlong_line_without_overrunning() {
  struct {
    LogBuffer<8> buffer;
    char guard[8] = "guard!!";
  } s;
  s.buffer.add("old");
  s.buffer.add("0123456789");
  TEST_ASSERT_EQUAL_STRING("0123456\n", textOf(s.buffer).c_str());
  TEST_ASSERT_EQUAL_STRING("guard!!", s.guard);
}

void test_a_line_that_fills_it_can_be_followed() {
  LogBuffer<8> buffer;
  buffer.add("0123456");
  buffer.add("next");
  TEST_ASSERT_EQUAL_STRING("next\n", textOf(buffer).c_str());
}

void test_an_empty_line_counts_as_a_line() {
  LogBuffer<8> buffer;
  buffer.add("");
  buffer.add("0123456");
  TEST_ASSERT_EQUAL_STRING("0123456\n", textOf(buffer).c_str());
}

void test_long_runs_stay_whole_lines() {
  LogBuffer<64> buffer;
  for (int i = 0; i < 1000; i++) buffer.add("line " + std::to_string(i));
  const std::string text = textOf(buffer);
  TEST_ASSERT_LESS_OR_EQUAL(64, text.size());
  TEST_ASSERT_EQUAL_CHAR('\n', text.back());
  TEST_ASSERT_EQUAL(0, text.find("line "));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, text.find("line 999\n"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_empty);
  RUN_TEST(test_keeps_lines_in_order);
  RUN_TEST(test_fills_exactly_without_dropping);
  RUN_TEST(test_drops_the_oldest_whole_line);
  RUN_TEST(test_drops_as_many_lines_as_it_needs);
  RUN_TEST(test_cuts_an_overlong_line_without_overrunning);
  RUN_TEST(test_a_line_that_fills_it_can_be_followed);
  RUN_TEST(test_an_empty_line_counts_as_a_line);
  RUN_TEST(test_long_runs_stay_whole_lines);
  return UNITY_END();
}
