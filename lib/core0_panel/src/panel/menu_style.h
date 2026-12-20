// menu_style.h — the panel look's menu, drawn through the foundation's MenuStyle hook (core0 0.3.0): the foundation
// keeps navigation, editing and events; this only draws. Moved from REMtrak's 007 menu style (010).
//
// Title bar with crumb and NN/NN (position among the actionable rows), 13 px rows from y 11, a 1 px frame + ▶ on
// the selection (gliding 80 ms OutQuart), labels at x 10 (x 21 with a row icon), values right at x 123 (6x10 when
// ≤ 48 px, else caps), toggle boxes for On/Off rows, › for submenus and screens, an empty-label Info row as the
// "[ STATUS ]" line. Power contract: none (pure drawing).
//
// The product supplies two static tables at boot: row icons for one menu (set_menu_icons) and short crumbs for
// parent titles (set_crumbs). Both are optional.
#pragma once
#include <core0/core0.h>

namespace panel {

extern const core0::MenuStyle kMenuStyle;
// The design's motion table (motion.json): slides 160 ms OutQuart, SlideUp 200 ms OutQuart, Fade 250 ms Linear.
// Registered with core0::ui::set_motion at boot.
extern const core0::MotionSpec kMotion;

void menu_draw(core0::Gfx& g, const core0::MenuView& v);

// A row icon: rows of the menu given to set_menu_icons whose MenuItem::id matches draw `icon` and shift the label.
struct MenuIcon {
  uint8_t item_id;             // MenuItem::id
  const core0::Bitmap* icon;   // nullptr = no icon
};
// A crumb: a parent screen titled `parent_title` (matched as a whole word, case-insensitive) shows as `crumb`.
struct Crumb {
  const char* parent_title;
  const char* crumb;           // keep it short: it must fit before the title (the header drops it otherwise)
};
// The tables are read on every draw and must outlive the program (static). nullptr / 0 = none.
void set_menu_icons(const core0::Menu* menu, const MenuIcon* table, uint8_t n);
void set_crumbs(const Crumb* table, uint8_t n);

// The short crumb for a parent screen title ("SETTINGS" -> "SET" with REMtrak's table), or nullptr.
const char* menu_crumb(const char* parent_title);

// Range rows 0..99 without a custom text edit full-screen (design editor.value: M digits + scale); the rest inline.
bool menu_full_editor(const core0::MenuItem& it);

}  // namespace panel
