// notice_screen.h — a two-line message card (design notice), e.g. "Locked" / "Rings in 1 h 20 min". Moved from
// REMtrak (003, 007) unchanged in 010. It pops after 2 s, or on a key: the Press,
// Release and Repeat are consumed, and the Click (or Back LongPress) pops it, so the key does nothing else.
#pragma once
#include <core0/core0.h>

namespace panel {

class NoticeScreen : public core0::Screen {
 public:
  static const core0::ms_t kShowMs = 2000;
  static const core0::ms_t kBarFrameMs = 100;  // timer-line frames (about 5 px each)

  const char* name() const override { return "notice"; }
  void on_enter(const void* arg) override;
  bool on_event(const core0::Event& e) override;
  void tick(core0::ms_t now) override;
  void draw(core0::Gfx& g, const core0::Rect& dirty) override;
  core0::RefreshClass refresh_class() const override { return core0::RefreshClass::Static; }
  core0::ms_t next_deadline(core0::ms_t now) override;

  void set(const char* line1, const char* line2);
  const char* line1() const { return l1_; }
  const char* line2() const { return l2_; }

 private:
  char        l1_[24] = {0};
  char        l2_[28] = {0};
  core0::ms_t shown_at_ = 0;
  bool        open_ = false;
};

// Pushes the shared notice instance with these two lines.
void show_notice(const char* line1, const char* line2);
NoticeScreen& notice_screen();

}  // namespace panel
