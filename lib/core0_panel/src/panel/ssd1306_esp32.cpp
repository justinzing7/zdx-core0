// ssd1306_esp32.cpp — see ssd1306_esp32.h.
#include "panel/ssd1306_esp32.h"

#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <atomic>
#include <stdio.h>
#include <string.h>

#include "panel/fonts.h"

namespace panel {
namespace detail {
void (*g_ssd1306_probe_flush)() = nullptr;
void (*g_ssd1306_probe_done)() = nullptr;
}  // namespace detail

namespace {
// Text width as the sum of glyph advances (the design's measure, design/b-mk1/tools/u8font.py). U8g2's
// GetStrWidth trims the last glyph to its ink, which puts right-aligned text 1 px right of the design.
int16_t advance_width(u8g2_t* u, const char* s) {
  int16_t w = 0;
  for (; *s; ++s) w = static_cast<int16_t>(w + u8g2_GetGlyphWidth(u, static_cast<uint8_t>(*s)));
  return w;
}

enum class Op : uint8_t { Flush, Power, Contrast };
struct Cmd {
  Op      op;
  uint8_t a, b;  // Flush: first/last page; Power: on; Contrast: level
};

const uint8_t kQueueLen = 4;

// No clock/data pins passed on purpose: given pins, U8g2's GPIO init does pinMode(OUTPUT) on
// SDA/SCL, detaching them from the I2C peripheral we already started (every init command then
// timed out: measured 1.3 s). Pins come from the config via our own Wire.begin() in begin().
U8G2_SSD1306_128X64_NONAME_F_HW_I2C g_u8g2(U8G2_R0, U8X8_PIN_NONE);

StaticTask_t  g_task_tcb;
StackType_t   g_task_stack[kSsd1306StackMax];
TaskHandle_t  g_task = nullptr;
StaticQueue_t g_queue_ctrl;
uint8_t       g_queue_buf[kQueueLen * sizeof(Cmd)];
QueueHandle_t g_queue = nullptr;
volatile bool g_busy = false;
bool          g_present = false;  // for the self-tests, which have no instance
std::atomic<uint8_t> g_queued(0);  // commands queued or running; light sleep must wait for 0
void (*g_on_done)() = nullptr;     // Ssd1306Config::on_flush_done

const uint8_t* g_font = static_cast<const uint8_t*>(kFontUi);

uint8_t draw_color(core0::Color c) {
  switch (c) {
    case core0::Color::Black: return 0;
    case core0::Color::Invert: return 2;
    default: return 1;
  }
}

void panel_task(void*) {
  Cmd c;
  for (;;) {
    if (xQueueReceive(g_queue, &c, portMAX_DELAY) != pdTRUE) continue;
    switch (c.op) {
      case Op::Flush:
        g_u8g2.updateDisplayArea(0, c.a, 16, static_cast<uint8_t>(c.b - c.a + 1));
        if (detail::g_ssd1306_probe_done) detail::g_ssd1306_probe_done();
        g_busy = false;
        break;
      case Op::Power: g_u8g2.setPowerSave(c.a ? 0 : 1); break;
      case Op::Contrast: g_u8g2.setContrast(c.a); break;
    }
    --g_queued;
    if (g_on_done) g_on_done();
  }
}

bool enqueue(const Cmd& c) {
  if (!g_queue) return false;
  ++g_queued;
  if (xQueueSend(g_queue, &c, 0) == pdTRUE) return true;
  --g_queued;
  return false;
}

}  // namespace

core0::Status Ssd1306Esp32::begin() {
  const uint32_t t0 = millis();
  g_on_done = cfg_.on_flush_done;
  Wire.begin(cfg_.sda, cfg_.scl, cfg_.bus_hz);
  Wire.beginTransmission(cfg_.addr);
  present_ = Wire.endTransmission() == 0;
  g_present = present_;
  const uint32_t t1 = millis();
  if (!present_) return core0::Status::IoError;
  g_u8g2.setI2CAddress(cfg_.addr * 2);
  g_u8g2.setBusClock(cfg_.bus_hz);
  // Not u8g2.begin(): its clearDisplay() clears tile by tile (hundreds of I2C transactions,
  // measured 1.3 s). initDisplay + one full-buffer clear does the same in ~35 ms.
  g_u8g2.initDisplay();
  const uint32_t t2 = millis();
  g_u8g2.setBitmapMode(1);  // transparent bitmaps
  g_u8g2.setFontMode(1);    // transparent glyph background
  g_u8g2.setFontPosBaseline();
  g_u8g2.setFont(g_font);
  g_u8g2.clearBuffer();
  g_u8g2.sendBuffer();  // ~33 ms once at init (init budget 50 ms)
  g_u8g2.setPowerSave(0);
  const uint32_t t3 = millis();
  (void)t0, (void)t1, (void)t2, (void)t3;  // only the log uses them; release builds compile it out
  C0_LOGI("disp", "ssd1306 probe %lu ms, init %lu ms, clear %lu ms",
          static_cast<unsigned long>(t1 - t0), static_cast<unsigned long>(t2 - t1), static_cast<unsigned long>(t3 - t2));
  g_queue = xQueueCreateStatic(kQueueLen, sizeof(Cmd), g_queue_buf, &g_queue_ctrl);
  const uint32_t stack = cfg_.stack && cfg_.stack <= kSsd1306StackMax ? cfg_.stack : kSsd1306StackMax;
  g_task = xTaskCreateStaticPinnedToCore(panel_task, "panel", stack, nullptr, cfg_.task_prio, g_task_stack,
                                         &g_task_tcb, cfg_.task_core);
  return g_task ? core0::Status::Ok : core0::Status::NoSpace;
}

core0::PanelCaps Ssd1306Esp32::caps() const {
  core0::PanelCaps c = {128, 64, core0::PanelKind::Oled, 1, 16, true, 0, true};
  return c;
}

core0::Status Ssd1306Esp32::flush(const core0::Rect* dirty, bool) {
  int16_t y0 = 0, y1 = 63;
  if (dirty) {
    y0 = dirty->y < 0 ? 0 : dirty->y;
    y1 = static_cast<int16_t>(dirty->y + dirty->h - 1);
    if (y1 > 63) y1 = 63;
    if (y1 < y0) return core0::Status::Ok;
  }
  Cmd c = {Op::Flush, static_cast<uint8_t>(y0 / 8), static_cast<uint8_t>(y1 / 8)};
  g_busy = true;
  if (!enqueue(c)) {
    g_busy = false;
    return core0::Status::Busy;
  }
  if (detail::g_ssd1306_probe_flush) detail::g_ssd1306_probe_flush();
  return core0::Status::Ok;
}

uint32_t Ssd1306Esp32::task_stack_free() const {
  return g_task ? uxTaskGetStackHighWaterMark(g_task) * sizeof(StackType_t) : 0;
}

bool Ssd1306Esp32::busy() { return g_busy || g_queued.load() != 0; }

void Ssd1306Esp32::set_power(bool on) {
  Cmd c = {Op::Power, static_cast<uint8_t>(on ? 1 : 0), 0};
  enqueue(c);
}

void Ssd1306Esp32::set_brightness(uint8_t level) {
  Cmd c = {Op::Contrast, level, 0};
  enqueue(c);
}

void Ssd1306Esp32::clear(core0::Color c) {
  g_u8g2.setDrawColor(draw_color(c));
  g_u8g2.drawBox(0, 0, 128, 64);
}

void Ssd1306Esp32::pixel(int16_t x, int16_t y, core0::Color c) {
  x = static_cast<int16_t>(x + ox_);
  y = static_cast<int16_t>(y + oy_);
  if (x < 0 || y < 0 || x > 127 || y > 63) return;
  g_u8g2.setDrawColor(draw_color(c));
  g_u8g2.drawPixel(x, y);
}

void Ssd1306Esp32::line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, core0::Color c) {
  x0 = static_cast<int16_t>(x0 + ox_); x1 = static_cast<int16_t>(x1 + ox_);
  y0 = static_cast<int16_t>(y0 + oy_); y1 = static_cast<int16_t>(y1 + oy_);
  g_u8g2.setDrawColor(draw_color(c));
  g_u8g2.drawLine(x0, y0, x1, y1);
}

void Ssd1306Esp32::rect(const core0::Rect& r_in, core0::Color c, bool filled) {
  const core0::Rect r = {static_cast<int16_t>(r_in.x + ox_), static_cast<int16_t>(r_in.y + oy_), r_in.w, r_in.h};
  if (r.w <= 0 || r.h <= 0) return;
  g_u8g2.setDrawColor(draw_color(c));
  if (filled) g_u8g2.drawBox(r.x, r.y, r.w, r.h);
  else g_u8g2.drawFrame(r.x, r.y, r.w, r.h);
}

void Ssd1306Esp32::round_rect(const core0::Rect& r_in, uint8_t radius, core0::Color c, bool filled) {
  const core0::Rect r = {static_cast<int16_t>(r_in.x + ox_), static_cast<int16_t>(r_in.y + oy_), r_in.w, r_in.h};
  if (r.w <= 0 || r.h <= 0) return;
  const int16_t max_r = (r.w < r.h ? r.w : r.h) / 2 - 1;
  if (max_r < 1) { rect(r_in, c, filled); return; }
  if (radius > max_r) radius = static_cast<uint8_t>(max_r);
  g_u8g2.setDrawColor(draw_color(c));
  if (filled) g_u8g2.drawRBox(r.x, r.y, r.w, r.h, radius);
  else g_u8g2.drawRFrame(r.x, r.y, r.w, r.h, radius);
}

void Ssd1306Esp32::circle(int16_t cx, int16_t cy, int16_t r, core0::Color c, bool filled) {
  cx = static_cast<int16_t>(cx + ox_);
  cy = static_cast<int16_t>(cy + oy_);
  g_u8g2.setDrawColor(draw_color(c));
  if (filled) g_u8g2.drawDisc(cx, cy, r);
  else g_u8g2.drawCircle(cx, cy, r);
}

void Ssd1306Esp32::bitmap(int16_t x, int16_t y, const core0::Bitmap& bm, core0::Color c) {
  x = static_cast<int16_t>(x + ox_);
  y = static_cast<int16_t>(y + oy_);
  g_u8g2.setDrawColor(draw_color(c));
  g_u8g2.drawBitmap(x, y, (bm.w + 7) / 8, bm.h, bm.data);  // MSB-first rows, as core0::Bitmap
}

void Ssd1306Esp32::set_font(core0::FontRef font) {
  g_font = font ? static_cast<const uint8_t*>(font) : static_cast<const uint8_t*>(kFontUi);  // nullptr = default UI font
  g_u8g2.setFont(g_font);
}

int16_t Ssd1306Esp32::text(int16_t x, int16_t y, const char* s, core0::Color c, core0::Align a) {
  const int16_t w = advance_width(g_u8g2.getU8g2(), s);
  if (a == core0::Align::Center) x = static_cast<int16_t>(x - w / 2);
  else if (a == core0::Align::Right) x = static_cast<int16_t>(x - w);
  g_u8g2.setDrawColor(draw_color(c));
  g_u8g2.drawStr(static_cast<int16_t>(x + ox_), static_cast<int16_t>(y + oy_), s);
  return w;
}

int16_t Ssd1306Esp32::text_width(const char* s) { return advance_width(g_u8g2.getU8g2(), s); }
int16_t Ssd1306Esp32::font_height() { return static_cast<int16_t>(g_u8g2.getMaxCharHeight()); }

void Ssd1306Esp32::set_clip(const core0::Rect* r) {
  if (!r) {
    g_u8g2.setMaxClipWindow();
    return;
  }
  const int16_t x0 = r->x < 0 ? 0 : r->x, y0 = r->y < 0 ? 0 : r->y;
  const int16_t x1 = r->x + r->w > 128 ? 128 : r->x + r->w, y1 = r->y + r->h > 64 ? 64 : r->y + r->h;
  if (x1 <= x0 || y1 <= y0) return;
  g_u8g2.setClipWindow(x0, y0, x1, y1);
}

bool Ssd1306Esp32::set_origin(int16_t dx, int16_t dy) {
  ox_ = dx;
  oy_ = dy;
  return true;
}

void* Ssd1306Esp32::native() { return &g_u8g2; }

namespace {

// ---- Self-tests (data-model §8) ----------------------------------------------------------------
const core0::ms_t kInvertMs = 1000;
const int16_t kCell = 8;
bool       g_inverted = false;
core0::ms_t g_inverted_at = 0;

// Takes over the whole frame through the display service's draw hook, not the panel buffer: the
// service keeps ownership of flushing, and any redraw it decides on still shows the pattern.
void draw_pattern(core0::Gfx& g, const core0::Rect&) {
  // The display service does not clear between frames: ui::draw does, and this replaces it.
  g.set_clip(nullptr);
  g.clear(core0::Color::Black);
  g.set_font(nullptr);
  const int16_t w = g.width(), h = g.height();
  for (int16_t y = 0; y < h; y = static_cast<int16_t>(y + kCell)) {
    for (int16_t x = 0; x < w; x = static_cast<int16_t>(x + kCell)) {
      const bool on = (((x + y) / kCell) & 1) != 0;
      if (on == g_inverted) continue;
      const core0::Rect cell = {x, y, kCell, kCell};
      g.rect(cell, core0::Color::White, true);
    }
  }
  const int16_t fh = g.font_height();
  const core0::Rect band = {0, static_cast<int16_t>(h - fh), w, fh};
  g.rect(band, core0::Color::Black, true);
  g.text(0, static_cast<int16_t>(h - 3), "OK? Up/Sel=Y Dn/Bk=N", core0::Color::White, core0::Align::Left);
}

core0::TestResult oled_step(core0::ms_t, const core0::Event&, char* msg, uint8_t n) {
  if (n == 0) return core0::TestResult::Fail;
  if (g_present) {
    msg[0] = 0;
    return core0::TestResult::Pass;
  }
  snprintf(msg, n, "no-ack");
  return core0::TestResult::Fail;
}

core0::TestResult oled_pattern_step(core0::ms_t now, const core0::Event&, char* msg, uint8_t n) {
  if (n == 0) {
    core0::display::set_draw_fn(core0::ui::draw);
    core0::display::invalidate_all();
    return core0::TestResult::Fail;
  }
  if (msg[0] == 0) {
    if (!g_present) {
      snprintf(msg, n, "no-ack");
      return core0::TestResult::Fail;
    }
    snprintf(msg, n, "Pattern OK?");
    g_inverted = false;
    g_inverted_at = now;
    core0::display::set_draw_fn(draw_pattern);
    core0::display::invalidate_all();
  } else if (core0::time_since(now, g_inverted_at) >= kInvertMs) {
    g_inverted = !g_inverted;
    g_inverted_at = now;
    core0::display::invalidate_all();
  }
  return core0::TestResult::Running;
}

const core0::SelfTest kOledTest = {"oled", false, oled_step};
const core0::SelfTest kOledPatternTest = {"oled-pattern", true, oled_pattern_step};

}  // namespace

void ssd1306_register_selftests() {
  core0::selftest::register_test(kOledTest);
  core0::selftest::register_test(kOledPatternTest);
}

}  // namespace panel

#endif  // ARDUINO_ARCH_ESP32
