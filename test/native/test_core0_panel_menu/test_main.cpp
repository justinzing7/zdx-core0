// test_core0_panel_menu — panel/menu_style.h (core0-panel 0.4.0): the product tables (row icons, crumbs), the
// full-screen editor rule, and the style and motion values. Drawn on MockGfx (glyphs = 1 px underline, 6 px each).
#include <unity.h>
#include <panel/menu_style.h>
#include <panel/tokens.h>
#include "test_helpers.h"
#include "mock_panel.h"
using namespace core0;

static MockGfx g;
static int16_t s_v = 5;
static void nop() {}
static void fmt(char* b, uint8_t n) { snprintf(b, n, "x"); }

static const MenuItem kItems[] = {menu_action(7, "Alpha", nop), menu_action(8, "Beta", nop),
                                  menu_action(9, "Gamma", nop)};
static const Menu kMain = {"MENU", kItems, 3};
static const Menu kOther = {"OTHER", kItems, 3};

static const uint8_t kSolid8[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const Bitmap kIcon8 = {8, 8, kSolid8};

void setUp() {
  g.reset();
  panel::set_menu_icons(nullptr, nullptr, 0);
  panel::set_crumbs(nullptr, 0);
}
void tearDown() {}

static bool px(int x, int y) { return g.fb[y * MockGfx::W + x] != 0; }

// Draws `m` with the second row selected (so row 0, at y 11, has no frame).
static void draw(const Menu& m) {
  MenuView v = {&m, 1, 0, false, 24, 2, 3, nullptr, 0, 0};
  panel::menu_draw(g, v);
}
// Row 0 (y 11): icon at (10, 14), label underline at y 20 from x 21; without an icon the label starts at x 10.
static bool row0_has_icon() { return px(panel::kInset, 11 + 3); }

// ---- icons ----------------------------------------------------------------------------------------------------------

static void test_icons_none() {
  draw(kMain);
  TEST_ASSERT_FALSE(row0_has_icon());
  TEST_ASSERT_TRUE(px(panel::kInset, 20));
}

static void test_icons_named_menu() {
  static const panel::MenuIcon kIcons[] = {{7, &kIcon8}, {8, nullptr}};
  panel::set_menu_icons(&kMain, kIcons, 2);
  draw(kMain);
  TEST_ASSERT_TRUE(row0_has_icon());
  TEST_ASSERT_TRUE(px(panel::kInset + panel::kIconShift, 20));       // label shifted to x 21
  TEST_ASSERT_FALSE(px(panel::kInset + panel::kIconShift - 1, 20));
  TEST_ASSERT_FALSE(px(panel::kInset, 24 + 3));  // row 1 (id 8): a nullptr icon draws none
  TEST_ASSERT_FALSE(px(panel::kInset, 37 + 3));  // row 2 (id 9): no entry, no icon
  TEST_ASSERT_TRUE(px(panel::kInset, 37 + 9));   // and its label at x 10
}

static void test_icons_other_menu() {
  static const panel::MenuIcon kIcons[] = {{7, &kIcon8}};
  panel::set_menu_icons(&kMain, kIcons, 1);
  draw(kOther);
  TEST_ASSERT_FALSE(row0_has_icon());
}

// ---- crumbs ---------------------------------------------------------------------------------------------------------

static void test_crumbs() {
  TEST_ASSERT_NULL(panel::menu_crumb("SETTINGS"));  // no table
  static const panel::Crumb kCrumbs[] = {{"SETTINGS", "SET"}, {"ALARM", "AL"}};
  panel::set_crumbs(kCrumbs, 2);
  TEST_ASSERT_EQUAL_STRING("SET", panel::menu_crumb("SETTINGS"));
  TEST_ASSERT_EQUAL_STRING("AL", panel::menu_crumb("alarm"));  // case-insensitive
  TEST_ASSERT_NULL(panel::menu_crumb("ALARMS"));                // whole word only
  TEST_ASSERT_NULL(panel::menu_crumb("MENU"));
  TEST_ASSERT_NULL(panel::menu_crumb(nullptr));
}

// ---- editor rule ----------------------------------------------------------------------------------------------------

static void test_full_editor() {
  const MenuItem r = menu_range(1, "R", &s_v, 0, 99, 1);
  TEST_ASSERT_TRUE(panel::menu_full_editor(r));
  MenuItem f = r;
  f.format_value = fmt;
  TEST_ASSERT_FALSE(panel::menu_full_editor(f));
  TEST_ASSERT_FALSE(panel::menu_full_editor(menu_range(1, "R", &s_v, 0, 100, 1)));
  TEST_ASSERT_FALSE(panel::menu_full_editor(menu_range(1, "R", &s_v, -1, 10, 1)));
  TEST_ASSERT_FALSE(panel::menu_full_editor(menu_action(1, "A", nop)));
}

// ---- values ---------------------------------------------------------------------------------------------------------

static void test_style_and_motion() {
  TEST_ASSERT_EQUAL_INT16(11, panel::kMenuStyle.first_row_y);
  TEST_ASSERT_EQUAL_INT16(13, panel::kMenuStyle.row_h);
  TEST_ASSERT_EQUAL_UINT8(4, panel::kMenuStyle.rows);
  TEST_ASSERT_EQUAL_UINT16(80, panel::kMenuStyle.glide_ms);
  TEST_ASSERT_TRUE(panel::kMenuStyle.glide_ease == Ease::OutQuart);
  TEST_ASSERT_TRUE(panel::kMenuStyle.draw == &panel::menu_draw);
  TEST_ASSERT_EQUAL_UINT16(160, panel::kMotion.slide.ms);
  TEST_ASSERT_TRUE(panel::kMotion.slide.ease == Ease::OutQuart);
  TEST_ASSERT_EQUAL_UINT16(200, panel::kMotion.up.ms);
  TEST_ASSERT_TRUE(panel::kMotion.up.ease == Ease::OutQuart);
  TEST_ASSERT_EQUAL_UINT16(250, panel::kMotion.fade.ms);
  TEST_ASSERT_TRUE(panel::kMotion.fade.ease == Ease::Linear);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_icons_none);
  RUN_TEST(test_icons_named_menu);
  RUN_TEST(test_icons_other_menu);
  RUN_TEST(test_crumbs);
  RUN_TEST(test_full_editor);
  RUN_TEST(test_style_and_motion);
  return UNITY_END();
}
