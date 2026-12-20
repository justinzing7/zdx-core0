// time_edit_screen.cpp — see time_edit_screen.h.
#include "panel/time_edit_screen.h"

#include <stdio.h>

#include "panel/art.h"
#include "panel/kit.h"

using namespace core0;

namespace panel {
namespace {

const ms_t kSavedMs = 600;
const Rect kEditorArea = {0, 9, 128, 46};  // under the title bar, above the hint row: digits, marks, date line

typedef TimeEdit::Field F;

const char* const kFieldNames[] = {"", "", "Year", "Month", "Day"};
const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char* const kWeekdays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

TimeEditConfig s_cfg = {nullptr, nullptr};

bool use_24h() { return s_cfg.use_24h && s_cfg.use_24h(); }

void default_save(const TimeEdit& t) {
  const epoch_t local = clock::from_datetime(t.to_datetime());
  const Status s = clock::set(clock::utc_from_local(local), ClockSource::Manual);
  if (ok(s)) C0_LOGI("ui", "time set from the editor");
  else C0_LOGW("ui", "time set from the editor failed (%u)", static_cast<unsigned>(s));
}

}  // namespace

void set_time_edit_config(const TimeEditConfig& c) { s_cfg = c; }

TimeEditScreen& time_edit_screen() {
  static TimeEditScreen s;
  return s;
}

void TimeEditScreen::on_enter(const void*) {
  edit_.start(clock::valid(), clock::local_now());
  saved_at_ = 0;
}

bool TimeEditScreen::on_event(const Event& e) {
  if (e.type != EventType::Input) return false;
  if (saved_at_) return true;  // the Saved moment: keys wait for the 600 ms
  const InputCode c = static_cast<InputCode>(e.code);
  const Key k = static_cast<Key>(e.arg);
  if ((k == Key::Up || k == Key::Down) && (c == InputCode::Press || c == InputCode::Repeat)) {
    const bool pm = TimeEdit::is_pm(edit_.hour);
    edit_.step(k == Key::Up ? 1 : -1);
    // A step changes the digits (and the date line) only; in 12 h a step across noon or midnight also changes the
    // AM/PM on the hint row.
    if (!use_24h() && pm != TimeEdit::is_pm(edit_.hour)) display::invalidate_all();
    else display::invalidate(kEditorArea);
    return true;
  }
  if (k == Key::Select && c == InputCode::Click) {
    if (edit_.next()) confirm();
    display::invalidate_all();
    return true;
  }
  return false;  // Back: Click pops, LongPress goes home (ui), with no change
}

void TimeEditScreen::confirm() {
  (s_cfg.on_save ? s_cfg.on_save : default_save)(edit_);
  saved_at_ = hal::millis();
  if (!saved_at_) saved_at_ = 1;
}

void TimeEditScreen::tick(ms_t now) {
  if (saved_at_ && time_reached(now, saved_at_ + kSavedMs)) {
    saved_at_ = 0;
    ui::pop();
  }
}

ms_t TimeEditScreen::next_deadline(ms_t now) {
  if (!saved_at_) return now + 60000;
  return time_reached(now, saved_at_ + kSavedMs) ? now : saved_at_ + kSavedMs;
}

void TimeEditScreen::draw(Gfx& g, const Rect&) {
  const bool h24 = use_24h();
  const bool time_field = edit_.field == F::Hour || edit_.field == F::Minute;
  if (time_field || saved_at_) {
    kit::header(g, "Time", nullptr, "Set");
    char hh[8], mm[8];
    snprintf(hh, sizeof(hh), h24 ? "%02d" : "%2d", h24 ? edit_.hour : TimeEdit::hour12(edit_.hour));
    snprintf(mm, sizeof(mm), "%02d", edit_.minute);
    kit::time_editor_digits(g, hh, mm, saved_at_ ? -1 : (edit_.field == F::Hour ? 0 : 1));
    if (saved_at_) {
      kit::icon(g, 3, 56, art::check);
      kit::text(g, 13, 63, kit::Font::Caps, "Saved");
      return;
    }
    kit::hints(g, "UP/DN", "adjust", "SEL", "next");
    if (!h24) kit::text(g, 127, 63, kit::Font::Caps, TimeEdit::is_pm(edit_.hour) ? "PM" : "AM", Color::White,
                        Align::Right);
    return;
  }
  // Date fields (no design screen: the same language): the field's value in M digits, the whole date under it.
  kit::header(g, "Date", nullptr, "Set", kFieldNames[static_cast<uint8_t>(edit_.field)]);
  char v[8];
  if (edit_.field == F::Year) snprintf(v, sizeof(v), "%04d", edit_.year);
  else snprintf(v, sizeof(v), "%02d", edit_.field == F::Month ? edit_.month : edit_.day);
  const int16_t vw = kit::digits_width(kit::Digits::M, v);
  const int16_t vx = static_cast<int16_t>((kit::kW - vw) / 2);
  kit::digits(g, kit::Digits::M, vx, 13, v);
  const Rect ul = {vx, 35, vw, 2};
  g.rect(ul, Color::White, true);
  DateTime dt = {static_cast<uint16_t>(edit_.year), static_cast<uint8_t>(edit_.month), static_cast<uint8_t>(edit_.day),
                 0, 0, 0, 0};
  clock::to_datetime(clock::from_datetime(dt), dt);  // the weekday
  char line[24];
  snprintf(line, sizeof(line), "%s %d %s %d", kWeekdays[dt.weekday % 7], edit_.day, kMonths[(edit_.month - 1) % 12],
           edit_.year);
  kit::text(g, 64, 48, kit::Font::Ui, line, Color::White, Align::Center);
  kit::hints(g, "UP/DN", "adjust", "SEL", edit_.field == F::Day ? "save" : "next");
}

}  // namespace panel
