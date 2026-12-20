# Panel: the B Mk1 look for 128×64 mono displays (core0-panel)

Library: `lib/core0_panel` (`core0-panel`, 0.4.0) · Namespace: `panel` · Headers: `<panel/...>` · Depends on:
`core0`; U8g2 on a board (fonts, SSD1306 driver) · Flag: none (linked when a `<panel/...>` header is included)

The look first shipped in REMtrak (features 007 and 011) and moved here unchanged in 0.4.0. Its design of record
is REMtrak's `design/b-mk1`; `lib/core0_panel/design/` holds copies of its `tokens.json` and `motion.json` (Mk1
values).

## Scope

- 128×64 monochrome panels (OLED or LCD). Other sizes and colour panels are out of scope: the tokens are fixed
  pixel values, not a layout engine.
- It is a look, not a framework: navigation, editing, events, the screen stack and transitions stay in `ui`
  (`spec/modules/ui.md`); the library draws through `MenuStyle`, `MotionSpec` and `Gfx`.
- No product names, ids or settings inside the library. Products pass tables and callbacks.

## Opting in

```ini
; platformio.ini: with lib_extra_dirs = zdx-core0/lib the include is enough; on a board, U8g2 too
lib_deps = core0-panel, olikraus/U8g2@^2.35.19
```

```cpp
#include <panel/panel.h>
// at boot, before sys::begin():
core0::ui::set_menu_style(&panel::kMenuStyle);
core0::ui::set_motion(panel::kMotion);
panel::set_menu_icons(&kMainMenu, kMainIcons, count_of(kMainIcons));  // optional
panel::set_crumbs(kCrumbs, count_of(kCrumbs));                        // optional
```

The foundation template does this behind `-DAPP_PANEL=1` (`QUICKSTART.md` §6). The option must be a build flag:
PlatformIO's dependency finder sees build flags, not `board_config.h`.

## Headers

| Header | Contents |
|---|---|
| `panel/panel.h` | all of the below |
| `panel/tokens.h` | geometry `kW 128`, `kH 64`, `kTitleH 9`, `kBodyY 11`, `kRowH 13`, `kRows 4`, `kInset 10`, `kIconShift 11`, `kValueRightX 123`, `kHintY 55`, `kGlyphX 4`, `kGlyphY 17`, `kMomentTextX 31`; motion `kGlideMs 80`, `kSlideMs 160`, `kUpMs 200`, `kFadeMs 250`, marquee 1000 ms hold / 30 px/s / 800 ms end hold, `kNoticeMs 2000` |
| `panel/kit.h` | `panel::kit::` drawing parts: text (fonts, upper-casing, `fit_text` with "...", `wrap_text`, `marquee_offset`), primitives, `header` (crumb, position, right text, icons), `keychip`, `hints`, `moment`, `status_line`, `row` (Action, Submenu, Toggle, Value, Info, Status), `selection`, `toggle_box`, `progress`, `steps`, `vu`, `scale`, `battery_glyph`, `day_boxes`, `button`, `popup`, `digits` (XL, M), `time_editor_digits`; the tokens are re-exported as `panel::kit::k*` |
| `panel/fonts.h` | `kFontUi` (6×10), `kFontCaps` (5×7), `kFontTiny` (4×6): U8g2 arrays on a board, tags in host tests |
| `panel/art.h` | `panel::art::` 7×7 icons (`alarm`, `bulb`, `bolt`, `check`, `cross`, `gear`, `selftest`, `speaker`, `star`, `warn`, `wifi`, `battery_low`), arrows, 21×21 moment glyphs (`check_x3`, `cross_x3`, `warn_x3`), `battery_low_x3`, `battery_gauge[4]`, `kDigitsXl[11]`, `kDigitsM[11]` |
| `panel/menu_style.h` | `kMenuStyle`, `kMotion`, `menu_draw`, `MenuIcon`, `Crumb`, `set_menu_icons`, `set_crumbs`, `menu_crumb`, `menu_full_editor` |
| `panel/notice_screen.h` | `NoticeScreen`, `notice_screen()`, `show_notice(l1, l2)` |
| `panel/confirm_screen.h` | `ConfirmScreen(name, title, question, on_yes, posted_id = 0, detail = "Cannot be undone")`, `confirm_screen()`, `show_confirm(question, on_yes, posted_id = 0, detail)` |
| `panel/time_edit.h` | `TimeEdit`, the time and date field model (wraps, clamps the day) |
| `panel/time_edit_screen.h` | `TimeEditScreen`, `time_edit_screen()`, `TimeEditConfig{use_24h, on_save}`, `set_time_edit_config` |
| `panel/ssd1306_esp32.h` | `Ssd1306Esp32(Ssd1306Config)`, `ssd1306_register_selftests()`, `ssd1306_register_debug_cli()`; implemented on ESP32 Arduino only |

## Menu style

- Title bar (inverted, 9 px): `CRUMB ▸ TITLE` on the left (the crumb only when it fits), `NN/NN` (position among
  the selectable rows) on the right.
- Rows 13 px from y 11, 4 visible. A 1 px frame and ▶ mark the selection and glide 80 ms OutQuart between rows.
- Labels at x 10 (x 21 with a row icon). Values right-aligned at x 123, in 6×10 when ≤ 48 px, else in 5×7; Info
  values over 60 px are cut with "..." or, when selected, scroll (marquee).
- Toggle rows and Actions whose text is `On`/`Off` draw a toggle box; Submenu and Screen rows draw `›`; an Info
  row with an empty label is the `[ STATUS ]` line.
- A Range row 0..99 with no text format edits full-screen (M digits and a scale); other values edit inline,
  framed.

| Table | Case | Result |
|---|---|---|
| icons | none, or a row of another menu | no icon, label at x 10 |
| icons | a row of the named menu whose id is in the table | icon at x 10, row top + 3; label at x 21 |
| icons | an id not in the table, or `icon == nullptr` | no icon on that row; other rows unaffected |
| crumbs | parent title matches an entry (whole word, case-insensitive) | `CRUMB ▸ TITLE`, when it fits before the position |
| crumbs | no table, no match | no crumb |

Tables are kept by pointer and must be static.

## Generic screens

| Screen | Keys | Behaviour |
|---|---|---|
| Notice | any key, or 2 s | a card with a headline and a caps detail rises (SlideUp) and pops itself; a timer line shrinks over the 2 s; the closing key does nothing else |
| Confirm | Up = No, Down = Yes (Press, Repeat); Select Click; Back Click | No highlighted on entry; Select on Yes posts `Ui/MenuSelected(posted_id)` if non-zero, pops, then calls `on_yes`; Select on No or Back pops with no change |
| Time editor | Up/Down change the field; Select moves on and saves on the last field; Back Click cancels, Back Long goes home | hh:mm in XL digits, then year, month, day in M digits with the whole date below; "SAVED" for 600 ms (keys wait), then pops. It edits its own copy, so a sync meanwhile never moves the fields. `on_save` nullptr = `clock::set(clock::utc_from_local(...), ClockSource::Manual)`, seconds 0 |

## SSD1306 driver (ESP32)

`Ssd1306Config{sda, scl, addr, bus_hz, task_core, task_prio, stack, on_flush_done}`.

- U8g2 full buffer over hardware I2C. `begin()` starts Wire on the given pins, probes the address, inits the panel
  (~300 ms: U8g2's fixed reset delays), clears it, and starts a static panel task (`stack` ≤
  `PANEL_SSD1306_STACK_MAX`, default 3072).
- `flush()` only queues the dirty page range; the task sends it (~27 ms for a full frame at 700 kHz) and then calls
  `on_flush_done` (e.g. to wake the main loop). `busy()` is true while any command is queued, so power waits for it
  before sleeping. Power save and contrast go through the same task.
- Text is measured as the sum of glyph advances (the design's measure). `set_origin` is supported (real slides).
- `ssd1306_register_selftests()`: `oled` (ACK at begin), `oled-pattern` (checkerboard, inverted each second,
  interactive). `ssd1306_register_debug_cli()`: `shot` (the buffer as hex), `lat` (key → flush latency); its
  ~450 B of probe state links only when called.

## Power contract

Pure drawing has none: no state, no timers, no wake sources. The SSD1306 driver follows `display`'s power contract
(`spec/modules/display.md`): off in Off/Sleep through `set_power`, ~10–20 mA lit, ~10 µA in power save.

## Guarantees

- **G1:** the same pixels and timings as REMtrak's own code before the move, for every screen state in REMtrak's
  render suite.
- **G2:** no product names, ids or settings inside the library.
- **G3:** no heap after init, no blocking, drawing through `Gfx` only.
- **G4:** a project that includes no `<panel/...>` header links none of it.

## Budget

Library state: ~60 B of RAM (table pointers, the time-edit config, the driver's config copy and hooks); the
driver's task stack, TCB, queue and U8g2 frame buffer are static (~4.2 KB, the same as a product's own driver).
Nothing is allocated after init.

## Acceptance

- [x] REMtrak's 70 rendered screen states are pixel-identical before and after the move (010 SC-002, `tools/render_screens.py --against`).
- [x] REMtrak grows by ≤ 2 KB flash and ≤ 256 B RAM (010 SC-004: +652 B, +80 B), and minimum free heap is steady over a 15 min menu soak.
- [x] The template without the option builds to the same size on 0.3.2 and 0.4.0 (010 SC-005: byte for byte).
- [x] Every existing foundation suite passes unchanged; the library adds `test_core0_panel_tokens`, `_kit`, `_menu`, `_screens` (010 SC-006).
- [x] The template with the option builds and shows the sample menu on an ESP32 + SSD1306, gliding and sliding as REMtrak does, and the display follows the power states (010 HW-003).
