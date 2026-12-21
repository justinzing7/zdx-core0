// kit.cpp — see kit.h. Each function mirrors the design generator (design/b-mk1/tools/zt.py Mk1,
// screens_b.py), so the firmware's pixels match design/b-mk1/screens. Rounding follows the generator: Python's
// round() only differs from (v * n + half) / d at exact halves, which these layouts never hit.
#include "panel/kit.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "panel/art.h"
#include "panel/fonts.h"

using core0::Align;
using core0::Bitmap;
using core0::Color;
using core0::Gfx;
using core0::Rect;

namespace panel {
namespace kit {
namespace {

const uint8_t kTextMax = 64;

core0::FontRef font_ref(Font f) {
  switch (f) {
    case Font::Caps:
    case Font::Small: return kFontCaps;
    case Font::Tiny: return kFontTiny;
    default: return kFontUi;
  }
}

void box(Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h, bool filled, Color c = Color::White) {
  if (w <= 0 || h <= 0) return;
  const Rect r = {x, y, w, h};
  g.rect(r, c, filled);
}

}  // namespace

// ---- text ----------------------------------------------------------------------------------------------------------

void set_font(Gfx& g, Font f) { g.set_font(font_ref(f)); }

void upper(const char* s, char* out, uint8_t n) {
  if (n == 0) return;
  uint8_t i = 0;
  for (; s && s[i] && i + 1 < n; ++i) out[i] = static_cast<char>(toupper(static_cast<unsigned char>(s[i])));
  out[i] = 0;
}

int16_t text_width(Gfx& g, Font f, const char* s) {
  set_font(g, f);
  if (f != Font::Caps) return g.text_width(s);
  char u[kTextMax];
  upper(s, u, sizeof(u));
  return g.text_width(u);
}

int16_t text(Gfx& g, int16_t x, int16_t y, Font f, const char* s, Color c, Align a) {
  if (!s) return 0;
  set_font(g, f);
  if (f != Font::Caps) return g.text(x, y, s, c, a);
  char u[kTextMax];
  upper(s, u, sizeof(u));
  return g.text(x, y, u, c, a);
}

const char* fit_text(Gfx& g, Font f, const char* s, int16_t max_w, char* out, uint8_t n) {
  // zt.py truncate(): drop characters until text + "..." fits. The "..." always marks a cut (FR-006).
  if (n == 0) return out;
  snprintf(out, n, "%s", s ? s : "");
  if (text_width(g, f, out) <= max_w) return out;
  size_t len = strlen(out);
  char buf[kTextMax + 4];
  while (len > 0) {
    --len;
    snprintf(buf, sizeof(buf), "%.*s...", static_cast<int>(len), out);
    if (text_width(g, f, buf) <= max_w) break;
  }
  snprintf(out, n, "%.*s...", static_cast<int>(len), s);
  return out;
}

uint8_t wrap_text(Gfx& g, int16_t x, int16_t y, Font f, const char* s, int16_t width, int16_t lh, uint8_t max_lines,
                  Align a) {
  // zt.py wrap(): greedy by words; a word that doesn't fit starts the next line.
  if (!s || max_lines == 0) return 0;
  char src[kTextMax];
  if (f == Font::Caps) upper(s, src, sizeof(src));
  else snprintf(src, sizeof(src), "%s", s);
  char cur[kTextMax] = "", cand[kTextMax * 2];
  uint8_t lines = 0;
  const char* p = src;
  auto emit = [&](const char* line) {
    if (lines >= max_lines) return;
    const int16_t ly = static_cast<int16_t>(y + lines * lh);
    if (a == Align::Center) text(g, static_cast<int16_t>(x + width / 2), ly, f, line, Color::White, Align::Center);
    else text(g, x, ly, f, line);
    ++lines;
  };
  while (*p) {
    while (*p == ' ') ++p;
    if (!*p) break;
    const char* e = p;
    while (*e && *e != ' ') ++e;
    char word[kTextMax];
    snprintf(word, sizeof(word), "%.*s", static_cast<int>(e - p), p);
    if (cur[0]) snprintf(cand, sizeof(cand), "%s %s", cur, word);
    else snprintf(cand, sizeof(cand), "%s", word);
    if (text_width(g, f, cand) <= width) {
      snprintf(cur, sizeof(cur), "%.*s", static_cast<int>(sizeof(cur) - 1), cand);
    } else {
      emit(cur);
      snprintf(cur, sizeof(cur), "%s", word);
    }
    p = e;
  }
  if (cur[0]) emit(cur);
  return lines;
}

int16_t marquee_offset(int16_t text_w, int16_t box_w, core0::ms_t ms) {
  if (text_w <= box_w) return 0;
  const uint32_t travel = static_cast<uint32_t>(text_w - box_w);
  const uint32_t move_ms = travel * 1000u / 30u;
  const uint32_t cycle = 1000u + move_ms + 800u;
  const uint32_t t = ms % cycle;
  if (t < 1000u) return 0;
  if (t < 1000u + move_ms) return static_cast<int16_t>((t - 1000u) * 30u / 1000u);
  return static_cast<int16_t>(travel);
}

// ---- primitives -----------------------------------------------------------------------------------------------------

void hline(Gfx& g, int16_t x, int16_t y, int16_t w, bool dotted, Color c) {
  if (!dotted) {
    box(g, x, y, w, 1, true, c);
    return;
  }
  for (int16_t i = 0; i < w; i = static_cast<int16_t>(i + 2)) g.pixel(static_cast<int16_t>(x + i), y, c);
}

void rbox(Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t r, bool filled, Color c) {
  for (int16_t j = 0; j < h; ++j)
    for (int16_t i = 0; i < w; ++i) {
      if (r) {
        const int16_t cx = i < w - 1 - i ? i : static_cast<int16_t>(w - 1 - i);
        const int16_t cy = j < h - 1 - j ? j : static_cast<int16_t>(h - 1 - j);
        if (cx < r && cy < r && (r - cx) + (r - cy) > r) continue;
      }
      if (filled || i == 0 || i == w - 1 || j == 0 || j == h - 1)
        g.pixel(static_cast<int16_t>(x + i), static_cast<int16_t>(y + j), c);
    }
}

void icon(Gfx& g, int16_t x, int16_t y, const Bitmap& bm, Color c) { g.bitmap(x, y, bm, c); }

// ---- chrome ---------------------------------------------------------------------------------------------------------

int16_t header(Gfx& g, const char* title, const char* pos, const char* crumb, const char* right,
               const Bitmap* const* icons, uint8_t n_icons) {
  box(g, 0, 0, kW, kTitleH, true);
  int16_t x = 3;
  const int16_t reserve = static_cast<int16_t>((pos ? text_width(g, Font::Caps, pos) + 6 : 0) +
                                               (right ? text_width(g, Font::Caps, right) + 6 : 0));
  if (crumb && x + text_width(g, Font::Caps, crumb) + text_width(g, Font::Caps, title) + 9 > 125 - reserve)
    crumb = nullptr;
  if (crumb) {
    x = static_cast<int16_t>(x + text(g, x, 7, Font::Caps, crumb, Color::Black) + 2);
    icon(g, x, 2, art::right, Color::Black);
    x = static_cast<int16_t>(x + 5);
  }
  text(g, x, 7, Font::Caps, title, Color::Black);
  int16_t rx = 125;
  if (pos) rx = static_cast<int16_t>(rx - text(g, rx, 7, Font::Caps, pos, Color::Black, Align::Right) - 4);
  if (right) rx = static_cast<int16_t>(rx - text(g, rx, 7, Font::Caps, right, Color::Black, Align::Right) - 4);
  for (int i = static_cast<int>(n_icons) - 1; icons && i >= 0; --i) {
    rx = static_cast<int16_t>(rx - icons[i]->w);
    icon(g, rx, 1, *icons[i], Color::Black);
    rx = static_cast<int16_t>(rx - 2);
  }
  return kBodyY;
}

int16_t keychip(Gfx& g, int16_t x, int16_t y, const char* key) {
  const int16_t w = static_cast<int16_t>(text_width(g, Font::Caps, key) + 4);
  box(g, x, y, w, 9, true);
  text(g, static_cast<int16_t>(x + 2), static_cast<int16_t>(y + 7), Font::Caps, key, Color::Black);
  return static_cast<int16_t>(x + w);
}

void hints(Gfx& g, const char* k1, const char* a1, const char* k2, const char* a2) {
  int16_t x = 1;
  const char* keys[2] = {k1, k2};
  const char* acts[2] = {a1, a2};
  for (int i = 0; i < 2; ++i) {
    if (!keys[i]) continue;
    x = keychip(g, x, kHintY, keys[i]);
    if (acts[i] && acts[i][0])
      x = static_cast<int16_t>(x + 2 + text(g, static_cast<int16_t>(x + 2), kHintY + 7, Font::Caps, acts[i]) + 6);
  }
}

int16_t moment(Gfx& g, const char* title, const Bitmap* glyph, const char* headline, const char* detail,
               const char* k1, const char* a1, const char* k2, const char* a2, const char* right) {
  header(g, title, nullptr, nullptr, right);
  int16_t tx = 4, tw = 120;
  if (glyph) {
    icon(g, kGlyphX, kGlyphY, *glyph);
    tx = static_cast<int16_t>(kGlyphX + glyph->w + 6);
    tw = static_cast<int16_t>(kW - tx - 2);
  }
  const uint8_t n = wrap_text(g, tx, 25, Font::Ui, headline, tw, 10, 2);
  int16_t y = static_cast<int16_t>(25 + n * 10 + 1);
  if (detail) {
    const uint8_t m = wrap_text(g, tx, y, Font::Caps, detail, tw, 8, 2);
    y = static_cast<int16_t>(y + m * 8);
  }
  if (k1) hints(g, k1, a1, k2, a2);
  return y;
}

void status_line(Gfx& g, int16_t row_y, const char* s, int16_t x) {
  char buf[kTextMax];
  snprintf(buf, sizeof(buf), "[ %s ]", s ? s : "");
  text(g, x, static_cast<int16_t>(row_y + 9), Font::Caps, buf);
  hline(g, x, static_cast<int16_t>(row_y + 11), 113, true);
}

// ---- rows -----------------------------------------------------------------------------------------------------------

void selection(Gfx& g, int16_t y) {
  box(g, 0, y, kW, kRowH, false);
  icon(g, 2, static_cast<int16_t>(y + 4), art::right);
}

void toggle_box(Gfx& g, int16_t x, int16_t y, bool on) {
  box(g, x, y, 7, 7, false);
  if (on) box(g, static_cast<int16_t>(x + 2), static_cast<int16_t>(y + 2), 3, 3, true);
}

void row(Gfx& g, int16_t y, const char* label, RowKind kind, const char* value, bool on, bool selected,
         const Bitmap* row_icon, int16_t marquee_px) {
  if (kind == RowKind::Status) {
    status_line(g, y, value);
    return;
  }
  if (selected) selection(g, y);
  int16_t lx = kInset;
  if (row_icon) {
    icon(g, lx, static_cast<int16_t>(y + 3), *row_icon);
    lx = static_cast<int16_t>(lx + kIconShift);
  }
  const int16_t base = static_cast<int16_t>(y + 9);
  text(g, lx, base, Font::Ui, label);
  switch (kind) {
    case RowKind::Toggle: toggle_box(g, 116, static_cast<int16_t>(y + 3), on); break;
    case RowKind::Submenu:
      icon(g, 120, static_cast<int16_t>(y + 4), art::right);
      if (value && value[0]) text(g, 116, base, Font::Ui, value, Color::White, Align::Right);
      break;
    case RowKind::Value:
    case RowKind::Info: {
      if (!value || !value[0]) break;
      const Font f = text_width(g, Font::Ui, value) <= 48 ? Font::Ui : Font::Small;  // the design keeps its case
      char buf[kTextMax];
      const char* shown = value;
      if (kind == RowKind::Info && text_width(g, f, value) > 60) {
        if (selected && marquee_px > 0) {
          // Character-stepped marquee (no clipping, so it never fights a transition's clip): skip whole glyphs.
          const int16_t cw = text_width(g, f, "M");
          const size_t skip = cw > 0 ? static_cast<size_t>(marquee_px / cw) : 0;
          const size_t len = strlen(value);
          shown = value + (skip < len ? skip : len);
          snprintf(buf, sizeof(buf), "%s", shown);
          size_t n = strlen(buf);
          while (n > 0 && text_width(g, f, buf) > 60) buf[--n] = 0;
          shown = buf;
        } else {
          shown = fit_text(g, f, value, 60, buf, sizeof(buf));
        }
      }
      text(g, kValueRightX, base, f, shown, Color::White, Align::Right);
      break;
    }
    default: break;
  }
}

// ---- GUI elements ---------------------------------------------------------------------------------------------------

void progress(Gfx& g, int16_t x, int16_t y, int16_t w, uint16_t permille) {
  box(g, x, y, w, 7, false);
  const int16_t n = static_cast<int16_t>((w - 2) / 4);
  if (permille > 1000) permille = 1000;
  const int16_t lit = static_cast<int16_t>((static_cast<int32_t>(permille) * n + 500) / 1000);
  for (int16_t i = 0; i < lit; ++i) box(g, static_cast<int16_t>(x + 2 + i * 4), static_cast<int16_t>(y + 2), 3, 3, true);
}

void steps(Gfx& g, int16_t x0, int16_t x1, int16_t y, const char* const* labels, uint8_t n, uint8_t state,
           int8_t fail_at, bool ring) {
  if (n < 2) return;
  hline(g, x0, y, static_cast<int16_t>(x1 - x0 + 1));
  for (uint8_t i = 0; i < n; ++i) {
    const int16_t x = static_cast<int16_t>(x0 + ((x1 - x0) * i * 2 + (n - 1)) / (2 * (n - 1)));
    box(g, static_cast<int16_t>(x - 4), static_cast<int16_t>(y - 4), 9, 9, true, Color::Black);
    if (fail_at >= 0 && i == static_cast<uint8_t>(fail_at)) icon(g, static_cast<int16_t>(x - 3), static_cast<int16_t>(y - 3), art::cross);
    else if (i < state) rbox(g, static_cast<int16_t>(x - 3), static_cast<int16_t>(y - 3), 7, 7, 2, true);
    else if (i == state) rbox(g, static_cast<int16_t>(x - 3), static_cast<int16_t>(y - 3), 7, 7, 2, !ring);
    else box(g, static_cast<int16_t>(x - 1), static_cast<int16_t>(y - 1), 3, 3, true);
    if (labels) text(g, x, static_cast<int16_t>(y + 13), Font::Caps, labels[i], Color::White, Align::Center);
  }
}

void vu(Gfx& g, int16_t x, int16_t y, uint8_t level_pct, uint8_t peak_pct, uint8_t segs) {
  const int16_t lit = static_cast<int16_t>((static_cast<int32_t>(level_pct) * segs + 50) / 100);
  const int16_t peak = static_cast<int16_t>((static_cast<int32_t>(peak_pct) * segs + 50) / 100);
  for (int16_t i = 0; i < segs; ++i) {
    const int16_t hgt = static_cast<int16_t>(2 + (i * 6) / segs);
    const int16_t xx = static_cast<int16_t>(x + i * 5);
    if (i < lit || (peak > lit && i == peak - 1)) box(g, xx, static_cast<int16_t>(y + 8 - hgt), 4, hgt, true);
    else g.pixel(static_cast<int16_t>(xx + 1), static_cast<int16_t>(y + 7), Color::White);
  }
}

void scale(Gfx& g, int16_t x, int16_t y, int16_t w, int16_t val, int16_t vmax) {
  if (vmax <= 0) return;
  if (val < 0) val = 0;
  if (val > vmax) val = vmax;
  hline(g, x, y, w);
  for (int16_t i = 0; i <= vmax; ++i) {
    const int16_t xx = static_cast<int16_t>(x + ((w - 1) * i * 2 + vmax) / (2 * vmax));
    const int16_t h = (i == 0 || i == vmax / 2 || i == vmax) ? 4 : 2;
    box(g, xx, static_cast<int16_t>(y - h), 1, h, true);
  }
  const int16_t xv = static_cast<int16_t>(x + ((w - 1) * val * 2 + vmax) / (2 * vmax));
  box(g, x, static_cast<int16_t>(y + 2), static_cast<int16_t>(xv - x + 1), 2, true);
  icon(g, static_cast<int16_t>(xv - 2), static_cast<int16_t>(y + 4), art::up);
}

void battery_glyph(Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t pct, uint8_t border, uint8_t segs,
                   bool warn) {
  box(g, x, y, w, h, true);
  box(g, static_cast<int16_t>(x + border), static_cast<int16_t>(y + border), static_cast<int16_t>(w - 2 * border),
      static_cast<int16_t>(h - 2 * border), true, Color::Black);
  box(g, static_cast<int16_t>(x + w), static_cast<int16_t>(y + h / 2 - 4), 3, 8, true);
  const int16_t sw = static_cast<int16_t>((w - 2 * border - 2 - (segs - 1) * 2) / segs);
  const int16_t lit = static_cast<int16_t>((static_cast<int32_t>(pct) * segs + 50) / 100);
  for (int16_t i = 0; i < lit && i < segs; ++i)
    box(g, static_cast<int16_t>(x + border + 1 + i * (sw + 2)), static_cast<int16_t>(y + border + 1), sw,
        static_cast<int16_t>(h - 2 * border - 2), true);
  if (warn) {
    const int16_t cx = static_cast<int16_t>(x + w / 2);
    box(g, static_cast<int16_t>(cx - 1), static_cast<int16_t>(y + 5), 3, static_cast<int16_t>(h - 14), true);
    box(g, static_cast<int16_t>(cx - 1), static_cast<int16_t>(y + h - 7), 3, 3, true);
  }
}

void day_boxes(Gfx& g, int16_t y, uint8_t mask, int8_t cursor) {
  static const char* const kDays[7] = {"M", "T", "W", "T", "F", "S", "S"};
  const int16_t bw = 15, gap = 2, x0 = (kW - (7 * bw + 6 * gap)) / 2;
  for (int16_t i = 0; i < 7; ++i) {
    const int16_t x = static_cast<int16_t>(x0 + i * (bw + gap));
    const bool on = (mask >> i) & 1;
    box(g, x, y, bw, 13, on);
    text(g, static_cast<int16_t>(x + bw / 2 + 1), static_cast<int16_t>(y + 10), Font::Caps, kDays[i],
         on ? Color::Black : Color::White, Align::Center);
    if (cursor == i) box(g, x, static_cast<int16_t>(y + 15), bw, 2, true);
  }
}

void button(Gfx& g, int16_t x, int16_t y, int16_t w, const char* label, bool selected) {
  box(g, x, y, w, 11, selected);
  text(g, static_cast<int16_t>(x + w / 2), static_cast<int16_t>(y + 8), Font::Ui, label,
       selected ? Color::Black : Color::White, Align::Center);
}

void popup(Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h) {
  box(g, x, y, w, h, true, Color::Black);
  box(g, x, y, w, h, false);
  box(g, static_cast<int16_t>(x + w), static_cast<int16_t>(y + 1), 1, h, true);
  box(g, static_cast<int16_t>(x + 1), static_cast<int16_t>(y + h), w, 1, true);
}

// ---- digits ---------------------------------------------------------------------------------------------------------

namespace {
struct DigitSet {
  int16_t cw, ch, gap, colon_w, colon_h;
  const Bitmap* const* glyphs;
};
DigitSet set_of(Digits d) {
  if (d == Digits::M) return DigitSet{14, 20, 3, 3, 3, art::kDigitsM};
  return DigitSet{25, 34, 4, 4, 4, art::kDigitsXl};
}
}  // namespace

int16_t digits_width(Digits d, const char* s) {
  const DigitSet ds = set_of(d);
  int16_t w = 0, n = 0;
  for (; s && *s; ++s, ++n) w = static_cast<int16_t>(w + (*s == ':' ? ds.colon_w : ds.cw));
  return n ? static_cast<int16_t>(w + ds.gap * (n - 1)) : 0;
}

int16_t digits(Gfx& g, Digits d, int16_t x, int16_t y, const char* s, bool colon_on, Color c) {
  const DigitSet ds = set_of(d);
  const int16_t x0 = x;
  for (; s && *s; ++s) {
    if (*s == ':') {
      if (colon_on) {
        box(g, x, static_cast<int16_t>(y + ds.ch / 3 - ds.colon_h / 2), ds.colon_w, ds.colon_h, true, c);
        box(g, x, static_cast<int16_t>(y + 2 * ds.ch / 3 - ds.colon_h / 2), ds.colon_w, ds.colon_h, true, c);
      }
      x = static_cast<int16_t>(x + ds.colon_w + ds.gap);
      continue;
    }
    if (*s >= '0' && *s <= '9') g.bitmap(x, y, *ds.glyphs[*s - '0'], c);
    else if (*s == '-') g.bitmap(x, y, *ds.glyphs[10], c);
    x = static_cast<int16_t>(x + ds.cw + ds.gap);
  }
  return x > x0 ? static_cast<int16_t>(x - ds.gap - x0) : 0;
}

void time_editor_digits(Gfx& g, const char* hh, const char* mm, int8_t field) {
  char t[6] = {hh[0], hh[1], ':', mm[0], mm[1], 0};
  const int16_t tw = digits_width(Digits::XL, t);
  const int16_t x = static_cast<int16_t>((kW - tw) / 2), y = 14;
  digits(g, Digits::XL, x, y, t);
  if (field < 0) return;
  const int16_t fw = 2 * 25 + 4;                                         // two cells and their gap
  const int16_t fx = static_cast<int16_t>(field == 0 ? x : x + fw + 4 + 4 + 4);  // + gap, colon, gap
  box(g, fx, static_cast<int16_t>(y + 37), fw, 2, true);
  icon(g, static_cast<int16_t>(fx + fw / 2 - 2), static_cast<int16_t>(y - 4), art::up);
}

}  // namespace kit
}  // namespace panel
