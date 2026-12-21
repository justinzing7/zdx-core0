// tokens.h — the B Mk1 "Panel" design tokens as constants (design/tokens.json, design/motion.json; Mk1 values).
// Everything in the library draws from these numbers; test_core0_panel_tokens checks them against the JSON keys.
#pragma once
#include <core0/core0.h>

namespace panel {

// ---- geometry ----------------------------------------------------------------------------------------------------
const int16_t kW = 128, kH = 64;           // display.w, display.h
const int16_t kTitleH = 9;                 // title: inverted bar height
const int16_t kBodyY = 11;                 // first content row under the title bar
const int16_t kRowH = 13;                  // menu.row_h
const uint8_t kRows = 4;                   // menu.visible_rows
const int16_t kInset = 10;                 // row label x
const int16_t kIconShift = 11;             // menu.row_icons: label shifts 11 px
const int16_t kValueRightX = 123;          // menu.value_right_x (Mk1)
const int16_t kHintY = 55;                 // key_hint.row_y (Mk1)
const int16_t kGlyphX = 4, kGlyphY = 17;   // big moment glyph (big_glyph: 7x7 scaled 3x)
const int16_t kMomentTextX = 31;           // moment headline x (glyph 21 px + 6)

// ---- motion (motion.json) ----------------------------------------------------------------------------------------
const uint16_t kGlideMs = 80;              // highlight_glide.ms, easeOutQuart
const uint16_t kSlideMs = 160;             // kinds.deeper / kinds.back, easeOutQuart
const uint16_t kUpMs = 200;                // kinds.moment, easeOutQuart
const uint16_t kFadeMs = 250;              // kinds.moment_end, linear
const uint16_t kMarqueeDelayMs = 1000;     // marquee.delay_ms
const uint16_t kMarqueePxPerS = 30;        // marquee.speed_px_s
const uint16_t kMarqueeEndMs = 800;        // marquee.pause_end_ms
const uint16_t kNoticeMs = 2000;           // gui_elements.popup: 2 s timer line

}  // namespace panel
