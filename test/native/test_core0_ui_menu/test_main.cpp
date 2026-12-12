// 0.3.0 — MenuScreen navigation fix (F1), MenuStyle hook (F2), glide from the current position (F4),
// reduced motion (F5). spec/modules/ui.md "Data-driven menus".
#include <unity.h>
#include "test_helpers.h"
#include "mock_panel.h"
using namespace core0;

static MockPanel g_panel;
static const Rect kFull = {0, 0, 128, 64};

static void nop() {}
static bool hidden() { return false; }
static void fmt_status(char* b, uint8_t n) { snprintf(b, n, "Off"); }

static const MenuItem kStatusItems[] = {
    menu_info(1, "", fmt_status),
    menu_action(2, "A", nop),
    menu_action(3, "B", nop),
};
static const Menu kStatus = {"STATUS", kStatusItems, 3};

static const MenuItem kInfoOnlyItems[] = {menu_info(1, "x", fmt_status), menu_info(2, "y", fmt_status)};
static const Menu kInfoOnly = {"INFO", kInfoOnlyItems, 2};

static const MenuItem kHiddenFirstItems[] = {
    MenuItem{1, "X", MenuItemKind::Action, nop, nullptr, nullptr, nullptr, 0, 0, 0, nullptr, 0, hidden, nullptr, nullptr},
    menu_action(2, "A", nop),
    menu_action(3, "B", nop),
};
static const Menu kHiddenFirst = {"HID", kHiddenFirstItems, 3};

static const MenuItem kLongItems[] = {
    menu_action(0, "0", nop), menu_action(1, "1", nop), menu_action(2, "2", nop), menu_action(3, "3", nop),
    menu_action(4, "4", nop), menu_action(5, "5", nop), menu_action(6, "6", nop), menu_action(7, "7", nop),
};
static const Menu kLong = {"LONG", kLongItems, 8};

static MenuScreen m_status(kStatus), m_info(kInfoOnly), m_hidden(kHiddenFirst), m_long(kLong);

class Home : public Screen {
 public:
  const char* name() const override { return "HOME"; }
  void draw(Gfx&, const Rect&) override {}
};
static Home s_home;

// A style that records the view it was given.
static MenuView g_view;
static int g_style_draws;
static void capture(Gfx&, const MenuView& v) { g_view = v; ++g_style_draws; }
static MenuStyle g_style = {11, 13, 4, 80, Ease::OutQuart, capture};

void setUp() {
  reset_all();
  g_panel.reset();
  display::attach(g_panel);
  sys::register_module(&ui::kModule);
  sys::begin();
  g_style.glide_ms = 80;
  g_style_draws = 0;
  ui::home(s_home);
}
void tearDown() {}

static void key(Key k) {
  bus::post(make_event(EventType::Input, U(InputCode::Press), U(k)));
  bus::dispatch();
}
static void view_now() {
  g_panel.g.reset();
  ui::draw(g_panel.g, kFull);
}
static uint8_t sel_of(MenuScreen&) {
  view_now();
  return g_view.sel;
}

static void test_status_first_menu_opens_on_first_actionable_row() {
  ui::set_menu_style(&g_style);
  ui::push(m_status, nullptr, Transition::None);
  view_now();
  TEST_ASSERT_EQUAL_UINT8(1, g_view.sel);
  TEST_ASSERT_EQUAL_INT16(11 + 13, g_view.sel_y);  // row 1, not the status row
  TEST_ASSERT_EQUAL_UINT8(2, g_view.pos);
  TEST_ASSERT_EQUAL_UINT8(3, g_view.count);
  TEST_ASSERT_EQUAL_STRING("HOME", g_view.parent_title);
}

static void test_stock_style_bar_starts_on_selected_row() {
  ui::push(m_status, nullptr, Transition::None);
  view_now();
  // Stock layout (mock font 12): title 12, rows of 13. Row 1 spans y 25..37; the bar fills it.
  TEST_ASSERT_EQUAL_INT(1, g_panel.g.fb[30 * 128 + 60]);
  TEST_ASSERT_EQUAL_INT(0, g_panel.g.fb[15 * 128 + 60]);  // row 0 (status) is not under the bar
}

static void test_up_down_wrap_on_a_short_menu_and_skip_status() {
  ui::set_menu_style(&g_style);
  ui::push(m_status, nullptr, Transition::None);
  key(Key::Up);  // from A: wraps to B, never stops on the status row
  TEST_ASSERT_EQUAL_UINT8(2, sel_of(m_status));
  key(Key::Down);  // from B: wraps to A
  TEST_ASSERT_EQUAL_UINT8(1, sel_of(m_status));
  key(Key::Down);
  TEST_ASSERT_EQUAL_UINT8(2, sel_of(m_status));
}

static void test_info_only_menu_has_no_selection_and_survives_keys() {
  ui::set_menu_style(&g_style);
  ui::push(m_info, nullptr, Transition::None);
  key(Key::Down);
  key(Key::Up);
  view_now();
  TEST_ASSERT_FALSE(menu_item_selectable(kInfoOnly.items[g_view.sel]));
}

static void test_hidden_first_item_is_skipped() {
  ui::set_menu_style(&g_style);
  ui::push(m_hidden, nullptr, Transition::None);
  view_now();
  TEST_ASSERT_EQUAL_UINT8(1, g_view.sel);
  TEST_ASSERT_EQUAL_UINT8(1, g_view.pos);  // the hidden item doesn't count
  TEST_ASSERT_EQUAL_UINT8(2, g_view.count);
  TEST_ASSERT_EQUAL_UINT8(1, menu_nth_visible(kHiddenFirst, 0));
}

static void test_five_quick_downs_move_exactly_five_rows() {
  ui::set_menu_style(&g_style);
  ui::push(m_long, nullptr, Transition::None);
  for (int i = 0; i < 5; ++i) key(Key::Down);  // no time passes: every glide is cut short
  view_now();
  TEST_ASSERT_EQUAL_UINT8(5, g_view.sel);
  TEST_ASSERT_EQUAL_UINT8(2, g_view.scroll);  // rows 2..5 visible, 5 at the bottom
  pump(100);
  view_now();
  TEST_ASSERT_EQUAL_INT16(11 + 3 * 13, g_view.sel_y);
}

static void test_glide_starts_from_current_position() {
  ui::set_menu_style(&g_style);
  ui::push(m_long, nullptr, Transition::None);
  key(Key::Down);  // 0 -> 1 over 80 ms
  pump(40);
  view_now();
  const int16_t mid = g_view.sel_y;
  TEST_ASSERT_TRUE(mid > 11 && mid < 11 + 13);
  key(Key::Down);  // 1 -> 2 starts from `mid`, not from row 1
  view_now();
  TEST_ASSERT_EQUAL_INT16(mid, g_view.sel_y);
}

static void test_reduced_motion_jumps_the_highlight() {
  ui::set_menu_style(&g_style);
  ui::set_reduced_motion(true);
  ui::push(m_long, nullptr, Transition::None);
  key(Key::Down);
  view_now();
  TEST_ASSERT_EQUAL_INT16(11 + 13, g_view.sel_y);
}

static void test_value_text_helper() {
  static int16_t v = 1;
  const MenuItem t = menu_toggle(9, "T", &v);
  char buf[8];
  menu_value_text(t, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_STRING("On", buf);
  TEST_ASSERT_TRUE(menu_item_visible(t));
}

static void test_style_reset_restores_stock_draw() {
  ui::set_menu_style(&g_style);
  ui::push(m_status, nullptr, Transition::None);
  view_now();
  TEST_ASSERT_EQUAL_INT(1, g_style_draws);
  ui::set_menu_style(nullptr);
  view_now();
  TEST_ASSERT_EQUAL_INT(1, g_style_draws);
  TEST_ASSERT_NULL(ui::menu_style());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_status_first_menu_opens_on_first_actionable_row);
  RUN_TEST(test_stock_style_bar_starts_on_selected_row);
  RUN_TEST(test_up_down_wrap_on_a_short_menu_and_skip_status);
  RUN_TEST(test_info_only_menu_has_no_selection_and_survives_keys);
  RUN_TEST(test_hidden_first_item_is_skipped);
  RUN_TEST(test_five_quick_downs_move_exactly_five_rows);
  RUN_TEST(test_glide_starts_from_current_position);
  RUN_TEST(test_reduced_motion_jumps_the_highlight);
  RUN_TEST(test_value_text_helper);
  RUN_TEST(test_style_reset_restores_stock_draw);
  return UNITY_END();
}
