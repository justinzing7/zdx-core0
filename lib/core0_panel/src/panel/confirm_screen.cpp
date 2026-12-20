// confirm_screen.cpp — see confirm_screen.h.
#include "panel/confirm_screen.h"

#include "panel/art.h"
#include "panel/kit.h"

using namespace core0;

namespace panel {

constexpr const char* ConfirmScreen::kDefaultDetail;

void ConfirmScreen::set(const char* question, void (*on_yes)(), uint8_t posted_id, const char* detail) {
  question_ = question;
  on_yes_ = on_yes;
  posted_id_ = posted_id;
  detail_ = detail;
}

void ConfirmScreen::on_enter(const void*) { yes_ = false; }  // No is the default (design confirm.no)

bool ConfirmScreen::on_event(const Event& e) {
  if (e.type != EventType::Input) return false;
  const InputCode c = static_cast<InputCode>(e.code);
  const Key k = static_cast<Key>(e.arg);
  if ((k == Key::Up || k == Key::Down) && (c == InputCode::Press || c == InputCode::Repeat)) {
    yes_ = k == Key::Down;  // Up = No, Down = Yes
    display::invalidate_all();
    return true;
  }
  if (c == InputCode::Click && k == Key::Select) {
    if (!yes_) {
      ui::pop();
      return true;
    }
    if (posted_id_) bus::post(make_event(EventType::Ui, static_cast<uint8_t>(UiCode::MenuSelected), posted_id_));
    ui::pop();
    if (on_yes_) on_yes_();
    return true;
  }
  return false;  // Back Click: the UI pops with no change
}

void ConfirmScreen::draw(Gfx& g, const Rect&) {
  kit::moment(g, "Confirm", &art::warn_x3, question_, detail_);
  kit::button(g, 31, 43, 42, "No", !yes_);
  kit::button(g, 79, 43, 42, "Yes", yes_);
}

ConfirmScreen& confirm_screen() {
  static ConfirmScreen s("confirm", "CONFIRM", "", nullptr);
  return s;
}

void show_confirm(const char* question, void (*on_yes)(), uint8_t posted_id, const char* detail) {
  ConfirmScreen& s = confirm_screen();
  s.set(question, on_yes, posted_id, detail);
  ui::push(s);
}

}  // namespace panel
