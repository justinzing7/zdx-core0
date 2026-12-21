// notice_screen.cpp — see notice_screen.h.
#include "panel/notice_screen.h"

#include <stdio.h>

#include "panel/kit.h"

using namespace core0;

namespace panel {

void NoticeScreen::set(const char* line1, const char* line2) {
  snprintf(l1_, sizeof(l1_), "%s", line1 ? line1 : "");
  snprintf(l2_, sizeof(l2_), "%s", line2 ? line2 : "");
}

void NoticeScreen::on_enter(const void*) {
  shown_at_ = hal::millis();
  open_ = true;
}

bool NoticeScreen::on_event(const Event& e) {
  if (e.type != EventType::Input) return false;
  const InputCode c = static_cast<InputCode>(e.code);
  if (open_ && (c == InputCode::Click || c == InputCode::LongPress)) {
    open_ = false;
    ui::pop(Transition::None);
  }
  return true;  // the key that closes it does nothing else
}

void NoticeScreen::tick(ms_t now) {
  if (open_ && time_reached(now, shown_at_ + kShowMs)) {
    open_ = false;
    ui::pop(Transition::None);
    return;
  }
  if (open_) display::invalidate_all();  // the timer line; frames are paced by next_deadline
}

ms_t NoticeScreen::next_deadline(ms_t now) {
  if (!open_) return now + 60000;
  if (time_reached(now, shown_at_ + kShowMs)) return now;
  const ms_t frame = now + kBarFrameMs;  // the timer line shrinks (design notice: 2 s, linear)
  return time_reached(frame, shown_at_ + kShowMs) ? shown_at_ + kShowMs : frame;
}

// design notice: a 115x36 card with its shadow, the headline (6x10), the detail (caps) and a timer line that
// shrinks to nothing over the 2 s it stays.
void NoticeScreen::draw(Gfx& g, const Rect&) {
  const int16_t x = 6, y = 12, w = 115, h = 36;
  kit::popup(g, x, y, w, h);
  kit::text(g, 64, static_cast<int16_t>(y + 15), kit::Font::Ui, l1_, Color::White, Align::Center);
  kit::text(g, 64, static_cast<int16_t>(y + 26), kit::Font::Caps, l2_, Color::White, Align::Center);
  const ms_t gone = open_ ? hal::millis() - shown_at_ : kShowMs;
  const int16_t full = static_cast<int16_t>(w - 6);
  const int16_t len = gone >= kShowMs ? 0 : static_cast<int16_t>(full - static_cast<int32_t>(full) * gone / kShowMs);
  if (len > 0) {
    const Rect bar = {static_cast<int16_t>(x + 3), static_cast<int16_t>(y + h - 4), len, 1};
    g.rect(bar, Color::White, true);
  }
}

NoticeScreen& notice_screen() {
  static NoticeScreen s;
  return s;
}

void show_notice(const char* line1, const char* line2) {
  NoticeScreen& s = notice_screen();
  s.set(line1, line2);
  ui::push(s, nullptr, Transition::SlideUp);  // 007: a moment rises; its dismiss is None
}

}  // namespace panel
