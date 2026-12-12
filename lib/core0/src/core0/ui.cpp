// ZDX CORE-0 — screen stack (ui.h, spec/modules/ui.md "Screen stack").
//
// Drawing contract: ui::draw() clears the dirty rect before calling Screen::draw(), so screens
// draw their content only and never call Gfx::clear() (that would wipe a transition's other
// half). Each stack level keeps its own ui::forward() mask, so it survives cover/uncover.
// Transitions (0.3.0): durations and easing come from the motion table (set_motion). Slides draw both
// screens offset through Gfx::set_origin (a wipe where the backend can't), SlideUp is vertical, and Fade is a
// 4x4 ordered dither through black. Any key ends a running transition before it is dispatched. Reduced motion
// turns every transition into None. None on e-ink.
// Power contract: none (no hardware; the display module handles panel power).
#include "config.h"
#if CORE0_FEAT_UI  // feature off = zero code (constitution IX)

#include "ui.h"

#include <string.h>

#include "anim.h"

#include "log.h"
#include "port.h"

namespace core0 {
namespace ui {
namespace {

const ms_t kTransitionFrameMs = 16;
const uint16_t kMaxTransitionMs = 300;

MotionSpec g_motion = {{150, Ease::Linear}, {150, Ease::Linear}, {150, Ease::Linear}};
bool       g_reduced = false;
TransitionSpec trans_spec = {0, Ease::Linear};

Screen*    stack[CORE0_SCREEN_STACK_DEPTH];
uint32_t   fwd_mask[CORE0_SCREEN_STACK_DEPTH];  // bit n = EventType n (n < 32)
bool       fwd_app[CORE0_SCREEN_STACK_DEPTH];   // EventType::App + n
uint8_t    depth_ = 0;

Screen*    trans_from = nullptr;
Transition trans = Transition::None;
ms_t       trans_start = 0;

bool transitions_enabled() {
  Panel* p = display::panel();
  return p && p->caps().kind != PanelKind::Eink;
}

TransitionSpec spec_for(Transition t) {
  switch (t) {
    case Transition::SlideLeft:
    case Transition::SlideRight: return g_motion.slide;
    case Transition::SlideUp: return g_motion.up;
    case Transition::Fade: return g_motion.fade;
    default: return TransitionSpec{0, Ease::Linear};
  }
}

void begin_transition(Screen* from, Transition t) {
  const TransitionSpec sp = spec_for(t);
  if (t == Transition::None || !from || !transitions_enabled() || g_reduced || sp.ms == 0) {
    trans = Transition::None;
    return;
  }
  trans_from = from;
  trans = t;
  trans_spec = sp;
  trans_start = hal::millis();
}

void end_transition() {
  if (trans == Transition::None) return;
  trans = Transition::None;
  trans_from = nullptr;
  display::invalidate_all();
}

void changed() {
  display::invalidate_all();
  bus::post(make_event(EventType::Ui, static_cast<uint8_t>(UiCode::ScreenChanged), depth_));
}

bool forwarded(EventType t) {
  if (depth_ == 0) return false;
  const uint8_t v = static_cast<uint8_t>(t);
  if (v >= static_cast<uint8_t>(EventType::App)) return fwd_app[depth_ - 1];
  return v < 32 && (fwd_mask[depth_ - 1] & (1u << v));
}

void unwind_to_root() {
  while (depth_ > 1) {
    stack[depth_ - 1]->on_exit();
    --depth_;
  }
  trans = Transition::None;
  if (depth_) stack[0]->on_uncover();
  changed();
}

void on_bus(const Event& e, void*) {
  if (depth_ == 0) return;
  if (e.type != EventType::Input && !forwarded(e.type)) return;
  if (e.type == EventType::Input) end_transition();  // a key never waits for motion (0.3.0)
  Screen* top_screen = stack[depth_ - 1];
  if (top_screen->on_event(e)) return;
  if (e.type != EventType::Input || e.arg != static_cast<uint16_t>(Key::Back)) return;
  if (e.code == static_cast<uint8_t>(InputCode::Click)) pop();
  else if (e.code == static_cast<uint8_t>(InputCode::LongPress)) unwind_to_root();
}

Status init() {
  const Status s = bus::subscribe(EventType::None, on_bus);
  if (!ok(s)) {
    C0_LOGE("ui", "init failed: subscribe");
    return s;
  }
  C0_LOGI("ui", "init ok (stack depth %u)", static_cast<unsigned>(CORE0_SCREEN_STACK_DEPTH));
  return Status::Ok;
}

void tick(ms_t now) {
  if (trans != Transition::None) {
    if (time_since(now, trans_start) >= trans_spec.ms) trans = Transition::None;
    display::invalidate_all();
  }
  if (depth_) stack[depth_ - 1]->tick(now);
}

ms_t next_deadline(ms_t now) {
  if (trans != Transition::None) return now + kTransitionFrameMs;
  return depth_ ? stack[depth_ - 1]->next_deadline(now) : now + 60000;
}

}  // namespace

Status push(Screen& s, const void* arg, Transition t) {
  if (depth_ >= CORE0_SCREEN_STACK_DEPTH) {
    C0_LOGW("ui", "push %s: stack full", s.name());
    return Status::NoSpace;
  }
  Screen* from = depth_ ? stack[depth_ - 1] : nullptr;
  if (from) from->on_cover();
  stack[depth_] = &s;
  fwd_mask[depth_] = 0;
  fwd_app[depth_] = false;
  ++depth_;
  begin_transition(from, t);
  s.on_enter(arg);
  changed();
  return Status::Ok;
}

Status pop(Transition t) {
  if (depth_ <= 1) return Status::Invalid;  // the root screen is never popped
  Screen* from = stack[depth_ - 1];
  from->on_exit();
  --depth_;
  begin_transition(from, t);
  stack[depth_ - 1]->on_uncover();
  changed();
  return Status::Ok;
}

Status replace(Screen& s, const void* arg, Transition t) {
  if (depth_ == 0) return push(s, arg, t);
  Screen* from = stack[depth_ - 1];
  from->on_exit();
  stack[depth_ - 1] = &s;
  fwd_mask[depth_ - 1] = 0;
  fwd_app[depth_ - 1] = false;
  begin_transition(from, t);
  s.on_enter(arg);
  changed();
  return Status::Ok;
}

Status home(Screen& root, Transition t) {
  while (depth_ > 0) {
    stack[depth_ - 1]->on_exit();
    --depth_;
  }
  trans = Transition::None;
  return push(root, nullptr, t);
}

Screen* top() { return depth_ ? stack[depth_ - 1] : nullptr; }
Screen* screen_at(uint8_t index) { return index < depth_ ? stack[index] : nullptr; }

Status set_motion(const MotionSpec& m) {
  if (m.slide.ms > kMaxTransitionMs || m.up.ms > kMaxTransitionMs || m.fade.ms > kMaxTransitionMs) {
    C0_LOGW("ui", "set_motion: a transition over %u ms", static_cast<unsigned>(kMaxTransitionMs));
    return Status::Invalid;
  }
  g_motion = m;
  return Status::Ok;
}
const MotionSpec& motion() { return g_motion; }
void set_reduced_motion(bool on) {
  g_reduced = on;
  if (on) end_transition();
}
bool reduced_motion() { return g_reduced; }
bool transition_running() { return trans != Transition::None; }
Transition transition() { return trans; }
ms_t transition_elapsed(ms_t now) { return trans == Transition::None ? 0 : time_since(now, trans_start); }
uint8_t depth() { return depth_; }

Status forward(EventType type) {
  if (depth_ == 0) return Status::Invalid;
  const uint8_t v = static_cast<uint8_t>(type);
  if (v >= static_cast<uint8_t>(EventType::App)) fwd_app[depth_ - 1] = true;
  else if (v < 32) fwd_mask[depth_ - 1] |= 1u << v;
  else return Status::Unsupported;
  return Status::Ok;
}

namespace {

// One pass of `s` drawn with an origin offset and clipped to `clip` (screen coordinates).
void pass(Gfx& g, Screen* s, int16_t dx, int16_t dy, const Rect& clip) {
  if (clip.w <= 0 || clip.h <= 0) return;
  g.set_clip(&clip);
  g.set_origin(dx, dy);
  const Rect full = {0, 0, g.width(), g.height()};
  s->draw(g, full);
  g.set_origin(0, 0);
}

const uint8_t kBayer4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

// Black out the pixels whose Bayer threshold is below `level` (0..16).
void dither_black(Gfx& g, uint8_t level) {
  if (level == 0) return;
  const int16_t w = g.width(), h = g.height();
  for (int16_t y = 0; y < h; ++y)
    for (int16_t x = 0; x < w; ++x)
      if (kBayer4[y & 3][x & 3] < level) g.pixel(x, y, Color::Black);
}

}  // namespace

void draw(Gfx& g, const Rect& dirty) {
  g.set_clip(nullptr);
  g.rect(dirty, Color::Black, true);
  if (depth_ == 0) return;
  Screen* to = stack[depth_ - 1];
  if (trans == Transition::None || !trans_from) {
    to->draw(g, dirty);
    return;
  }
  const ms_t el = time_since(hal::millis(), trans_start);
  const uint16_t dur = trans_spec.ms ? trans_spec.ms : 1;
  const q8_t t = static_cast<q8_t>(el >= dur ? kQ8One : (el * kQ8One) / dur);
  const q8_t p = ease(trans_spec.ease, t);
  const int16_t w = g.width(), h = g.height();

  if (trans == Transition::Fade) {
    // First half: the old screen dissolves to black; second half: the new one appears.
    const bool second = p >= kQ8One / 2;
    const Rect full = {0, 0, w, h};
    (second ? to : trans_from)->draw(g, full);
    const uint16_t half = second ? static_cast<uint16_t>(kQ8One - p) : p;  // 0..128, 128 = black
    dither_black(g, static_cast<uint8_t>((half * 16u) / (kQ8One / 2)));
    return;
  }

  const bool vertical = trans == Transition::SlideUp;
  const int16_t span = vertical ? h : w;
  const int16_t off = static_cast<int16_t>((static_cast<int32_t>(span) * p) >> 8);  // new screen's share
  const bool slides = g.set_origin(0, 0);
  if (vertical) {
    // The new screen rises from the bottom: [old (top) | new (bottom)].
    const Rect old_r = {0, 0, w, static_cast<int16_t>(h - off)};
    const Rect new_r = {0, static_cast<int16_t>(h - off), w, off};
    pass(g, trans_from, 0, slides ? static_cast<int16_t>(-off) : 0, old_r);
    pass(g, to, 0, slides ? static_cast<int16_t>(h - off) : 0, new_r);
  } else {
    //   SlideLeft  (push): new enters from the right -> [old | new]
    //   SlideRight (pop) : new enters from the left  -> [new | old]
    const bool from_left = trans == Transition::SlideRight;
    const Rect new_r = {from_left ? static_cast<int16_t>(0) : static_cast<int16_t>(w - off), 0, off, h};
    const Rect old_r = {from_left ? off : static_cast<int16_t>(0), 0, static_cast<int16_t>(w - off), h};
    const int16_t old_dx = slides ? (from_left ? off : static_cast<int16_t>(-off)) : 0;
    const int16_t new_dx = slides ? (from_left ? static_cast<int16_t>(off - w) : static_cast<int16_t>(w - off)) : 0;
    pass(g, trans_from, old_dx, 0, old_r);
    pass(g, to, new_dx, 0, new_r);
  }
  g.set_clip(nullptr);
}

const Module kModule = {"ui", init, tick, next_deadline, nullptr, nullptr, nullptr};

}  // namespace ui

#if defined(CORE0_NATIVE)
namespace test {
void reset_ui() {
  ui::depth_ = 0;
  ui::trans = Transition::None;
  ui::trans_from = nullptr;
  ui::g_motion = MotionSpec{{150, Ease::Linear}, {150, Ease::Linear}, {150, Ease::Linear}};
  ui::g_reduced = false;
  ui::set_menu_style(nullptr);
}
}  // namespace test
#endif

}  // namespace core0

#endif  // CORE0_FEAT_UI
