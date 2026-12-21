// time_edit_screen.h — the time and date editor (design editor.time.*): hh:mm in XL digits, then year, month and
// day in M digits with the whole date under them. Moved from REMtrak (002, 007) in 010; the 12/24 h choice and the
// save are the product's (TimeEditConfig).
//
// Up/Down (Press, Repeat) change the selected field, Select moves on and confirms on the last field (on_save, by
// default clock::set as Manual, seconds 0) and shows "SAVED" for 600 ms before going back (keys wait meanwhile).
// Back is left to the UI: Click pops with no change, LongPress goes home. The editor keeps its own copy, so a sync
// during editing never moves the fields.
#pragma once
#include <core0/core0.h>

#include "panel/time_edit.h"

namespace panel {

struct TimeEditConfig {
  bool (*use_24h)();                   // nullptr = 12 h
  void (*on_save)(const TimeEdit& t);  // nullptr = clock::set(clock::utc_from_local(...), ClockSource::Manual)
};
// Applies to every TimeEditScreen. Set at boot.
void set_time_edit_config(const TimeEditConfig& c);

class TimeEditScreen : public core0::Screen {
 public:
  const char* name() const override { return "timeedit"; }
  void on_enter(const void* arg) override;
  bool on_event(const core0::Event& e) override;
  void tick(core0::ms_t now) override;
  core0::ms_t next_deadline(core0::ms_t now) override;
  void draw(core0::Gfx& g, const core0::Rect& dirty) override;
  core0::RefreshClass refresh_class() const override { return core0::RefreshClass::Live; }
  bool saving() const { return saved_at_ != 0; }

  const TimeEdit& model() const { return edit_; }

 private:
  void confirm();
  TimeEdit edit_;
  core0::ms_t saved_at_ = 0;  // != 0: the Saved moment is showing
};

// The shared instance.
TimeEditScreen& time_edit_screen();

}  // namespace panel
