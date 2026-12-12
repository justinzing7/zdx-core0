// 0.3.0 — motion table, real slides, SlideUp, Fade, key-skip, reduced motion, Gfx::set_origin, Ease::OutQuart
// (spec/modules/ui.md "Transitions", display.md "Gfx").
#include <math.h>
#include <unity.h>
#include "test_helpers.h"
#include "mock_panel.h"
using namespace core0;

static MockPanel g_panel;
static const Rect kFull = {0, 0, 128, 64};

// Draws one lit column at x = 0 (col), one lit row at y = 0 (row), or the whole screen (fill).
class Probe : public Screen {
 public:
  enum Kind { Col, Row, Fill };
  Probe(const char* n, Kind k) : n_(n), k_(k), inputs(0) {}
  const char* name() const override { return n_; }
  bool on_event(const Event& e) override {
    if (e.type == EventType::Input) { ++inputs; return true; }
    return false;
  }
  void draw(Gfx& g, const Rect&) override {
    if (k_ == Col) g.line(0, 0, 0, 63, Color::White);
    else if (k_ == Row) g.line(0, 0, 127, 0, Color::White);
    else g.rect(kFull, Color::White, true);
  }
  const char* n_;
  Kind k_;
  int inputs;
};

static Probe A("A", Probe::Col), B("B", Probe::Col), RA("RA", Probe::Row), RB("RB", Probe::Row);
static Probe FA("FA", Probe::Fill), FB("FB", Probe::Fill);

static const MotionSpec kLinear100 = {{100, Ease::Linear}, {100, Ease::Linear}, {100, Ease::Linear}};

void setUp() {
  reset_all();
  g_panel.reset();
  display::attach(g_panel);
  sys::register_module(&ui::kModule);
  sys::begin();
  TEST_ASSERT_EQUAL(U(Status::Ok), U(ui::set_motion(kLinear100)));
  A.inputs = B.inputs = 0;
}
void tearDown() {}

static int lit(int x, int y) { return g_panel.g.fb[y * 128 + x]; }
static void frame_at(ms_t t_since_start) {
  port_native::advance_ms(t_since_start);
  const bool supported = g_panel.g.origin_supported;
  g_panel.g.reset();
  g_panel.g.origin_supported = supported;
  ui::draw(g_panel.g, kFull);
}

static void test_slide_left_moves_both_screens() {
  ui::home(A);
  ui::push(B, nullptr, Transition::SlideLeft);
  frame_at(50);  // half way, linear: offset 64
  TEST_ASSERT_EQUAL_INT(0, lit(0, 10));   // old column slid off to x = -64
  TEST_ASSERT_EQUAL_INT(1, lit(64, 10));  // new column entering at x = 64
}

static void test_slide_wipe_fallback_without_origin() {
  g_panel.g.origin_supported = false;
  ui::home(A);
  ui::push(B, nullptr, Transition::SlideLeft);
  frame_at(50);
  TEST_ASSERT_EQUAL_INT(1, lit(0, 10));   // wipe: the old screen stays in place on the left
  TEST_ASSERT_EQUAL_INT(0, lit(64, 10));  // the new screen's column (x = 0) is outside its share
}

static void test_slide_right_moves_both_screens() {
  ui::home(A);
  ui::push(B, nullptr, Transition::None);
  ui::pop(Transition::SlideRight);
  frame_at(50);
  TEST_ASSERT_EQUAL_INT(0, lit(0, 10));   // the new (A) column is at x = -64
  TEST_ASSERT_EQUAL_INT(1, lit(64, 10));  // the old (B) column moved right to x = 64
}

static void test_slide_up_rises_from_bottom() {
  ui::home(RA);
  ui::push(RB, nullptr, Transition::SlideUp);
  frame_at(50);  // offset 32
  TEST_ASSERT_EQUAL_INT(0, lit(10, 0));   // old row moved up off screen
  TEST_ASSERT_EQUAL_INT(1, lit(10, 32));  // new row at y = 32
}

static void test_fade_dithers_through_black() {
  ui::home(FA);
  ui::push(FB, nullptr, Transition::Fade);
  frame_at(0);
  TEST_ASSERT_EQUAL_INT(128 * 64, g_panel.g.count_set());
  frame_at(25);  // first half, level 8 of 16
  TEST_ASSERT_EQUAL_INT(128 * 64 / 2, g_panel.g.count_set());
  frame_at(25);  // middle: black
  TEST_ASSERT_EQUAL_INT(0, g_panel.g.count_set());
  frame_at(25);  // second half, the new screen half shown
  TEST_ASSERT_EQUAL_INT(128 * 64 / 2, g_panel.g.count_set());
  pump(30);  // past the end: tick ends the transition
  TEST_ASSERT_FALSE(ui::transition_running());
  g_panel.g.reset();
  ui::draw(g_panel.g, kFull);
  TEST_ASSERT_EQUAL_INT(128 * 64, g_panel.g.count_set());
}

static void test_transition_ends_on_time_and_requests_frames_meanwhile() {
  ui::home(A);
  ui::push(B, nullptr, Transition::SlideLeft);
  TEST_ASSERT_TRUE(ui::transition_running());
  pump(50);
  TEST_ASSERT_TRUE(ui::transition_running());
  pump(60);
  TEST_ASSERT_FALSE(ui::transition_running());
}

// 0.3.1: the running kind and its age, None / 0 when idle.
static void test_transition_kind_and_elapsed() {
  ui::home(A);
  TEST_ASSERT_EQUAL(U(Transition::None), U(ui::transition()));
  TEST_ASSERT_EQUAL_UINT32(0, ui::transition_elapsed(hal::millis()));
  ui::push(B, nullptr, Transition::SlideUp);
  TEST_ASSERT_EQUAL(U(Transition::SlideUp), U(ui::transition()));
  pump(40);
  const ms_t e = ui::transition_elapsed(hal::millis());
  TEST_ASSERT_TRUE(e >= 40 && e < 100);
  pump(80);
  TEST_ASSERT_EQUAL(U(Transition::None), U(ui::transition()));
  TEST_ASSERT_EQUAL_UINT32(0, ui::transition_elapsed(hal::millis()));
  ui::pop(Transition::Fade);
  TEST_ASSERT_EQUAL(U(Transition::Fade), U(ui::transition()));
  ui::set_reduced_motion(true);
  TEST_ASSERT_EQUAL(U(Transition::None), U(ui::transition()));
  ui::set_reduced_motion(false);
}

static void test_set_motion_rejects_over_300_ms() {
  MotionSpec m = kLinear100;
  m.fade.ms = 301;
  TEST_ASSERT_EQUAL(U(Status::Invalid), U(ui::set_motion(m)));
  TEST_ASSERT_EQUAL_UINT16(100, ui::motion().fade.ms);  // unchanged
  m.fade.ms = 0;  // 0 = None for that kind
  TEST_ASSERT_EQUAL(U(Status::Ok), U(ui::set_motion(m)));
  ui::home(A);
  ui::push(B, nullptr, Transition::Fade);
  TEST_ASSERT_FALSE(ui::transition_running());
}

static void test_key_ends_transition_and_acts_in_same_dispatch() {
  ui::home(A);
  ui::push(B, nullptr, Transition::SlideLeft);
  pump(40);
  TEST_ASSERT_TRUE(ui::transition_running());
  bus::post(make_event(EventType::Input, U(InputCode::Press), U(Key::Down)));
  bus::dispatch();
  TEST_ASSERT_FALSE(ui::transition_running());
  TEST_ASSERT_EQUAL_INT(1, B.inputs);
}

static void test_reduced_motion_turns_transitions_off() {
  ui::set_reduced_motion(true);
  TEST_ASSERT_TRUE(ui::reduced_motion());
  ui::home(A);
  ui::push(B, nullptr, Transition::SlideLeft);
  TEST_ASSERT_FALSE(ui::transition_running());
  ui::pop(Transition::Fade);
  TEST_ASSERT_FALSE(ui::transition_running());
  ui::set_reduced_motion(false);
  ui::push(B, nullptr, Transition::SlideUp);
  TEST_ASSERT_TRUE(ui::transition_running());
}

static void test_reduced_motion_mid_transition_ends_it() {
  ui::home(A);
  ui::push(B, nullptr, Transition::SlideLeft);
  ui::set_reduced_motion(true);
  TEST_ASSERT_FALSE(ui::transition_running());
}

static void test_gfx_origin_offsets_draws_but_not_clip() {
  MockGfx& g = g_panel.g;
  g.reset();
  TEST_ASSERT_TRUE(g.set_origin(10, 0));
  g.pixel(0, 0, Color::White);
  TEST_ASSERT_EQUAL_INT(1, lit(10, 0));
  TEST_ASSERT_EQUAL_INT(0, lit(0, 0));
  const Rect clip = {0, 0, 5, 5};
  g.set_clip(&clip);
  g.pixel(0, 1, Color::White);  // lands at (10, 1), outside the screen-space clip
  TEST_ASSERT_EQUAL_INT(0, lit(10, 1));
  g.set_clip(nullptr);
  g.set_origin(0, 0);
  g.pixel(0, 2, Color::White);
  TEST_ASSERT_EQUAL_INT(1, lit(0, 2));
}

static void test_ease_out_quart() {
  TEST_ASSERT_EQUAL_UINT16(0, ease(Ease::OutQuart, 0));
  TEST_ASSERT_EQUAL_UINT16(256, ease(Ease::OutQuart, 256));
  q8_t prev = 0;
  for (int t = 0; t <= 256; ++t) {
    const q8_t v = ease(Ease::OutQuart, static_cast<q8_t>(t));
    TEST_ASSERT_TRUE(v >= prev);
    prev = v;
  }
  for (int i = 0; i <= 16; ++i) {
    const int t = i * 16;
    const double r = 1.0 - t / 256.0;
    const double ref = 256.0 * (1.0 - r * r * r * r);
    const int got = ease(Ease::OutQuart, static_cast<q8_t>(t));
    TEST_ASSERT_INT_WITHIN(1, static_cast<int>(lround(ref)), got);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_slide_left_moves_both_screens);
  RUN_TEST(test_slide_wipe_fallback_without_origin);
  RUN_TEST(test_slide_right_moves_both_screens);
  RUN_TEST(test_slide_up_rises_from_bottom);
  RUN_TEST(test_fade_dithers_through_black);
  RUN_TEST(test_transition_ends_on_time_and_requests_frames_meanwhile);
  RUN_TEST(test_set_motion_rejects_over_300_ms);
  RUN_TEST(test_key_ends_transition_and_acts_in_same_dispatch);
  RUN_TEST(test_reduced_motion_turns_transitions_off);
  RUN_TEST(test_reduced_motion_mid_transition_ends_it);
  RUN_TEST(test_gfx_origin_offsets_draws_but_not_clip);
  RUN_TEST(test_ease_out_quart);
  RUN_TEST(test_transition_kind_and_elapsed);
  return UNITY_END();
}
