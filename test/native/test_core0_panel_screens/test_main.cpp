// test_core0_panel_screens — the generic screens (core0-panel 0.4.0): notice, confirm, time editor. Behaviour as in
// REMtrak before the move (contracts/panel-library.md "Generic screens").
#include <unity.h>
#include <panel/confirm_screen.h>
#include <panel/notice_screen.h>
#include <panel/time_edit_screen.h>
#include "test_helpers.h"
#include "mock_panel.h"
#include "mock_rtc.h"
using namespace core0;

class Root : public Screen {
 public:
  const char* name() const override { return "root"; }
  void draw(Gfx&, const Rect&) override {}
};

static MockPanel g_panel;
static MockRtc g_rtc;
static Root s_root;

static int s_yes_calls;
static int s_yes_depth;  // ui::depth() seen by on_yes (1 = called after the pop)
static void on_yes() {
  ++s_yes_calls;
  s_yes_depth = ui::depth();
}

static bool s_24h;
static bool use_24h() { return s_24h; }
static int s_saves;
static panel::TimeEdit s_saved;
static void on_save(const panel::TimeEdit& t) {
  ++s_saves;
  s_saved = t;
}

static epoch_t at(uint16_t y, uint8_t mo, uint8_t d, uint8_t h = 0, uint8_t mi = 0, uint8_t s = 0) {
  const DateTime dt = {y, mo, d, h, mi, s, 0};
  return clock::from_datetime(dt);
}

static void key(Key k, InputCode c) {
  bus::post(make_event(EventType::Input, static_cast<uint8_t>(c), static_cast<uint16_t>(k),
                       c == InputCode::Repeat ? 1u : 0u));
  pump(40);
}

void setUp() {
  reset_all();
  g_panel.reset();
  g_rtc.reset();
  display::attach(g_panel);
  clock::attach(g_rtc);
  sys::register_module(&clock::kModule);
  sys::register_module(&display::kModule);
  sys::register_module(&ui::kModule);
  sys::begin();
  clock::set_tz_offset_min(0);
  clock::set(at(2026, 11, 14, 7, 45, 20), ClockSource::Host);
  ui::home(s_root);
  pump(10);
  s_yes_calls = 0;
  s_yes_depth = -1;
  s_24h = true;
  s_saves = 0;
  panel::set_time_edit_config(panel::TimeEditConfig{use_24h, on_save});
}
void tearDown() {}

// ---- notice ---------------------------------------------------------------------------------------------------------

static void test_notice_pops_after_2s() {
  panel::show_notice("Locked", "Rings in 1 h");
  pump(50);
  TEST_ASSERT_EQUAL_PTR(&panel::notice_screen(), ui::top());
  TEST_ASSERT_EQUAL_STRING("Locked", panel::notice_screen().line1());
  pump(panel::NoticeScreen::kShowMs - 300);
  TEST_ASSERT_EQUAL_PTR(&panel::notice_screen(), ui::top());
  pump(400);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
}

static void test_notice_key_pops() {
  panel::show_notice("A", "B");
  pump(300);
  key(Key::Up, InputCode::Click);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
}

// ---- confirm --------------------------------------------------------------------------------------------------------

static void test_confirm_no_by_default() {
  panel::show_confirm("Delete?", on_yes, 0x42);
  pump(300);
  TEST_ASSERT_EQUAL_PTR(&panel::confirm_screen(), ui::top());
  TEST_ASSERT_FALSE(panel::confirm_screen().yes());
  TEST_ASSERT_EQUAL_STRING("Cannot be undone", panel::confirm_screen().detail());
  key(Key::Down, InputCode::Press);
  TEST_ASSERT_TRUE(panel::confirm_screen().yes());
  key(Key::Up, InputCode::Press);
  TEST_ASSERT_FALSE(panel::confirm_screen().yes());
  key(Key::Select, InputCode::Click);  // on No
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
  TEST_ASSERT_EQUAL_INT(0, s_yes_calls);
}

static void test_confirm_yes_posts_and_calls_after_pop() {
  rec_attach(EventType::Ui);
  panel::show_confirm("Delete?", on_yes, 0x42, "Gone for good");
  pump(300);
  TEST_ASSERT_EQUAL_STRING("Gone for good", panel::confirm_screen().detail());
  key(Key::Down, InputCode::Press);
  key(Key::Select, InputCode::Click);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
  TEST_ASSERT_EQUAL_INT(1, s_yes_calls);
  TEST_ASSERT_EQUAL_INT(1, s_yes_depth);
  const int i = rec_find(EventType::Ui, U(UiCode::MenuSelected));
  TEST_ASSERT_TRUE(i >= 0);
  TEST_ASSERT_EQUAL_UINT16(0x42, g_rec.ev[i].arg);
}

static void test_confirm_back_pops_without_call() {
  panel::ConfirmScreen named("confirm_x", "X", "Really?", on_yes);
  ui::push(named, nullptr, Transition::None);
  pump(50);
  TEST_ASSERT_EQUAL_STRING("confirm_x", ui::top()->name());
  key(Key::Down, InputCode::Press);
  key(Key::Back, InputCode::Click);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
  TEST_ASSERT_EQUAL_INT(0, s_yes_calls);
}

// ---- time editor ----------------------------------------------------------------------------------------------------

static panel::TimeEditScreen& open_editor() {
  panel::TimeEditScreen& s = panel::time_edit_screen();
  ui::push(s, nullptr, Transition::None);
  pump(50);
  return s;
}

static void test_time_edit_fields_and_save() {
  panel::TimeEditScreen& s = open_editor();
  TEST_ASSERT_EQUAL_INT16(7, s.model().hour);
  key(Key::Up, InputCode::Press);       // 8
  key(Key::Up, InputCode::Repeat);      // 9
  TEST_ASSERT_EQUAL_INT16(9, s.model().hour);
  key(Key::Select, InputCode::Click);   // minute
  TEST_ASSERT_TRUE(s.model().field == panel::TimeEdit::Field::Minute);
  key(Key::Down, InputCode::Press);     // 44
  key(Key::Select, InputCode::Click);   // year
  key(Key::Select, InputCode::Click);   // month
  key(Key::Select, InputCode::Click);   // day
  TEST_ASSERT_EQUAL_INT(0, s_saves);
  key(Key::Select, InputCode::Click);   // save
  TEST_ASSERT_EQUAL_INT(1, s_saves);
  TEST_ASSERT_EQUAL_INT16(9, s_saved.hour);
  TEST_ASSERT_EQUAL_INT16(44, s_saved.minute);
  TEST_ASSERT_TRUE(s.saving());
  key(Key::Up, InputCode::Press);       // ignored while "SAVED" shows
  key(Key::Select, InputCode::Click);
  TEST_ASSERT_EQUAL_INT(1, s_saves);
  TEST_ASSERT_EQUAL_PTR(&s, ui::top());
  pump(600);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
  TEST_ASSERT_EQUAL_UINT8(U(ClockSource::Host), U(clock::source()));  // the product's save did not set it
}

static void test_time_edit_12h_and_24h() {
  // 12 h shows "AM"/"PM" on the hint row; 24 h does not. MockGfx records the last text drawn.
  s_24h = false;
  open_editor();
  pump(50);
  TEST_ASSERT_EQUAL_STRING("AM", g_panel.g.last_text);
  ui::pop(Transition::None);
  pump(50);
  s_24h = true;
  open_editor();
  pump(50);
  TEST_ASSERT_EQUAL_STRING("NEXT", g_panel.g.last_text);  // the hint row ends the frame
}

static void test_time_edit_back_pops_without_save() {
  open_editor();
  key(Key::Up, InputCode::Press);
  key(Key::Back, InputCode::Click);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
  TEST_ASSERT_EQUAL_INT(0, s_saves);
}

static void test_time_edit_default_save_sets_clock_manual() {
  panel::set_time_edit_config(panel::TimeEditConfig{use_24h, nullptr});
  open_editor();
  key(Key::Up, InputCode::Press);  // 8:45
  for (int i = 0; i < 5; ++i) key(Key::Select, InputCode::Click);
  pump(700);
  TEST_ASSERT_EQUAL_PTR(&s_root, ui::top());
  TEST_ASSERT_EQUAL_UINT8(U(ClockSource::Manual), U(clock::source()));
  TEST_ASSERT_EQUAL_UINT32(at(2026, 11, 14, 8, 45, 0), clock::local_now() / 60 * 60);  // seconds were zeroed
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_notice_pops_after_2s);
  RUN_TEST(test_notice_key_pops);
  RUN_TEST(test_confirm_no_by_default);
  RUN_TEST(test_confirm_yes_posts_and_calls_after_pop);
  RUN_TEST(test_confirm_back_pops_without_call);
  RUN_TEST(test_time_edit_fields_and_save);
  RUN_TEST(test_time_edit_12h_and_24h);
  RUN_TEST(test_time_edit_back_pops_without_save);
  RUN_TEST(test_time_edit_default_save_sets_clock_manual);
  return UNITY_END();
}
