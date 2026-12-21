// art.h — the panel look's generic bitmaps (B Mk1 icons and digits). Sources: lib/core0_panel/assets/src, generated
// into src/panel/gen with templates/tools/img2c.py --invert (regenerating reproduces the headers byte for byte).
// One definition each (art.cpp includes the generated headers once), so screens share the flash copy.
// A product's own art lives in the product; only what is linked is kept.
#pragma once
#include <core0/core0.h>

namespace panel {
namespace art {

// 5x3 arrows (up, down) and 3x5 (left, right; `right` is also the crumb separator and the selection mark).
extern const core0::Bitmap up;
extern const core0::Bitmap down;
extern const core0::Bitmap left;
extern const core0::Bitmap right;
extern const core0::Bitmap check;
extern const core0::Bitmap check_x3;
extern const core0::Bitmap cross;
extern const core0::Bitmap cross_x3;
extern const core0::Bitmap warn;
extern const core0::Bitmap warn_x3;
extern const core0::Bitmap battery_low;
extern const core0::Bitmap battery_low_x3;
extern const core0::Bitmap bolt;
// 13x7 battery gauge: index = bars shown, 0..3.
extern const core0::Bitmap battery_gauge[4];
extern const core0::Bitmap wifi;
extern const core0::Bitmap gear;
extern const core0::Bitmap speaker;
extern const core0::Bitmap star;
extern const core0::Bitmap selftest;
extern const core0::Bitmap alarm;
extern const core0::Bitmap bulb;

// Extended digits: index 0..9, 10 = dash ('-').
extern const core0::Bitmap* const kDigitsXl[11];  // 25x34
extern const core0::Bitmap* const kDigitsM[11];   // 14x20

}  // namespace art
}  // namespace panel
