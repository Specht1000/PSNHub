#include <string.h>
#include <unity.h>

#include "core.h"

using namespace core;

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------- debouncer
void test_debouncer_needs_threshold_samples() {
  Debouncer d(3);
  TEST_ASSERT_FALSE(d.update(true));
  TEST_ASSERT_FALSE(d.update(true));
  TEST_ASSERT_TRUE(d.update(true));
}

void test_debouncer_ignores_glitch() {
  Debouncer d(3);
  d.update(true);
  d.update(true);
  d.update(false);  // bounce resets the count
  TEST_ASSERT_FALSE(d.update(true));
  TEST_ASSERT_FALSE(d.pressed());
}

// ---------------------------------------------------------------- axes
void test_axis_centre_and_deadzone_is_zero() {
  AxisCalibration cal{2000, 800, 3200, 100};
  TEST_ASSERT_EQUAL_INT8(0, mapAxis(2000, cal));
  TEST_ASSERT_EQUAL_INT8(0, mapAxis(2099, cal));
  TEST_ASSERT_EQUAL_INT8(0, mapAxis(1901, cal));
}

void test_axis_full_travel_and_clamp() {
  AxisCalibration cal{2000, 800, 3200, 100};
  TEST_ASSERT_EQUAL_INT8(127, mapAxis(3200, cal));
  TEST_ASSERT_EQUAL_INT8(-127, mapAxis(800, cal));
  TEST_ASSERT_EQUAL_INT8(127, mapAxis(4095, cal));
  TEST_ASSERT_EQUAL_INT8(-127, mapAxis(0, cal));
}

void test_axis_invert() {
  AxisCalibration cal{2000, 800, 3200, 100};
  TEST_ASSERT_EQUAL_INT8(-127, mapAxis(3200, cal, true));
}

void test_smoother_starts_at_first_sample() {
  Smoother s(2);
  TEST_ASSERT_EQUAL_INT(1000, s.update(1000));
  int v = s.update(2000);
  TEST_ASSERT_TRUE(v > 1000 && v < 2000);
}

// ---------------------------------------------------------------- hat
void test_hat_directions() {
  TEST_ASSERT_EQUAL_UINT8(0, hatFromDpad(false, false, false, false));
  TEST_ASSERT_EQUAL_UINT8(1, hatFromDpad(true, false, false, false));
  TEST_ASSERT_EQUAL_UINT8(2, hatFromDpad(true, false, false, true));
  TEST_ASSERT_EQUAL_UINT8(5, hatFromDpad(false, true, false, false));
  TEST_ASSERT_EQUAL_UINT8(8, hatFromDpad(true, false, true, false));
  TEST_ASSERT_EQUAL_UINT8(0, hatFromDpad(true, true, false, false));  // cancel
}

// ---------------------------------------------------------------- protocol
static bool parse(const char* s, Message& m) { return parseMessage(s, strlen(s), m); }

void test_parse_ping_with_seq() {
  Message m;
  TEST_ASSERT_TRUE(parse("{\"v\":1,\"type\":\"ping\",\"seq\":42}", m));
  TEST_ASSERT_EQUAL(static_cast<int>(MsgType::Ping), static_cast<int>(m.type));
  TEST_ASSERT_EQUAL_INT32(42, m.seq);
}

void test_parse_led() {
  Message m;
  TEST_ASSERT_TRUE(parse("{\"v\":1,\"type\":\"led\",\"seq\":1,\"rgb\":[10,20,255]}", m));
  TEST_ASSERT_EQUAL_UINT8(10, m.rgb[0]);
  TEST_ASSERT_EQUAL_UINT8(20, m.rgb[1]);
  TEST_ASSERT_EQUAL_UINT8(255, m.rgb[2]);
}

void test_parse_led_rejects_out_of_range() {
  Message m;
  TEST_ASSERT_FALSE(parse("{\"v\":1,\"type\":\"led\",\"rgb\":[10,20,256]}", m));
  TEST_ASSERT_FALSE(parse("{\"v\":1,\"type\":\"led\",\"rgb\":[10,20]}", m));
}

void test_parse_trophy() {
  Message m;
  TEST_ASSERT_TRUE(parse("{\"v\":1,\"type\":\"trophy\",\"grade\":\"P\"}", m));
  TEST_ASSERT_EQUAL_CHAR('P', m.grade);
  TEST_ASSERT_FALSE(parse("{\"v\":1,\"type\":\"trophy\",\"grade\":\"X\"}", m));
}

void test_parse_stats_from_app_payload() {
  Message m;
  const char* s =
      "{\"v\":1,\"type\":\"stats\",\"lvl\":439,\"t\":[1,2,3,4],\"games\":276,"
      "\"near\":[\"Title\",95],\"last\":\"Title\"}";
  TEST_ASSERT_TRUE(parse(s, m));
  TEST_ASSERT_EQUAL(static_cast<int>(MsgType::Stats), static_cast<int>(m.type));
  TEST_ASSERT_EQUAL_INT8(95, m.nearPct);
}

void test_parse_stats_near_with_escaped_title() {
  Message m;
  TEST_ASSERT_TRUE(parse("{\"v\":1,\"type\":\"stats\",\"near\":[\"A \\\"B\\\" C\",42]}", m));
  TEST_ASSERT_EQUAL_INT8(42, m.nearPct);
  TEST_ASSERT_TRUE(parse("{\"v\":1,\"type\":\"stats\"}", m));
  TEST_ASSERT_EQUAL_INT8(-1, m.nearPct);
}

void test_format_button() {
  char buf[64];
  formatButton(buf, sizeof(buf), "home");
  TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"type\":\"button\",\"name\":\"home\"}\n", buf);
}

void test_parse_rejects_bad_version_and_type() {
  Message m;
  TEST_ASSERT_FALSE(parse("{\"v\":2,\"type\":\"ping\"}", m));
  TEST_ASSERT_FALSE(parse("{\"v\":1,\"type\":\"reboot\"}", m));
  TEST_ASSERT_FALSE(parse("not json", m));
}

void test_parse_rejects_too_long() {
  char big[kMaxLine + 2];
  memset(big, ' ', sizeof(big));
  Message m;
  TEST_ASSERT_FALSE(parseMessage(big, sizeof(big), m));
}

void test_format_ack_and_error() {
  char buf[96];
  formatAck(buf, sizeof(buf), 7);
  TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"type\":\"ack\",\"seq\":7}\n", buf);
  formatError(buf, sizeof(buf), -1, "too_long");
  TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"type\":\"error\",\"seq\":-1,\"code\":\"too_long\"}\n", buf);
}

void test_nav_direction() {
  using core::NavDir;
  TEST_ASSERT(core::navDirection(false, false, false, false, 0, 0) == NavDir::None);
  TEST_ASSERT(core::navDirection(true, false, false, false, 0, 0) == NavDir::Up);
  TEST_ASSERT(core::navDirection(false, false, false, true, 0, 0) == NavDir::Right);
  // D-pad wins over the stick.
  TEST_ASSERT(core::navDirection(false, true, false, false, -127, 0) == NavDir::Down);
  // Stick: below threshold is nothing, dominant axis wins, Y negative = up.
  TEST_ASSERT(core::navDirection(false, false, false, false, 70, -60) == NavDir::None);
  TEST_ASSERT(core::navDirection(false, false, false, false, 30, -100) == NavDir::Up);
  TEST_ASSERT(core::navDirection(false, false, false, false, -120, 90) == NavDir::Left);
  TEST_ASSERT_EQUAL_STRING("left", core::navName(NavDir::Left));
  TEST_ASSERT_NULL(core::navName(NavDir::None));
}

void test_nav_repeater() {
  using core::NavDir;
  core::NavRepeater r;
  TEST_ASSERT_FALSE(r.update(NavDir::None, 0));
  TEST_ASSERT_TRUE(r.update(NavDir::Down, 1000));      // first press fires
  TEST_ASSERT_FALSE(r.update(NavDir::Down, 1399));     // held, before first repeat
  TEST_ASSERT_TRUE(r.update(NavDir::Down, 1400));      // first repeat
  TEST_ASSERT_FALSE(r.update(NavDir::Down, 1519));
  TEST_ASSERT_TRUE(r.update(NavDir::Down, 1520));      // then every 120 ms
  TEST_ASSERT_TRUE(r.update(NavDir::Left, 1530));      // new direction fires at once
  TEST_ASSERT_FALSE(r.update(NavDir::None, 1540));
  TEST_ASSERT_TRUE(r.update(NavDir::Left, 1550));      // release and press again
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_debouncer_needs_threshold_samples);
  RUN_TEST(test_debouncer_ignores_glitch);
  RUN_TEST(test_axis_centre_and_deadzone_is_zero);
  RUN_TEST(test_axis_full_travel_and_clamp);
  RUN_TEST(test_axis_invert);
  RUN_TEST(test_smoother_starts_at_first_sample);
  RUN_TEST(test_hat_directions);
  RUN_TEST(test_parse_ping_with_seq);
  RUN_TEST(test_parse_led);
  RUN_TEST(test_parse_led_rejects_out_of_range);
  RUN_TEST(test_parse_trophy);
  RUN_TEST(test_parse_stats_from_app_payload);
  RUN_TEST(test_parse_stats_near_with_escaped_title);
  RUN_TEST(test_format_button);
  RUN_TEST(test_parse_rejects_bad_version_and_type);
  RUN_TEST(test_parse_rejects_too_long);
  RUN_TEST(test_format_ack_and_error);
  RUN_TEST(test_nav_direction);
  RUN_TEST(test_nav_repeater);
  return UNITY_END();
}
