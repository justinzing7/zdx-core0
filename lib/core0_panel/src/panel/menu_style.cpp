// menu_style.cpp — see menu_style.h. Geometry from the design (REMtrak design/b-mk1 zt.py Mk1.menu / Mk1.row).
#include "panel/menu_style.h"

#include <stdio.h>
#include <string.h>

#include "panel/kit.h"

using namespace core0;

namespace panel {
namespace {

const Menu* s_icon_menu = nullptr;
const MenuIcon* s_icons = nullptr;
uint8_t s_n_icons = 0;
const Crumb* s_crumbs = nullptr;
uint8_t s_n_crumbs = 0;

const Bitmap* row_icon(const Menu& m, uint8_t id) {
  if (&m != s_icon_menu || !s_icons) return nullptr;
  for (uint8_t i = 0; i < s_n_icons; ++i)
    if (s_icons[i].item_id == id) return s_icons[i].icon;
  return nullptr;
}

bool is_on_off(const char* s, bool* on) {
  if (strcmp(s, "On") == 0) { *on = true; return true; }
  if (strcmp(s, "Off") == 0) { *on = false; return true; }
  return false;
}

// How a menu item draws: kind, value text and toggle state.
kit::RowKind row_kind(const MenuItem& it, char* val, uint8_t n, bool* on) {
  val[0] = 0;
  *on = false;
  switch (it.kind) {
    case MenuItemKind::Info:
      menu_value_text(it, val, n);
      return it.label[0] ? kit::RowKind::Info : kit::RowKind::Status;
    case MenuItemKind::Toggle:
      *on = it.value && *it.value;
      return kit::RowKind::Toggle;
    case MenuItemKind::Range:
    case MenuItemKind::Choice:
      menu_value_text(it, val, n);
      return kit::RowKind::Value;
    case MenuItemKind::Submenu:
    case MenuItemKind::Screen:
      if (it.format_value) it.format_value(val, n);
      return kit::RowKind::Submenu;
    case MenuItemKind::Action:
      if (it.format_value) {
        it.format_value(val, n);
        if (is_on_off(val, on)) { val[0] = 0; return kit::RowKind::Toggle; }  // FR-012: On/Off is a toggle
        return kit::RowKind::Value;
      }
      return kit::RowKind::Action;
    default: return kit::RowKind::Action;
  }
}


bool same_word(const char* a, const char* b) {  // case-insensitive (screen names are lower case, menu titles caps)
  for (; *a && *b; ++a, ++b) {
    const char x = (*a >= 'a' && *a <= 'z') ? static_cast<char>(*a - 32) : *a;
    const char y = (*b >= 'a' && *b <= 'z') ? static_cast<char>(*b - 32) : *b;
    if (x != y) return false;
  }
  return *a == *b;
}

}  // namespace

void set_menu_icons(const Menu* menu, const MenuIcon* table, uint8_t n) {
  s_icon_menu = table && n ? menu : nullptr;
  s_icons = table;
  s_n_icons = table ? n : 0;
}

void set_crumbs(const Crumb* table, uint8_t n) {
  s_crumbs = table;
  s_n_crumbs = table ? n : 0;
}

const char* menu_crumb(const char* parent) {
  if (!parent || !s_crumbs) return nullptr;
  for (uint8_t i = 0; i < s_n_crumbs; ++i)
    if (s_crumbs[i].parent_title && same_word(parent, s_crumbs[i].parent_title)) return s_crumbs[i].crumb;
  return nullptr;
}

namespace {

bool full_editor(const MenuItem& it) {
  return it.kind == MenuItemKind::Range && !it.format_value && it.value && it.min >= 0 && it.max <= 99;
}

// design editor.value: the row's label as the title, M digits, a 0..max scale, hints. The foundation still owns
// the keys (Up/Down step, Select/Back leave).
void draw_value_editor(Gfx& g, const MenuItem& it, const char* crumb) {
  kit::header(g, it.label, nullptr, crumb);
  char s[8];
  snprintf(s, sizeof(s), "%02d", *it.value);
  const int16_t tw = kit::digits_width(kit::Digits::M, s);
  kit::digits(g, kit::Digits::M, static_cast<int16_t>((kit::kW - tw) / 2), 13, s);
  kit::scale(g, 14, 42, 101, *it.value, it.max);
  kit::hints(g, "UP/DN", "adjust", "SEL", "ok");
}

}  // namespace

bool menu_full_editor(const MenuItem& it) { return full_editor(it); }

void menu_draw(Gfx& g, const MenuView& v) {
  const Menu& m = *v.menu;
  if (v.editing && full_editor(m.items[v.sel])) {
    // The crumb is this menu's own short name when it has one ("SET" in Settings), as the design shows.
    draw_value_editor(g, m.items[v.sel], menu_crumb(m.title));
    return;
  }
  // NN/NN among the actionable rows (a status line is not a position).
  uint8_t pos = 0, count = 0;
  for (uint8_t i = 0; i < m.count; ++i) {
    if (!menu_item_selectable(m.items[i])) continue;
    ++count;
    if (i <= v.sel) pos = count;
  }
  char pc[8] = "";
  if (count > 0) snprintf(pc, sizeof(pc), "%02u/%02u", pos, count);
  kit::header(g, m.title, count > 0 ? pc : nullptr, menu_crumb(v.parent_title));

  const MenuStyle& st = kMenuStyle;
  uint8_t nvis = 0;
  for (uint8_t i = 0; i < m.count; ++i) nvis += menu_item_visible(m.items[i]);
  bool sel_drawn = false;
  for (uint8_t r = 0; r < st.rows && v.scroll + r < nvis; ++r) {
    const uint8_t idx = menu_nth_visible(m, static_cast<uint8_t>(v.scroll + r));
    const MenuItem& it = m.items[idx];
    const int16_t y = static_cast<int16_t>(st.first_row_y + r * st.row_h);
    char val[40];
    bool on = false;
    const kit::RowKind kind = row_kind(it, val, sizeof(val), &on);
    const bool sel = idx == v.sel && kind != kit::RowKind::Status;
    int16_t mq = 0;
    if (sel && kind == kit::RowKind::Info) {
      const int16_t tw = kit::text_width(g, kit::Font::Small, val);
      mq = kit::marquee_offset(tw, 60, v.now - v.sel_since);
    }
    kit::row(g, y, it.label, kind, val, on, false, row_icon(m, it.id), mq);
    if (sel) sel_drawn = true;
    if (sel && v.editing && val[0]) {  // the value being edited is framed
      const kit::Font f = kit::text_width(g, kit::Font::Ui, val) <= 48 ? kit::Font::Ui : kit::Font::Small;
      const int16_t w = kit::text_width(g, f, val);
      const Rect fr = {static_cast<int16_t>(kit::kValueRightX - w - 3), static_cast<int16_t>(y + 1),
                       static_cast<int16_t>(w + 5), 11};
      g.rect(fr, Color::White, false);
    }
  }
  // The frame + ▶ at the eased y (the glide), clamped to the row area.
  if (sel_drawn) kit::selection(g, v.sel_y);
}

const MotionSpec kMotion = {{160, Ease::OutQuart}, {200, Ease::OutQuart}, {250, Ease::Linear}};

const MenuStyle kMenuStyle = {kit::kBodyY, kit::kRowH, kit::kRows, 80, Ease::OutQuart, menu_draw};

}  // namespace panel
