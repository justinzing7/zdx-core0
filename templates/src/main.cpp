// ============================================================================
//  <PRODUCT NAME> firmware — built on ZDX CORE-0
//  Template: copy to src/main.cpp and fill in the <...> markers.
// ============================================================================
#include <core0/core0.h>

#if !defined(CORE0_NATIVE)
#  include <Arduino.h>
#endif

#if APP_PANEL  // the panel look (platformio.ini: -DAPP_PANEL=1 and the lib_deps line; zdx-core0/QUICKSTART.md)
#  include <panel/panel.h>
#endif

using namespace core0;

C0_DEFINE_BUILD_INFO("ZINGCORE <PRODUCT>", "<MODEL>");

// ---- Settings ---------------------------------------------------------------
// One POD struct. Bump the version when the layout changes and add a migrate fn.
struct AppSettings {
  int16_t volume;      // 0..10
  int16_t brightness;  // 0..10
  int16_t sleep_min;   // auto-sleep minutes
  int16_t sounds_on;   // 0/1
};
static void settings_defaults(AppSettings& s) {
  s.volume = 6; s.brightness = 8; s.sleep_min = 2; s.sounds_on = 1;
}
static Settings<AppSettings, 1> g_settings(settings_defaults);
static void on_setting_changed(int16_t) { g_settings.changed(); }

// ---- Screens ----------------------------------------------------------------
// Project screens live in src/app/screens/*.h; one static instance each.
// #include "app/screens/home_screen.h"
// static HomeScreen s_home;

// Settings menu: data-driven, lives in flash.
static const MenuItem kSettingsItems[] = {
  menu_range(1, "Volume",     &g_settings.value.volume,     0, 10, 1, on_setting_changed),
  menu_range(2, "Brightness", &g_settings.value.brightness, 0, 10, 1, on_setting_changed),
  menu_range(3, "Auto sleep", &g_settings.value.sleep_min,  1, 30, 1, on_setting_changed),
  menu_toggle(4, "Sounds",    &g_settings.value.sounds_on,  on_setting_changed),
  menu_back(),
};
static const Menu kSettingsMenu = {"SETTINGS", kSettingsItems, count_of(kSettingsItems)};
static MenuScreen s_settings(kSettingsMenu);

#if APP_PANEL
// ---- Panel look: a sample two-level menu -------------------------------------
// The look is set at boot (setup()); every MenuScreen then draws as a panel menu. Icons and crumbs are optional.
static int16_t s_light = 1;  // a toggle
static int16_t s_level = 5;  // a value: Range 0..99 with no text format edits full-screen (big digits + scale)
static void on_reset() {     // runs after the confirm closes, so it can show a notice
  s_level = 5;
  panel::show_notice("Reset", "Level back to 5");
}
static void action_notice() { panel::show_notice("Hello", "From the panel look"); }
static void action_confirm() { panel::show_confirm("Reset the level?", on_reset); }

static const MenuItem kDemoItems[] = {
  menu_toggle(20, "Light", &s_light),
  menu_range(21, "Level", &s_level, 0, 10, 1),
  menu_action(22, "Show a notice", action_notice),
  menu_action(23, "Reset level", action_confirm),
  menu_back(),
};
static const Menu kDemoMenu = {"DEMO", kDemoItems, count_of(kDemoItems)};

static const MenuItem kMainItems[] = {
  menu_submenu(10, "Settings", kSettingsMenu),
  menu_submenu(11, "Demo", kDemoMenu),
};
static const Menu kMainMenu = {"MENU", kMainItems, count_of(kMainItems)};
static MenuScreen s_main(kMainMenu);

// Row icons for the main menu (by MenuItem id) and short crumbs for parent titles ("SET > TITLE").
static const panel::MenuIcon kMainIcons[] = {{10, &panel::art::gear}, {11, &panel::art::star}};
static const panel::Crumb kCrumbs[] = {{"SETTINGS", "SET"}, {"DEMO", "DEMO"}};

#  if defined(ARDUINO_ARCH_ESP32)
// SSD1306 128x64 on I2C (board_config.h). Panel task on core 1, prio 2, 3 KB stack.
static const panel::Ssd1306Config kOled = {PIN_I2C_SDA, PIN_I2C_SCL, OLED_I2C_ADDR, OLED_I2C_HZ, 1, 2, 3072, nullptr};
static panel::Ssd1306Esp32 g_panel(kOled);
#  endif
#endif  // APP_PANEL

// static const SplashConfig kSplash = {&kBootAnim, nullptr, "ZINGCORE", 1200, 5000, &s_home};
// static SplashScreen s_splash(kSplash);

// ---- Drivers (project-specific, src/drivers/) --------------------------------
// static Ssd1306Panel   g_panel;     // implements core0::Panel
// static I2sAudioOut    g_audio_out; // implements core0::AudioOut

// ---- Boot ---------------------------------------------------------------------
void setup() {
  fault::init();                       // 1. always first: reset reason, safe mode

  // 2. register modules — order = init/tick order (suspend runs in reverse)
  sys::register_module(&power::kModule);
  sys::register_module(&input::kModule);
  sys::register_module(&battery::kModule);
  sys::register_module(&settings::kModule);
  sys::register_module(&clock::kModule);
  sys::register_module(&audio::kModule);
  sys::register_module(&feedback::kModule);
  sys::register_module(&display::kModule);
  sys::register_module(&ui::kModule);
  sys::register_module(&cli::kModule);
  // sys::register_module(&app::kModule);   // device features last

  // 3. bind configuration (board_config.h supplies pins/curves)
  g_settings.bind();
  // input::configure(kBoardKeys, count_of(kBoardKeys));
  // battery::configure(kBoardBattery);
  // display::attach(g_panel);
#if APP_PANEL
  ui::set_menu_style(&panel::kMenuStyle);  // the panel look for every menu
  ui::set_motion(panel::kMotion);          // and its transitions
  panel::set_menu_icons(&kMainMenu, kMainIcons, count_of(kMainIcons));
  panel::set_crumbs(kCrumbs, count_of(kCrumbs));
#  if defined(ARDUINO_ARCH_ESP32)
  display::attach(g_panel);
  panel::ssd1306_register_selftests();  // `oled`, `oled-pattern`
#  endif
#endif
  // audio::attach_out(g_audio_out);

  // 4. bring everything up, then show the first screen
  sys::begin();
  // if (selftest::requested_at_boot()) selftest::run_all(); else ui::home(s_splash);
#if APP_PANEL
  ui::home(s_main);      // the sample menu
#else
  ui::home(s_settings);  // placeholder until the home screen exists
#endif
}

void loop() {
  sys::run_once();   // never add delay() here
}
