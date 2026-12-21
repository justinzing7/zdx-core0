// ssd1306_esp32.h — SSD1306 128x64 OLED over I2C (U8g2 full buffer) as core0::Panel + Gfx, for ESP32 Arduino.
// Moved from REMtrak (004/007 Ssd1306Panel) in 010; pins, speed and the task come from Ssd1306Config.
//
// Timing: a full frame is ~27 ms of I2C at 700 kHz, so flushes run in a dedicated panel task (static); flush()
// only queues the dirty page range and busy() reports progress. All I2C traffic (flush, contrast, power save) goes
// through that task, and `on_flush_done` runs after each command (e.g. to wake the main loop).
// Power: ~10-20 mA lit (content dependent), ~10 uA in power save.
// Text is measured as the sum of glyph advances (the design's measure). Needs U8g2 in the product's lib_deps.
// The implementation compiles on ESP32 Arduino only; on other targets this header only declares.
#pragma once
#include <core0/core0.h>

namespace panel {

struct Ssd1306Config {
  uint8_t  sda, scl;           // I2C pins (the driver starts Wire itself)
  uint8_t  addr;               // 7-bit address, usually 0x3C
  uint32_t bus_hz;             // e.g. 700000
  uint8_t  task_core;          // panel task: core, priority, stack bytes (at most kSsd1306StackMax)
  uint8_t  task_prio;
  uint32_t stack;
  void (*on_flush_done)();     // called from the panel task after each command; nullptr = none
};

#ifndef PANEL_SSD1306_STACK_MAX
#define PANEL_SSD1306_STACK_MAX 3072
#endif
const uint32_t kSsd1306StackMax = PANEL_SSD1306_STACK_MAX;  // the static stack's size

class Ssd1306Esp32 : public core0::Panel, public core0::Gfx {
 public:
  explicit Ssd1306Esp32(const Ssd1306Config& cfg) : cfg_(cfg) {}

  // Panel
  core0::Status    begin() override;
  core0::PanelCaps caps() const override;
  core0::Gfx&      gfx() override { return *this; }
  core0::Status    flush(const core0::Rect* dirty, bool full) override;
  bool             busy() override;
  void             set_power(bool on) override;
  void             set_brightness(uint8_t level) override;

  // Gfx
  int16_t width() const override { return 128; }
  int16_t height() const override { return 64; }
  void    clear(core0::Color c) override;
  void    pixel(int16_t x, int16_t y, core0::Color c) override;
  void    line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, core0::Color c) override;
  void    rect(const core0::Rect& r, core0::Color c, bool filled) override;
  void    round_rect(const core0::Rect& r, uint8_t radius, core0::Color c, bool filled) override;
  void    circle(int16_t cx, int16_t cy, int16_t r, core0::Color c, bool filled) override;
  void    bitmap(int16_t x, int16_t y, const core0::Bitmap& bm, core0::Color c) override;
  void    set_font(core0::FontRef font) override;  // nullptr = panel::kFontUi
  int16_t text(int16_t x, int16_t y, const char* s, core0::Color c, core0::Align a) override;
  int16_t text_width(const char* s) override;
  int16_t font_height() override;
  void    set_clip(const core0::Rect* r) override;
  void*   native() override;
  bool    set_origin(int16_t dx, int16_t dy) override;  // real slides

  bool     present() const { return present_; }  // ACKed during begin()
  uint32_t task_stack_free() const;              // bytes, high-water mark of the panel task

 private:
  Ssd1306Config cfg_;
  bool    present_ = false;
  int16_t ox_ = 0, oy_ = 0;  // set_origin offset
};

// Registers `oled` (ACK at begin) and `oled-pattern` (checkerboard, then inverted, each second).
void ssd1306_register_selftests();

// Debug builds: registers `shot` (the panel buffer as hex) and `lat` (key -> flush latency probe). Its probe state
// (~420 B) links only into builds that call this.
void ssd1306_register_debug_cli();

namespace detail {
// The latency probe's hooks (ssd1306_esp32_debug.cpp sets them): on flush() queueing a frame, and in the panel
// task when that frame is on the glass.
extern void (*g_ssd1306_probe_flush)();
extern void (*g_ssd1306_probe_done)();
}  // namespace detail

}  // namespace panel
