// test_core0_panel_tokens — panel/tokens.h against the design of record (lib/core0_panel/design/*.json, Mk1).
// The expected values are written here with the JSON key they come from: change the JSON, then tokens.h, then this.
#include <unity.h>
#include <panel/panel.h>
#include "test_helpers.h"  // the test kit: native port and mocks

void setUp() {}
void tearDown() {}

static void test_geometry() {
  TEST_ASSERT_EQUAL_INT16(128, panel::kW);           // tokens.json display.w
  TEST_ASSERT_EQUAL_INT16(64, panel::kH);            // display.h
  TEST_ASSERT_EQUAL_INT16(13, panel::kRowH);         // menu.row_h
  TEST_ASSERT_EQUAL_UINT8(4, panel::kRows);          // menu.visible_rows
  TEST_ASSERT_EQUAL_INT16(123, panel::kValueRightX); // menu.value_right_x "123 (Mk1)"
  TEST_ASSERT_EQUAL_INT16(55, panel::kHintY);        // key_hint.row_y "55 (Mk1)"
  TEST_ASSERT_EQUAL_INT16(11, panel::kIconShift);    // menu.row_icons "label shifts 11 px"
  // The rows fit between the title bar and the hint row.
  TEST_ASSERT_TRUE(panel::kBodyY + panel::kRows * panel::kRowH <= panel::kH + 1);
}

static void test_motion() {
  TEST_ASSERT_EQUAL_UINT16(80, panel::kGlideMs);       // motion.json highlight_glide.ms
  TEST_ASSERT_EQUAL_UINT16(160, panel::kSlideMs);      // kinds.deeper.ms / kinds.back.ms
  TEST_ASSERT_EQUAL_UINT16(200, panel::kUpMs);         // kinds.moment.ms
  TEST_ASSERT_EQUAL_UINT16(250, panel::kFadeMs);       // kinds.moment_end.ms
  TEST_ASSERT_EQUAL_UINT16(1000, panel::kMarqueeDelayMs);  // marquee.delay_ms
  TEST_ASSERT_EQUAL_UINT16(30, panel::kMarqueePxPerS);     // marquee.speed_px_s
  TEST_ASSERT_EQUAL_UINT16(800, panel::kMarqueeEndMs);     // marquee.pause_end_ms
  TEST_ASSERT_TRUE(panel::kFadeMs <= 300);                 // rules.max_transition_ms
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_geometry);
  RUN_TEST(test_motion);
  return UNITY_END();
}
