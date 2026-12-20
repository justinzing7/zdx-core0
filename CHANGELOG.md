# Changelog

Versions follow `CORE0_VERSION_*` in `lib/core0/src/core0/config.h`. While the major version is 0, a minor release may
change an API, and its notes say what a product must change.

## 0.4.0 (2026-12-20)

Built from the pilot product's features 007 (UI design pass) and 011 (Lights): its menu look moved into the
foundation as an optional library. The record is in that repo's `specs/010-panel-ui-library/upstream-notes.md`.

### Added
- **`core0-panel`** (`lib/core0_panel`, namespace `panel`, headers `<panel/...>`): the B Mk1 "Panel" look for
  128×64 monochrome displays (`spec/modules/panel.md`). Linked only when a `<panel/...>` header is included.
  - `tokens.h` (design numbers), `kit.h` (drawing parts), `fonts.h` (6×10, 5×7, 4×6), `art.h` (7×7 icons, 21×21
    moment glyphs, XL and M digits, with their source PNGs).
  - `menu_style.h`: `kMenuStyle` and `kMotion` for `ui::set_menu_style` / `ui::set_motion`; row icons and crumbs
    from product tables (`set_menu_icons`, `set_crumbs`).
  - Screens: notice (`show_notice`), confirm (`ConfirmScreen`, `show_confirm`), time and date editor
    (`TimeEditScreen`, `TimeEditConfig`).
  - `Ssd1306Esp32(Ssd1306Config)`: the SSD1306 128×64 I2C driver (U8g2, a static flush task), with `oled` /
    `oled-pattern` self-tests and debug `shot` / `lat` commands. ESP32 Arduino only.
  - `lib/core0_panel/README.md` "Artwork": sizes, conversion, the tokens.
  - Tests: `test_core0_panel_tokens`, `_kit`, `_menu`, `_screens` (40).
- Templates: the panel option (`-DAPP_PANEL=1` and a `lib_deps` line in `platformio.ini`; a sample two-level menu in
  `src/main.cpp`). `QUICKSTART.md` §6 "Start with the panel look".

### Changed
- Nothing in `core0`. A product without the option builds to the same size as on 0.3.2.

### What a product must do
- Nothing. To adopt the look, see `QUICKSTART.md` §6. A board build that includes `<panel/...>` needs U8g2 in
  `lib_deps`.

## 0.3.2 (2026-12-17)

Built for the pilot product's feature 008 (wake song: the first real user of the stream tier). The record is in that
repo's `specs/008-wake-song/upstream-notes.md`.

### Fixed
- `audio::stream()`: the ring is filled from the source before the output starts. The driver's first read found
  the ring empty and was counted as an underrun (pilot board: one per stream start).
- `audio::drain()`: an underrun is counted only while the stream is live on the output. A driver read during a stop
  or a Media pause (the driver's task still running) was counted (pilot board: up to one per stop).
- Neither was audible (silence at the start and after the end), but the count broke the "10-minute stream, zero
  underruns" acceptance item.

### Changed
- Tests: `MockAudioOut::drain_in_stop` (test kit) reads the ring dry inside `stream_stop()`, as a driver task can;
  two tests in `test_core0_audio_arbitration`.

### What a product must do
- Nothing. A `SampleSource::read()` is now also called from `audio::stream()` (up to the ring size), not only from
  `tick()`: both run in the loop.

## 0.3.1 (2026-12-12)

Built for the pilot product's feature 007 (motion, US4).

### Added
- `ui.h`: `ui::transition()` (the running transition's kind, `None` when idle) and `ui::transition_elapsed(now)`
  (its age in ms, 0 when idle), for a product's CLI view and its flow tests.
- Tests: `test_core0_ui_motion` covers both.

### What a product must do
- Nothing.

## 0.3.0 (2026-12-11)

Built for the pilot product's feature 007 (UI design pass). The full record is in that repo's
`specs/007-ui-design-pass/upstream-notes.md`.

### Fixed
- `MenuScreen`: a menu whose first row is an Info line (a status) opened with the highlight drawn on that row, and Up
  from the first real item went to the bottom. The highlight now starts on the selected row.

### Changed
- `MenuScreen`: Up/Down wrap at both ends on every menu (0.2.0 wrapped only when the list was longer than the
  screen). A key during a highlight glide continues from the current position.
- `ui`: transitions are real slides when the `Gfx` supports `set_origin` (else the 0.2.0 wipe). `SlideUp` is now
  vertical, and `Fade` is a dithered fade through black (both were wipes). A key ends a running transition before
  it is dispatched.
- `Ease` moved from `anim.h` to `ui.h` (`anim.h` includes `ui.h`, so includes keep working).

### Added
- `ui.h`: `TransitionSpec`, `MotionSpec`, `ui::set_motion()`, `ui::motion()`, `ui::set_reduced_motion()`,
  `ui::reduced_motion()`, `ui::transition_running()`, `ui::screen_at()`.
- `ui.h`: `MenuView`, `MenuStyle`, `ui::set_menu_style()`, `ui::menu_style()`, and the style helpers
  `menu_item_visible`, `menu_item_selectable`, `menu_value_text`, `menu_nth_visible`.
- `anim.h`: `Ease::OutQuart`.
- `display.h`: `Gfx::set_origin(dx, dy)`, optional (the default returns false).
- Test kit: `MockGfx::set_origin` (and `origin_supported` to test the fallback).
- Tests: the `test_core0_ui_menu` and `test_core0_ui_motion` suites.

### What a product must do
- Nothing to compile. Behaviour changes: menus wrap on short lists, and the highlight never sits on an Info row.
  A product that relied on Up stopping at the top of a short menu sees it wrap now.
- For real slides, implement `Gfx::set_origin` in the display adapter. For the product's own menu look, register a
  `MenuStyle`. For the product's timings, call `ui::set_motion()`.

## 0.2.0 (2026-11-15)

Built for the pilot product's feature 002 (clock face and Wi-Fi time sync). The full record is in that repo's
`specs/002-clock-face/upstream-notes.md`.

### Added
- The net service, `lib/core0/src/core0/net.cpp` (`CORE0_FEAT_NET`):
  - reference-counted radio users with per-user connect timeouts;
  - `StateChanged` events, a Sleep veto while held, and the CLI `net` view.
- `net.h`:
  - `NetDriver::describe()` (optional, default empty);
  - `net::users()`, `net::state_name()`, `net::kAllUsers`.
- `config.h`: `CORE0_NET_MAX_USERS` (default 2).
- `cli.h`: `cli::read_secret()`, a console line echoed as `*` and wiped after use.
- `settings.h`: `Binding::redact_from` and the matching optional `Settings<>` constructor argument. `set dump` prints
  bytes from that offset as `**`.
- `clock.h`: `local_from_utc()` and `utc_from_local()`.
- Test kit:
  - `mock_net.h`;
  - `CORE0_NATIVE_NVM_SIZE` for the native port (default 256);
  - `reset_net()` in `reset_all()` when `CORE0_FEAT_NET` is on.
- Tests: the `test_core0_net` suite, plus new cases in the cli, settings_slots and clock_math suites.

### What a product must do
- Nothing, unless it wants the new features. A `Binding` written with brace-init gets `redact_from = 0`, which
  changes nothing.
- To use the radio: set `CORE0_FEAT_NET 1` in `board_config.h`, implement a `NetDriver`, call `net::attach()`, and
  register `net::kModule`. The driver's `state()` must be cheap, and it must reach `Off` after `disconnect()`.

### Behaviour to know
- The CLI no longer prints its `> ` prompt after a command that has started `read_secret()`.
- `cli::add()` logs `E cli: table full (N): '<name>' not added` when `CORE0_MAX_CLI_COMMANDS` is reached.
- Self-test: a `Skip` result (hardware not fitted, nothing configured) no longer fails the run. The summary reads
  `SELFTEST PASS 1/2 (1 skipped)`. Lines with no skips are unchanged.
- The settings spec now allows secrets in the settings struct when it uses `redact_from`.

## 0.1.0 (2026-11-14)

First release with working services. Built and validated in the pilot product, zingcore_remtrak feature 001 (FireBeetle
2 ESP32-E on carrier rev A, RTOS profile). The full record is in that repo's
`specs/001-foundation-bringup/upstream-notes.md` and `checklists/hardware.md`.

### Added
- The service implementations, 18 files in `lib/core0/src/core0/`: sys, bus, timers, log, fault, cli, power, input,
  display, ui, splash_screen, menu_screen, settings, audio, feedback, battery, clock, selftest.
- The host test kit, `lib/core0_testkit/`: the native port, `test_helpers.h` and generic mocks. Host builds only.
- 21 foundation suites in `test/native/` (192 tests), run with `pio test -e native_core0`.

### Changed headers (against the 0.1.0 skeleton)
- `fault.h`: `FaultRecord` keeps a copy of the crashing module's name (`module_name[12]`), and `note_module()` takes an
  optional name. The retained-record magic changed. Report `module_name`, not a lookup of `module_index`: safe mode
  registers a different module list.
- `config.h`: includes `<esp_attr.h>` on ESP32 (`CORE0_RETAINED` and `CORE0_ISR_ATTR` failed to compile without it).
- `anim.h`: `SplashScreen` reports its own deadline, so the loop cannot sleep past `min_ms` or `max_ms`.
- `selftest.h`, `timer.h`: comments only (the self-test step contract, `requested_at_boot()` timing, `stop()` frees the
  slot).

### Behaviour to know
- A timer-only wake from Sleep resumes every module and reports Idle. Display and LED stay off, and the device returns
  to sleep after the due timers run. `request(Active)` turns the screen on. A product `on_resume` that powers
  user-facing hardware must leave it off when the wake bits are only `kWakeRtc`.
- A person setting the time (`ClockSource::Manual` or `Host`) is never refused.
- Menus move Up/Down on `Press` and `Repeat`. Select and Back act on release.
- `power::set_wake_at()` only stores the time in this release.

### Validation
- Host: 192/192 foundation tests. Every `.cpp` compiles warning-free with `-std=gnu++11 -Wall -Wextra -pedantic` and
  only `-Ilib/core0/src`, for defaults, every optional feature off, and another board (superloop, encoder, 3 keys).
- Target: the pilot's full quickstart run, including key-to-screen 6.4 to 8.4 ms, key-to-click 12.4 to 13.9 ms, wake
  from Sleep 7.4 to 8.8 ms, three panics to safe mode, and a 60 min heap soak with no change.

### Not in this release
Planned with the first product that needs them: a per-screen opt-out of the wake-press swallow, a public
`hal::wake_loop()`, a battery divider hook that does not use Arduino calls, CLI subcommands for built-ins, an amp
keep-warm hook on `AudioOut`, `set_wake_at` as a sleep limit, and a power lock for battery samples during a background
wake.
