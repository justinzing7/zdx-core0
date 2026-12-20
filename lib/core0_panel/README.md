# core0-panel

The B Mk1 "Panel" look for 128×64 monochrome displays, as a ZDX CORE-0 add-on library (namespace `panel`,
headers `<panel/...>`). Contract: `spec/modules/panel.md`. Getting started: `QUICKSTART.md` §6.

A project that includes no `<panel/...>` header links none of this library.

## Artwork

New icons are drawn to the same grid as the shipped ones and converted with the foundation's asset tool. Once
converted, they sit in menu rows, title bars and moments exactly like the library's own icons.

### Sizes

The layout runs on an 8 px rhythm (rows 13 px, title bar 9 px). Draw to these sizes:

| Use | Size | Shipped examples (`panel::art::`) | Where it goes |
|---|---|---|---|
| Row icon, title-bar icon | 7×7 | `gear`, `star`, `alarm`, `bulb`, `wifi`, `check`, `warn` | row: x 10, row top + 3; the label moves 11 px right |
| Arrows | 5×3, 3×5 | `up`, `down`, `left`, `right` | scroll marks, the crumb separator, the selection ▶ |
| Moment glyph | 21×21 | `check_x3`, `cross_x3`, `warn_x3` | `kit::moment()`: x 4, y 17; the text starts at x 31 |
| Digits | 25×34 (XL), 14×20 (M) | `kDigitsXl[11]`, `kDigitsM[11]` (0–9, then the dash) | the time editor, the value editor |

Keep row icons inside 7×7: a row is 13 px high and the label sits 11 px to the right of the icon's left edge.

### Convert

Draw light-on-dark (white strokes on black), 1 px lines, no anti-aliasing, saved as PNG at the exact size. Then:

```bash
# from the product's root, with Pillow installed
python zdx-core0/templates/tools/img2c.py --src assets/src --out src/assets/gen --invert
```

`assets/src/plug.png` (7×7) becomes `src/assets/gen/plug.h` with `static const core0::Bitmap kBmpPlug`. Include
the generated header **once**, in one `.cpp`, and give it a name the screens share:

```cpp
// art.cpp
#include "assets/gen/plug.h"
const core0::Bitmap plug = kBmpPlug;

// main.cpp: a main-menu row icon next to the library's own
static const panel::MenuIcon kMainIcons[] = {{10, &panel::art::gear}, {12, &plug}};
```

`--invert` matches the library's sources (light-on-dark); without it, dark pixels are drawn. The output is
deterministic: commit the PNG and the header together.

### Tokens

`panel/tokens.h` holds the design's numbers (`design/tokens.json`, `design/motion.json`; Mk1 values). Screens
built with `panel::kit::` use them already; use the same constants for anything drawn by hand.

```text
 x 0                                                          127
 ┌────────────────────────────────────────────────────────────┐  y 0
 │ SET ▸ TITLE                                   01/05  62%   │  title bar, inverted, kTitleH 9 (text baseline 7)
 └────────────────────────────────────────────────────────────┘  y 8
                                                                  y 11 = kBodyY (first row top)
 ┌────────────────────────────────────────────────────────────┐
 │▶ [i] Label                                         Value   │  row, kRowH 13: ▶ at x 2, icon at x 10 (7×7),
 └────────────────────────────────────────────────────────────┘  label at kInset 10 (+ kIconShift 11 with an icon),
     Label                                            [■]        value right-aligned at kValueRightX 123,
     Label                                             ›         toggle box at x 116, › at x 120
     Label                                                       kRows 4 visible rows (y 11, 24, 37, 50)
 [SEL] ACTION  [BACK] ACTION                                      hint row: key chips from x 1 at kHintY 55
                                                                  y 63
```

Motion: selection glide `kGlideMs` 80 (OutQuart), slides `kSlideMs` 160 (OutQuart), rise `kUpMs` 200 (OutQuart),
fade `kFadeMs` 250 (Linear); notices stay `kNoticeMs` 2000.

### Check

Regenerating the library's own art reproduces the committed headers byte for byte:

```bash
cd zdx-core0/lib/core0_panel
python ../../templates/tools/img2c.py --src assets/src --out /tmp/panel-gen --invert
diff -r /tmp/panel-gen src/panel/gen && echo identical
```
