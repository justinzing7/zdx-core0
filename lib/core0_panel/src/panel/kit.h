// kit.h — the drawing kit: the B Mk1 "Panel" language (design/tokens.json) implemented once. Contract:
// spec/modules/panel.md. Geometry follows the design's generator (REMtrak design/b-mk1/tools/zt.py class Mk1), so
// screens drawn with it match the design's reference screens. Moved from REMtrak's 007 kit unchanged (010).
//
// Stateless, no heap: every function draws through core0::Gfx from its arguments. Text in the caps font is
// upper-cased here, so callers pass natural strings. Power contract: none (pure drawing).
#pragma once
#include <core0/core0.h>

#include "panel/tokens.h"

namespace panel {
namespace kit {

// ---- geometry: panel/tokens.h (tokens.json), also reachable as panel::kit::k* -----------------------------------
using panel::kW;
using panel::kH;
using panel::kTitleH;
using panel::kBodyY;
using panel::kRowH;
using panel::kRows;
using panel::kInset;
using panel::kIconShift;
using panel::kValueRightX;
using panel::kHintY;
using panel::kGlyphX;
using panel::kGlyphY;
using panel::kMomentTextX;

// ---- text --------------------------------------------------------------------------------------------------------
// Caps = 5x7 upper-cased (labels, chrome); Small = the same 5x7 as given (long values, as the design draws them).
enum class Font : uint8_t { Ui, Caps, Tiny, Small };
void    set_font(core0::Gfx& g, Font f);
// Draw `s` with baseline y; Caps text is upper-cased. Returns the advance width.
int16_t text(core0::Gfx& g, int16_t x, int16_t y, Font f, const char* s, core0::Color c = core0::Color::White,
             core0::Align a = core0::Align::Left);
int16_t text_width(core0::Gfx& g, Font f, const char* s);
// Copies `s` upper-cased into `out` (always NUL-terminated).
void    upper(const char* s, char* out, uint8_t n);
// The one shortening rule (FR-006), as the design's generator: `s` if it fits `max_w`, else drop characters until
// the text plus "..." fits. Returns `out`.
const char* fit_text(core0::Gfx& g, Font f, const char* s, int16_t max_w, char* out, uint8_t n);
// Word-wrap `s` into at most `max_lines` lines of `width`, drawn from baseline y every `lh` px. Returns lines drawn.
uint8_t wrap_text(core0::Gfx& g, int16_t x, int16_t y, Font f, const char* s, int16_t width, int16_t lh,
                  uint8_t max_lines, core0::Align a = core0::Align::Left);
// Marquee for an over-long value on the selected row: 0 for 1000 ms, then 30 px/s up to `text_w - box_w`, hold
// 800 ms, restart. Pure.
int16_t marquee_offset(int16_t text_w, int16_t box_w, core0::ms_t ms_since_selected);

// ---- primitives -------------------------------------------------------------------------------------------------
void hline(core0::Gfx& g, int16_t x, int16_t y, int16_t w, bool dotted = false, core0::Color c = core0::Color::White);
// Rounded box drawn pixel by pixel as the design does (corner cut when (r-cx)+(r-cy) > r).
void rbox(core0::Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t r, bool filled,
          core0::Color c = core0::Color::White);
void icon(core0::Gfx& g, int16_t x, int16_t y, const core0::Bitmap& bm, core0::Color c = core0::Color::White);

// ---- chrome -----------------------------------------------------------------------------------------------------
// Inverted title bar. `pos` ("01/05"), `right` (e.g. "62%"), then `icons` right-aligned. `crumb` shows as
// "CRUMB ▸ TITLE" only when it fits before the right-hand items. Returns kBodyY.
int16_t header(core0::Gfx& g, const char* title, const char* pos = nullptr, const char* crumb = nullptr,
               const char* right = nullptr, const core0::Bitmap* const* icons = nullptr, uint8_t n_icons = 0);
// One inverted key chip at (x, y); returns the x after it.
int16_t keychip(core0::Gfx& g, int16_t x, int16_t y, const char* key);
// Key-hint row: "[K1] A1  [K2] A2" from x 1 at kHintY. Keys: SEL, BACK, UP/DN, ANY. Actions are upper-cased.
void    hints(core0::Gfx& g, const char* k1, const char* a1, const char* k2 = nullptr, const char* a2 = nullptr);
// The moment template: header, big glyph left (optional), headline ≤ 2 lines (6x10), detail ≤ 2 lines (caps),
// hint row. Returns the baseline y after the text (for extra content).
int16_t moment(core0::Gfx& g, const char* title, const core0::Bitmap* glyph, const char* headline,
               const char* detail = nullptr, const char* k1 = nullptr, const char* a1 = nullptr,
               const char* k2 = nullptr, const char* a2 = nullptr, const char* right = nullptr);
// Status line "[ TEXT ]" in caps at row y, with the dotted rule under it.
void    status_line(core0::Gfx& g, int16_t row_y, const char* s, int16_t x = kInset);

// ---- menu rows (also used by Storage and details) ---------------------------------------------------------------
enum class RowKind : uint8_t { Action, Submenu, Toggle, Value, Info, Status };
// One 13 px row at y. `value`: the right-hand text (Value/Info; Submenu shows it left of the ›). `on`: Toggle.
// `selected` draws the frame and ▶. `marquee_px` scrolls an over-long Info value left.
void    row(core0::Gfx& g, int16_t y, const char* label, RowKind kind, const char* value, bool on, bool selected,
            const core0::Bitmap* row_icon = nullptr, int16_t marquee_px = 0);
void    selection(core0::Gfx& g, int16_t y);  // the frame + ▶ alone (the glide draws it at an eased y)
void    toggle_box(core0::Gfx& g, int16_t x, int16_t y, bool on);

// ---- GUI elements -----------------------------------------------------------------------------------------------
void progress(core0::Gfx& g, int16_t x, int16_t y, int16_t w, uint16_t permille);      // 1 px frame, 3x3 blocks / 4 px
// 4 dots on a 1 px track between x0 and x1; labels under. done < state, current = state (`ring` false draws it
// filled: the blink), failed = cross at `fail_at` (-1 = none).
void steps(core0::Gfx& g, int16_t x0, int16_t x1, int16_t y, const char* const* labels, uint8_t n, uint8_t state,
           int8_t fail_at, bool ring = true);
void vu(core0::Gfx& g, int16_t x, int16_t y, uint8_t level_pct, uint8_t peak_pct, uint8_t segs = 24);
void scale(core0::Gfx& g, int16_t x, int16_t y, int16_t w, int16_t val, int16_t vmax);
void battery_glyph(core0::Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t pct, uint8_t border = 2,
                   uint8_t segs = 5, bool warn = false);
// 7 day boxes centred, `mask` bit 0 = Mon .. bit 6 = Sun; cursor 0..6 or -1.
void day_boxes(core0::Gfx& g, int16_t y, uint8_t mask, int8_t cursor);
void button(core0::Gfx& g, int16_t x, int16_t y, int16_t w, const char* label, bool selected);
// Notice card with its shadow; the caller draws the text and the timer line.
void popup(core0::Gfx& g, int16_t x, int16_t y, int16_t w, int16_t h);

// ---- digits (Extended bitmaps) ----------------------------------------------------------------------------------
enum class Digits : uint8_t { XL, M };  // XL 25x34 gap 4 colon 4x4; M 14x20 gap 3 colon 3x3
int16_t digits_width(Digits d, const char* s);  // '0'-'9', '-', ':' and ' ' (a blank cell)
// Draw at (x, y) top-left; `colon_on` false leaves the colon dark (blink). Returns the drawn width.
int16_t digits(core0::Gfx& g, Digits d, int16_t x, int16_t y, const char* s, bool colon_on = true,
               core0::Color c = core0::Color::White);

// The time editor's digits (design editor.time.* / editor.alarm.*): "hh:mm" in XL centred at y 14; `field` 0 = hours,
// 1 = minutes draws the 2 px underline and the ▲ above it; -1 none (saving). `hh` may start with ' ' (12 h).
void time_editor_digits(core0::Gfx& g, const char* hh, const char* mm, int8_t field);

}  // namespace kit
}  // namespace panel
