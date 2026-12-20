# ZDX CORE-0 Quick Start

How to get the foundation spec, the header skeleton, and the Spec Kit preset into a PlatformIO project you work on with the Claude Code extension.

## "Can I just drop the plan into chat?"

You can, but the context only lasts for that session. Put the files **in the repo** instead and point Claude Code at them with a `CLAUDE.md`. Claude Code reads `CLAUDE.md` at the start of every session, so every conversation already knows the rules, the spec location, and the folder layout. Spec Kit then turns each feature into a spec, a plan, and tasks that also live in the repo.

## Prerequisites (one time)

- VS Code with the **PlatformIO IDE** and **Claude Code** extensions
- git
- Python 3.11+ and [uv](https://docs.astral.sh/uv/) (for Spec Kit)
- Spec Kit CLI:
  ```bash
  uv tool install specify-cli
  ```

## 1. Create the PlatformIO project

Create the project in PlatformIO Home → **New Project**: pick your board, use the Arduino framework, and open the folder in VS Code. Alternatively, start from `templates/platformio.ini`.

## 2. Add the foundation

Add this repo as a submodule, pinned to a release:

```bash
git submodule add https://github.com/justinzing7/zdx-core0 zdx-core0
git -C zdx-core0 checkout v0.3.0
git add zdx-core0 && git commit -m "Add ZDX CORE-0 0.3.0"
```

A fresh clone of the product then needs `git clone --recurse-submodules`, or `git submodule update --init` afterwards.
The foundation library is used from `zdx-core0/lib/` (`lib_extra_dirs`) and the spec is read at `zdx-core0/spec/`.

Then copy the starting files from `zdx-core0/templates/`:

| Copy from (zdx-core0/) | To (your project/) |
|---|---|
| `templates/include/board_config.h` | `include/board_config.h` |
| `templates/src/main.cpp` | `src/main.cpp` (replace the default) |
| `templates/tools/` | `tools/` |
| `templates/CLAUDE.md` | `CLAUDE.md` |
| `templates/platformio.ini` | merge the `[env]` section and the envs you need |

From the project root:

```bash
mkdir -p include src tools
cp zdx-core0/templates/include/board_config.h include/ && cp zdx-core0/templates/src/main.cpp src/
cp -r zdx-core0/templates/tools/* tools/ && cp zdx-core0/templates/CLAUDE.md .
```

To take a newer release later: `git -C zdx-core0 fetch --tags && git -C zdx-core0 checkout v<x.y.z>`, read its
`CHANGELOG.md` entry, then commit the submodule change.

## 3. Add Spec Kit + the CORE-0 preset

In the project root terminal:

```bash
git init                      # if not already a repo (Spec Kit uses feature branches)
specify init --here --force --integration claude
specify preset add --dev ~/zingcore/zdx-core0/speckit-preset/zdx-core0
specify preset list           # should show "ZDX CORE-0 Embedded Foundation — enabled"
```

This adds `.specify/` (templates, scripts, memory) and `.claude/skills/speckit-*`. Those skills are what the `/speckit-…` commands invoke in Claude Code.

## 4. Drive it from Claude Code

Open the Claude Code panel in VS Code and run these one at a time, reviewing the output between steps.

```text
/speckit-constitution Project: <product name>. MCU/board: <e.g. FireBeetle 2 ESP32-E>.
  Profile: RTOS. Power: 1S LiPo. Owner: <you>. Foundation version 0.3.0.

/speckit-specify <what the feature does for the user — no tech details>

/speckit-plan PlatformIO + Arduino on <board>. Follow zdx-core0/spec. <libraries you want,
  e.g. U8g2 for the SSD1306, ESP32 I2S driver for MAX98357A + SPH0655>

/speckit-tasks
/speckit-implement
/speckit-converge            # repeat implement → converge until "Converged"
```

Optional quality gates: `/speckit-clarify` before plan, `/speckit-analyze` after tasks, `/speckit-checklist`.

## 5. First feature for any new product: foundation bring-up

The services are implemented (0.2.0), so a new product's first feature brings them up on its own board: the drivers
and the MCU port, plus the product's screens and settings. For example:

```text
/speckit-specify Bring up the ZDX CORE-0 foundation on this board: boot banner over serial,
  splash screen, three-button navigation of a settings menu that persists across reboot,
  key-click sounds, status LED, battery readout, and dim/idle/sleep with wake on button.
```

The native port comes from the submodule's test kit. An ESP32 product can start from the pilot's
`src/port/port_esp32.cpp`; ports for other MCUs are written per product (see `spec/modules/core.md` "Port").

## 6. Start with the panel look (optional)

`core0-panel` (in `lib/core0_panel`) is a ready-made look for **128×64 monochrome displays**: the menu style (title
bar, 13 px rows, gliding selection, toggles, value editors), the transitions, three type roles, a set of icons and
digits, a notice card, a confirm screen, a time and date editor, and an ESP32 SSD1306 driver. A project that never
includes a `<panel/...>` header links none of it.

**Turn it on.** In `platformio.ini`, uncomment the two marked lines:

```ini
    -DAPP_PANEL=1          ; in [env] build_flags
lib_deps = core0-panel, olikraus/U8g2@^2.35.19   ; in [env:esp32]
```

It must be a build flag, not a `board_config.h` define: PlatformIO's dependency finder sees only build flags. Set
`PIN_I2C_SDA`, `PIN_I2C_SCL`, `OLED_I2C_ADDR` and `OLED_I2C_HZ` in `board_config.h`. The template's `src/main.cpp`
then shows a sample two-level menu (a toggle, a value, a notice, a confirm). An ESP32 build also needs the MCU port
(§5).

**The two boot calls** (after the modules are registered, before `sys::begin()`):

```cpp
#include <panel/panel.h>
ui::set_menu_style(&panel::kMenuStyle);  // every MenuScreen draws in the panel look
ui::set_motion(panel::kMotion);          // slides 160 ms, rise 200 ms, fade 250 ms
```

**Icons and crumbs** (optional, static tables, set at boot):

```cpp
static const panel::MenuIcon kMainIcons[] = {{10, &panel::art::gear}, {11, &panel::art::star}};  // by MenuItem id
panel::set_menu_icons(&kMainMenu, kMainIcons, count_of(kMainIcons));  // icons on that menu's rows only
static const panel::Crumb kCrumbs[] = {{"SETTINGS", "SET"}};          // shows "SET > TITLE" in submenus
panel::set_crumbs(kCrumbs, count_of(kCrumbs));
```

**Screens:**

```cpp
panel::show_notice("Saved", "Back in 2 s");          // closes after 2 s or on any key
panel::show_confirm("Erase all?", on_erase);         // No is the default; on_erase runs after Yes
static panel::ConfirmScreen s_reset("confirm_reset", "RESET", "Factory reset?", do_reset);  // as a menu row's screen
panel::set_time_edit_config(panel::TimeEditConfig{use_24h, nullptr});  // nullptr save = clock::set(..., Manual)
static panel::TimeEditScreen s_time;                 // menu_screen(30, "Set time", s_time)
```

A Range row 0..99 with no text format opens the full-screen value editor (big digits and a scale) on its own.
For your own drawing, `panel::kit::` has the parts (header, rows, hints, moment, buttons, digits) and
`panel::art::` the icons; new 1-bit art goes through `templates/tools/img2c.py --invert`.

**SSD1306 on ESP32:**

```cpp
static const panel::Ssd1306Config kOled = {PIN_I2C_SDA, PIN_I2C_SCL, OLED_I2C_ADDR, OLED_I2C_HZ,
                                           1, 2, 3072,   // panel task: core, priority, stack bytes
                                           nullptr};     // on_flush_done, e.g. a loop wake-up
static panel::Ssd1306Esp32 g_panel(kOled);
display::attach(g_panel);
panel::ssd1306_register_selftests();     // `oled`, `oled-pattern`
// panel::ssd1306_register_debug_cli();  // debug builds: `shot`, `lat`
```

The contract, sizes and acceptance criteria are in `spec/modules/panel.md`.

## Without Spec Kit

`CLAUDE.md` plus `zdx-core0/spec/` is enough for ordinary chat. For example: *"Add a gesture per zdx-core0/spec/modules/input.md, with native tests for each acceptance criterion."* Spec Kit adds the durable spec, plan, and tasks per feature, and the constitution gate.

## Checking the setup

```bash
specify preset resolve plan-template   # shows the CORE-0 sections appended
pio run -e esp32                       # compiles and links once board drivers and the port exist
pio test -e native                     # product host tests, with the foundation test kit
```
