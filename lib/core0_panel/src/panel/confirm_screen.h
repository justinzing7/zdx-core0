// confirm_screen.h — a yes/no confirmation (design confirm.*): the moment template with the warning glyph, the
// question, a detail line, and No / Yes buttons. Moved from REMtrak (004, 007) in 010; the product's action is
// the `on_yes` callback.
//
// Keys: Up = No, Down = Yes (Press, Repeat); Select Click acts on the highlighted button; No is highlighted on
// entry. Select on Yes posts Ui/MenuSelected(posted_id) when posted_id != 0 (a product's confirm flash), pops,
// then calls on_yes (so it can push a notice). Select on No pops; Back (unhandled) pops with no change.
#pragma once
#include <core0/core0.h>

namespace panel {

class ConfirmScreen : public core0::Screen {
 public:
  static constexpr const char* kDefaultDetail = "Cannot be undone";

  // A named instance, e.g. a menu row's Screen: `name` is its screen name, `title` its label for the product.
  ConfirmScreen(const char* name, const char* title, const char* question, void (*on_yes)(), uint8_t posted_id = 0,
                const char* detail = kDefaultDetail)
      : name_(name), title_(title), question_(question), detail_(detail), on_yes_(on_yes), posted_id_(posted_id) {}

  void set(const char* question, void (*on_yes)(), uint8_t posted_id, const char* detail);

  const char* name() const override { return name_; }
  void on_enter(const void* arg) override;
  bool on_event(const core0::Event& e) override;
  void draw(core0::Gfx& g, const core0::Rect& dirty) override;
  core0::RefreshClass refresh_class() const override { return core0::RefreshClass::Static; }
  core0::ms_t next_deadline(core0::ms_t now) override { return now + 60000; }

  const char* title() const { return title_; }
  const char* question() const { return question_; }
  const char* detail() const { return detail_; }
  bool        yes() const { return yes_; }

 private:
  const char* name_;
  const char* title_;
  const char* question_;
  const char* detail_;
  void (*on_yes_)();
  uint8_t     posted_id_;
  bool        yes_ = false;
};

// The shared instance (name "confirm"), for confirmations that are not a menu row.
ConfirmScreen& confirm_screen();
// Sets the shared instance and pushes it. `question` and `detail` are kept by pointer (static strings).
void show_confirm(const char* question, void (*on_yes)(), uint8_t posted_id = 0,
                  const char* detail = ConfirmScreen::kDefaultDetail);

}  // namespace panel
