// fonts.h — the panel look's three type roles (B Mk1: design tokens "type"). Screens pass these to Gfx::set_font
// (or nullptr = the panel's default, which a U8g2 panel sets to kFontUi) and never include a backend font header.
//
// With U8g2 visible to the build (<U8g2lib.h> on target, <u8g2.h> on a host render build) they are the U8g2 font
// arrays; otherwise three distinct tags, for host tests whose mock Gfx measures text by its own rule.
// Digits are bitmaps (panel/art.h kDigitsXl, kDigitsM), not fonts.
#pragma once
#include <core0/core0.h>

namespace panel {
extern const core0::FontRef kFontUi;    // u8g2_font_6x10_tf: labels, values, headlines (also the panel default)
extern const core0::FontRef kFontCaps;  // u8g2_font_5x7_tf: titles, key chips, details (written in caps)
extern const core0::FontRef kFontTiny;  // u8g2_font_4x6_tf: very small print (a version under a splash)
}  // namespace panel
