// test_core0_panel_kit — panel::kit drawing rules (core0-panel 0.4.0), against MockGfx: every glyph is 6 px wide
// and drawn as a 1 px underline at the baseline, so positions can be read straight off the framebuffer.
// The rules come from REMtrak's 007 kit (design/b-mk1 generator); the library carries them unchanged.
#include <unity.h>
#include <string.h>
#include <panel/kit.h>
#include <panel/fonts.h>
#include "test_helpers.h"
#include "mock_panel.h"

using core0::Bitmap;
using panel::kit::Digits;
using panel::kit::Font;
using panel::kit::RowKind;

static MockGfx g;

void setUp() { g.reset(); }
void tearDown() {}

static bool px(int x, int y) { return g.fb[y * MockGfx::W + x] != 0; }

// ---- text -----------------------------------------------------------------------------------------------------------

static void test_upper() {
  char out[16];
  panel::kit::upper("abc!1 Zz", out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("ABC!1 ZZ", out);
  panel::kit::upper("abcdef", out, 4);  // truncated, still terminated
  TEST_ASSERT_EQUAL_STRING("ABC", out);
}

static void test_fit_text() {
  char out[32];
  TEST_ASSERT_EQUAL_STRING("HELLO", panel::kit::fit_text(g, Font::Ui, "HELLO", 60, out, sizeof(out)));
  // 12 chars = 72 px into 60: drop characters until text + "..." fits (7 + 3 = 10 chars = 60 px).
  TEST_ASSERT_EQUAL_STRING("ABCDEFG...", panel::kit::fit_text(g, Font::Ui, "ABCDEFGHIJKL", 60, out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("", panel::kit::fit_text(g, Font::Ui, "", 60, out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("", panel::kit::fit_text(g, Font::Ui, nullptr, 60, out, sizeof(out)));
  // A box one glyph wide: the "..." still marks the cut.
  TEST_ASSERT_EQUAL_STRING("...", panel::kit::fit_text(g, Font::Ui, "ABCDEF", 6, out, sizeof(out)));
}

static void test_wrap_text() {
  // 60 px = 10 glyphs: "one two" / "three four".
  TEST_ASSERT_EQUAL_UINT8(2, panel::kit::wrap_text(g, 0, 10, Font::Ui, "one two three four", 60, 10, 3));
  TEST_ASSERT_TRUE(px(0, 10));
  TEST_ASSERT_TRUE(px(0, 20));
  TEST_ASSERT_FALSE(px(0, 30));
  g.reset();
  TEST_ASSERT_EQUAL_UINT8(1, panel::kit::wrap_text(g, 0, 10, Font::Ui, "one two three four", 60, 10, 1));
  TEST_ASSERT_FALSE(px(0, 20));
  // Caps text is upper-cased.
  g.reset();
  panel::kit::wrap_text(g, 0, 10, Font::Caps, "hi", 60, 10, 1);
  TEST_ASSERT_EQUAL_STRING("HI", g.last_text);
  TEST_ASSERT_EQUAL_UINT8(0, panel::kit::wrap_text(g, 0, 10, Font::Ui, "x", 60, 10, 0));
}

static void test_marquee_offset() {
  // 100 px text in a 40 px box: travel 60 px at 30 px/s = 2000 ms; cycle 1000 + 2000 + 800 = 3800 ms.
  TEST_ASSERT_EQUAL_INT16(0, panel::kit::marquee_offset(40, 40, 5000));  // fits: never moves
  TEST_ASSERT_EQUAL_INT16(0, panel::kit::marquee_offset(100, 40, 0));
  TEST_ASSERT_EQUAL_INT16(0, panel::kit::marquee_offset(100, 40, 999));
  TEST_ASSERT_EQUAL_INT16(0, panel::kit::marquee_offset(100, 40, 1000));
  TEST_ASSERT_EQUAL_INT16(30, panel::kit::marquee_offset(100, 40, 2000));
  TEST_ASSERT_EQUAL_INT16(60, panel::kit::marquee_offset(100, 40, 3000));
  TEST_ASSERT_EQUAL_INT16(60, panel::kit::marquee_offset(100, 40, 3799));  // hold at the end
  TEST_ASSERT_EQUAL_INT16(0, panel::kit::marquee_offset(100, 40, 3800));   // restart
  TEST_ASSERT_EQUAL_INT16(30, panel::kit::marquee_offset(100, 40, 5800));
}

// ---- chrome ---------------------------------------------------------------------------------------------------------

static void test_header_crumb() {
  // Crumb + title fit: 3 + 18 + 30 + 9 = 60 <= 125 - 36 (pos "01/05" = 30 + 6). Draws crumb, title, pos.
  TEST_ASSERT_EQUAL_INT16(panel::kBodyY, panel::kit::header(g, "ALARM", "01/05", "SET"));
  TEST_ASSERT_EQUAL_INT(3, g.text_calls);
  TEST_ASSERT_TRUE(px(0, 0));  // the title bar
  // Long title: 3 + 18 + 66 + 9 = 96 > 89, so the crumb is dropped (title, pos).
  g.reset();
  panel::kit::header(g, "LONGTITLEXX", "01/05", "SET");
  TEST_ASSERT_EQUAL_INT(2, g.text_calls);
  TEST_ASSERT_EQUAL_STRING("01/05", g.last_text);
  // The same title with nothing on the right: 96 <= 125, the crumb is back.
  g.reset();
  panel::kit::header(g, "LONGTITLEXX", nullptr, "SET");
  TEST_ASSERT_EQUAL_INT(2, g.text_calls);
  TEST_ASSERT_EQUAL_STRING("LONGTITLEXX", g.last_text);
}

// ---- rows -----------------------------------------------------------------------------------------------------------

static const uint8_t kSolid8[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const Bitmap kIcon8 = {8, 8, kSolid8};

static void test_row_action_and_selection() {
  const int16_t y = 24;
  panel::kit::row(g, y, "Label", RowKind::Action, nullptr, false, false);
  TEST_ASSERT_TRUE(px(panel::kInset, y + 9));  // label baseline at x 10
  TEST_ASSERT_FALSE(px(panel::kInset - 1, y + 9));
  TEST_ASSERT_FALSE(px(0, y));                 // no frame
  g.reset();
  panel::kit::row(g, y, "Label", RowKind::Action, nullptr, false, true);
  TEST_ASSERT_TRUE(px(0, y));                  // frame at the row's y
  TEST_ASSERT_TRUE(px(127, y + panel::kRowH - 1));
  TEST_ASSERT_FALSE(px(0, y - 1));
  TEST_ASSERT_FALSE(px(0, y + panel::kRowH));
}

static void test_row_icon_shift() {
  const int16_t y = 11;
  panel::kit::row(g, y, "Label", RowKind::Action, nullptr, false, false, &kIcon8);
  TEST_ASSERT_TRUE(px(panel::kInset, y + 3));  // the icon at (10, y + 3)
  const int16_t lx = panel::kInset + panel::kIconShift;  // 21
  TEST_ASSERT_EQUAL_INT16(21, lx);
  TEST_ASSERT_TRUE(px(lx, y + 9));
  TEST_ASSERT_FALSE(px(lx - 1, y + 9));
}

static void test_row_toggle() {
  const int16_t y = 11;
  panel::kit::row(g, y, "T", RowKind::Toggle, nullptr, true, false);
  TEST_ASSERT_TRUE(px(116, y + 3));   // box outline
  TEST_ASSERT_TRUE(px(118, y + 5));   // filled centre
  g.reset();
  panel::kit::row(g, y, "T", RowKind::Toggle, nullptr, false, false);
  TEST_ASSERT_TRUE(px(116, y + 3));
  TEST_ASSERT_FALSE(px(118, y + 5));
  g.reset();
  panel::kit::toggle_box(g, 0, 0, true);
  TEST_ASSERT_TRUE(px(0, 0));
  TEST_ASSERT_TRUE(px(6, 6));
  TEST_ASSERT_FALSE(px(1, 1));
  TEST_ASSERT_TRUE(px(2, 2));
  TEST_ASSERT_TRUE(px(4, 4));
  TEST_ASSERT_FALSE(px(5, 5));
}

static void test_row_submenu_value_info() {
  const int16_t y = 11, base = y + 9;
  // Submenu: value right-aligned at 116, the › at 120.
  panel::kit::row(g, y, "S", RowKind::Submenu, "ON", false, false);
  TEST_ASSERT_TRUE(px(115, base));
  TEST_ASSERT_FALSE(px(116, base));
  TEST_ASSERT_EQUAL_STRING("ON", g.last_text);
  // Value: right edge 123; short values keep the UI font, long ones (> 48 px) use Small.
  g.reset();
  panel::kit::row(g, y, "V", RowKind::Value, "ABC", false, false);
  TEST_ASSERT_TRUE(px(panel::kValueRightX - 1, base));
  TEST_ASSERT_FALSE(px(panel::kValueRightX, base));
  TEST_ASSERT_TRUE(px(panel::kValueRightX - 18, base));
  TEST_ASSERT_FALSE(px(panel::kValueRightX - 19, base));
  TEST_ASSERT_TRUE(g.font == panel::kFontUi);
  g.reset();
  panel::kit::row(g, y, "V", RowKind::Value, "ABCDEFGHI", false, false);
  TEST_ASSERT_TRUE(g.font == panel::kFontCaps);
  // Info longer than 60 px: cut with "..." unless selected with a marquee, which skips whole glyphs.
  g.reset();
  panel::kit::row(g, y, "I", RowKind::Info, "ABCDEFGHIJKLMNOP", false, false);
  TEST_ASSERT_EQUAL_STRING("ABCDEFG...", g.last_text);
  g.reset();
  panel::kit::row(g, y, "I", RowKind::Info, "ABCDEFGHIJKLMNOP", false, true, nullptr, 12);
  TEST_ASSERT_EQUAL_STRING("CDEFGHIJKL", g.last_text);
}

static void test_row_status() {
  const int16_t y = 11;
  panel::kit::row(g, y, "ignored", RowKind::Status, "wifi off", false, true);
  TEST_ASSERT_EQUAL_STRING("[ WIFI OFF ]", g.last_text);
  TEST_ASSERT_EQUAL_INT(1, g.text_calls);   // no label, no selection
  TEST_ASSERT_FALSE(px(0, y));
  TEST_ASSERT_TRUE(px(panel::kInset, y + 11));      // dotted rule
  TEST_ASSERT_FALSE(px(panel::kInset + 1, y + 11));
}

// ---- digits ---------------------------------------------------------------------------------------------------------

static void test_digits_width() {
  TEST_ASSERT_EQUAL_INT16(0, panel::kit::digits_width(Digits::M, ""));
  TEST_ASSERT_EQUAL_INT16(14, panel::kit::digits_width(Digits::M, "1"));
  TEST_ASSERT_EQUAL_INT16(4 * 14 + 3 + 4 * 3, panel::kit::digits_width(Digits::M, "12:34"));    // 71
  TEST_ASSERT_EQUAL_INT16(4 * 25 + 4 + 4 * 4, panel::kit::digits_width(Digits::XL, "12:34"));   // 120
  TEST_ASSERT_EQUAL_INT16(panel::kit::digits_width(Digits::XL, "12:34"),
                          panel::kit::digits_width(Digits::XL, " 2:34"));  // a blank cell is a full cell
}

// ---- more parts (T043, SC-006) --------------------------------------------------------------------------------------

static void test_hline_rbox() {
  panel::kit::hline(g, 0, 0, 10, true);  // dotted: every other pixel
  TEST_ASSERT_TRUE(px(0, 0));
  TEST_ASSERT_FALSE(px(1, 0));
  TEST_ASSERT_TRUE(px(2, 0));
  g.reset();
  panel::kit::rbox(g, 0, 0, 10, 10, 2, false);  // corner cut when (r-cx)+(r-cy) > r
  TEST_ASSERT_FALSE(px(0, 0));
  TEST_ASSERT_FALSE(px(1, 0));
  TEST_ASSERT_TRUE(px(2, 0));
  TEST_ASSERT_TRUE(px(0, 2));
  TEST_ASSERT_FALSE(px(1, 1));  // outline only
  g.reset();
  panel::kit::rbox(g, 0, 0, 10, 10, 2, true);
  TEST_ASSERT_TRUE(px(1, 1));
  TEST_ASSERT_FALSE(px(0, 0));
}

static void test_keychip_and_hints() {
  TEST_ASSERT_EQUAL_INT16(22, panel::kit::keychip(g, 0, 0, "SEL"));  // 3 glyphs + 4
  TEST_ASSERT_TRUE(px(0, 0));
  TEST_ASSERT_TRUE(px(21, 8));
  TEST_ASSERT_FALSE(px(22, 0));
  TEST_ASSERT_FALSE(px(2, 7));  // the key is drawn black on the chip
  TEST_ASSERT_TRUE(px(1, 7));
  g.reset();
  panel::kit::hints(g, "SEL", "ok");
  TEST_ASSERT_TRUE(px(1, panel::kHintY));  // chip from x 1 at the hint row
  TEST_ASSERT_EQUAL_STRING("OK", g.last_text);  // actions are upper-cased
}

static void test_moment() {
  TEST_ASSERT_EQUAL_INT16(44, panel::kit::moment(g, "T", &kIcon8, "Hi", "x"));  // 25 + 10 + 1 + 8
  TEST_ASSERT_TRUE(px(panel::kGlyphX, panel::kGlyphY));  // the glyph
  TEST_ASSERT_TRUE(px(panel::kGlyphX + 8 + 6, 25));      // headline beside it
  TEST_ASSERT_FALSE(px(panel::kGlyphX + 8 + 5, 25));
  g.reset();
  panel::kit::moment(g, "T", nullptr, "Hi");
  TEST_ASSERT_TRUE(px(4, 25));  // no glyph: text from x 4
}

static void test_progress() {
  panel::kit::progress(g, 0, 0, 42, 500);  // 10 blocks, half lit
  TEST_ASSERT_TRUE(px(0, 0));
  TEST_ASSERT_TRUE(px(41, 6));
  TEST_ASSERT_TRUE(px(18, 2));   // block 5
  TEST_ASSERT_FALSE(px(22, 2));  // block 6
  g.reset();
  panel::kit::progress(g, 0, 0, 42, 1200);  // clamped to full
  TEST_ASSERT_TRUE(px(38, 2));
}

static void test_steps() {
  panel::kit::steps(g, 10, 50, 20, nullptr, 3, 1, -1, true);  // dots at x 10, 30, 50
  TEST_ASSERT_TRUE(px(10, 20));   // done: filled
  TEST_ASSERT_FALSE(px(30, 20));  // current, ring: hollow
  TEST_ASSERT_TRUE(px(30, 17));
  TEST_ASSERT_TRUE(px(50, 20));   // to come: a 3x3 dot
  TEST_ASSERT_FALSE(px(48, 20));
  TEST_ASSERT_TRUE(px(20, 20));   // the track
  g.reset();
  panel::kit::steps(g, 10, 50, 20, nullptr, 3, 1, -1, false);  // the blink: current filled
  TEST_ASSERT_TRUE(px(30, 20));
  g.reset();
  panel::kit::steps(g, 10, 50, 20, nullptr, 3, 1, -1, true);
  const int plain = g.count_set();
  g.reset();
  panel::kit::steps(g, 10, 50, 20, nullptr, 3, 1, 2, true);  // failed at 2: a cross, not the dot
  TEST_ASSERT_TRUE(g.count_set() != plain);
}

static void test_vu() {
  panel::kit::vu(g, 0, 0, 50, 80, 10);  // 5 lit, peak segment 8
  TEST_ASSERT_TRUE(px(0, 7));
  TEST_ASSERT_FALSE(px(0, 5));    // segment 0 is 2 px high
  TEST_ASSERT_TRUE(px(26, 7));    // segment 6 unlit: one dot
  TEST_ASSERT_FALSE(px(25, 7));
  TEST_ASSERT_TRUE(px(35, 2));    // the peak, 6 px high
}

static void test_scale() {
  panel::kit::scale(g, 0, 30, 101, 5, 10);  // ticks every 10 px; long at 0, 5, 10
  TEST_ASSERT_TRUE(px(50, 26));
  TEST_ASSERT_FALSE(px(10, 26));
  TEST_ASSERT_TRUE(px(10, 28));
  TEST_ASSERT_TRUE(px(50, 32));   // the bar to the value
  TEST_ASSERT_FALSE(px(51, 32));
  TEST_ASSERT_TRUE(px(50, 34));   // the ▲ under it
  g.reset();
  panel::kit::scale(g, 0, 30, 101, 5, 0);
  TEST_ASSERT_EQUAL_INT(0, g.count_set());
}

static void test_battery_glyph() {
  panel::kit::battery_glyph(g, 0, 0, 30, 14, 100, 2, 5, false);  // 5 segments, 3 px each, 2 px gaps
  TEST_ASSERT_TRUE(px(3, 3));
  TEST_ASSERT_FALSE(px(6, 3));
  TEST_ASSERT_TRUE(px(31, 7));    // the nub
  g.reset();
  panel::kit::battery_glyph(g, 0, 0, 30, 14, 40, 2, 5, false);
  TEST_ASSERT_TRUE(px(8, 3));
  TEST_ASSERT_FALSE(px(13, 3));
  g.reset();
  panel::kit::battery_glyph(g, 0, 0, 30, 14, 0, 2, 5, false);
  TEST_ASSERT_FALSE(px(3, 3));
}

static void test_day_boxes() {
  panel::kit::day_boxes(g, 40, 0x05, 1);  // Mon and Wed on, cursor on Tue; boxes from x 5 every 17 px
  TEST_ASSERT_TRUE(px(6, 41));    // Mon filled
  TEST_ASSERT_FALSE(px(23, 41));  // Tue outline
  TEST_ASSERT_TRUE(px(40, 41));   // Wed filled
  TEST_ASSERT_TRUE(px(22, 55));   // cursor bar under Tue
  TEST_ASSERT_FALSE(px(5, 55));
}

static void test_button_popup() {
  panel::kit::button(g, 0, 0, 40, "No", true);
  TEST_ASSERT_TRUE(px(5, 5));
  g.reset();
  panel::kit::button(g, 0, 0, 40, "No", false);
  TEST_ASSERT_TRUE(px(0, 0));
  TEST_ASSERT_FALSE(px(5, 5));
  g.reset();
  g.clear(core0::Color::White);
  panel::kit::popup(g, 10, 10, 20, 10);
  TEST_ASSERT_FALSE(px(15, 15));  // the card is cleared
  TEST_ASSERT_TRUE(px(10, 10));   // its frame
  g.reset();
  panel::kit::popup(g, 10, 10, 20, 10);
  TEST_ASSERT_TRUE(px(30, 11));   // shadow right
  TEST_ASSERT_FALSE(px(30, 10));
  TEST_ASSERT_TRUE(px(11, 20));   // shadow below
  TEST_ASSERT_FALSE(px(10, 20));
}

static void test_digits_draw() {
  TEST_ASSERT_EQUAL_INT16(37, panel::kit::digits(g, Digits::M, 0, 0, "1:2"));
  TEST_ASSERT_EQUAL_INT16(panel::kit::digits_width(Digits::M, "1:2"), 37);
  TEST_ASSERT_TRUE(px(17, 5));    // colon dot
  g.reset();
  panel::kit::digits(g, Digits::M, 0, 0, "1:2", false);  // colon off (blink)
  TEST_ASSERT_FALSE(px(17, 5));
}

static void test_time_editor_digits() {
  panel::kit::time_editor_digits(g, "07", "45", 1);  // minutes: underline at x 70, y 51
  TEST_ASSERT_TRUE(px(70, 51));
  TEST_ASSERT_FALSE(px(4, 51));
  TEST_ASSERT_TRUE(px(97, 10));   // ▲ above the field
  g.reset();
  panel::kit::time_editor_digits(g, "07", "45", 0);
  TEST_ASSERT_TRUE(px(4, 51));
  TEST_ASSERT_FALSE(px(70, 51));
  g.reset();
  panel::kit::time_editor_digits(g, "07", "45", -1);  // saving: no marks
  TEST_ASSERT_FALSE(px(4, 51));
  TEST_ASSERT_FALSE(px(70, 51));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_upper);
  RUN_TEST(test_fit_text);
  RUN_TEST(test_wrap_text);
  RUN_TEST(test_marquee_offset);
  RUN_TEST(test_header_crumb);
  RUN_TEST(test_row_action_and_selection);
  RUN_TEST(test_row_icon_shift);
  RUN_TEST(test_row_toggle);
  RUN_TEST(test_row_submenu_value_info);
  RUN_TEST(test_row_status);
  RUN_TEST(test_digits_width);
  RUN_TEST(test_hline_rbox);
  RUN_TEST(test_keychip_and_hints);
  RUN_TEST(test_moment);
  RUN_TEST(test_progress);
  RUN_TEST(test_steps);
  RUN_TEST(test_vu);
  RUN_TEST(test_scale);
  RUN_TEST(test_battery_glyph);
  RUN_TEST(test_day_boxes);
  RUN_TEST(test_button_popup);
  RUN_TEST(test_digits_draw);
  RUN_TEST(test_time_editor_digits);
  return UNITY_END();
}
