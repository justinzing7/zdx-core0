// fonts.cpp — see fonts.h. The backend is chosen by what the build can see, not by a flag.
#include "panel/fonts.h"

// On a board, U8g2 is required (the fonts go straight to it) and the plain include lets PlatformIO's dependency
// finder link U8g2 to this library. On a host, a render build that puts U8g2's C core on the include path gets the
// real fonts; host tests get tags.
#if defined(ARDUINO)
#include <U8g2lib.h>
#define PANEL_FONTS_U8G2 1
#elif defined(__has_include)
#if __has_include(<u8g2.h>)
#include <u8g2.h>
#define PANEL_FONTS_U8G2 1
#endif
#endif

namespace panel {
#if defined(PANEL_FONTS_U8G2)
const core0::FontRef kFontUi = u8g2_font_6x10_tf;
const core0::FontRef kFontCaps = u8g2_font_5x7_tf;
const core0::FontRef kFontTiny = u8g2_font_4x6_tf;
#else
namespace {
const char kUiTag = 'U';
const char kCapsTag = 'K';
const char kTinyTag = 't';
}  // namespace
const core0::FontRef kFontUi = &kUiTag;
const core0::FontRef kFontCaps = &kCapsTag;
const core0::FontRef kFontTiny = &kTinyTag;
#endif
}  // namespace panel
