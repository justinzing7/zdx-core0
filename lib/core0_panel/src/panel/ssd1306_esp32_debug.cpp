// ssd1306_esp32_debug.cpp — the SSD1306 driver's debug console commands (`shot`, `lat`) and the key -> flush
// latency probe behind `lat`. Linked only into builds that call ssd1306_register_debug_cli().
#include "panel/ssd1306_esp32.h"

#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <U8g2lib.h>
#include <stdio.h>
#include <string.h>

namespace panel {
namespace {

// ---- Latency probe (REMtrak 007 T070) -------------------------------------------------------------------------
// From a key event's dispatch to the next flush: `start` when flush() queues it (the SC-004 measure) and `done`
// when the panel task has put it on the glass. A key with no frame within kProbeMaxMs is counted as `none`.
const uint16_t kProbeMaxMs = 500;
const uint8_t  kProbeBins = 101;  // 0..99 ms, then >= 100
struct ProbeStats {
  uint32_t n;
  uint16_t max;
  uint16_t bins[kProbeBins];
};
ProbeStats            g_start = {}, g_done = {};
uint32_t              g_none = 0;
bool                  g_key_pending = false;
uint32_t              g_key_at = 0;
volatile bool         g_probe_armed = false;  // the queued flush carries a key; read in the panel task
volatile uint32_t     g_probe_key_at = 0;

void probe_add(ProbeStats& st, uint32_t ms) {
  ++st.n;
  if (ms > st.max) st.max = static_cast<uint16_t>(ms > 0xFFFF ? 0xFFFF : ms);
  ++st.bins[ms < kProbeBins - 1 ? ms : kProbeBins - 1];
}

uint16_t probe_pct(const ProbeStats& st, uint8_t pct) {
  if (!st.n) return 0;
  const uint32_t want = (st.n * pct + 99) / 100;
  uint32_t acc = 0;
  for (uint8_t i = 0; i < kProbeBins; ++i) {
    acc += st.bins[i];
    if (acc >= want) return i;
  }
  return kProbeBins - 1;
}

void probe_on_input(const core0::Event& e, void*) {
  const core0::InputCode c = static_cast<core0::InputCode>(e.code);
  if (c != core0::InputCode::Press && c != core0::InputCode::Click && c != core0::InputCode::Repeat) return;
  const uint32_t now = millis();
  if (g_key_pending && now - g_key_at > kProbeMaxMs) ++g_none;
  if (!g_key_pending || now - g_key_at > kProbeMaxMs) g_key_at = now;  // a Click after its Press keeps the Press
  g_key_pending = true;
}

void probe_on_flush() {
  if (!g_key_pending) return;
  g_key_pending = false;
  const uint32_t lat = millis() - g_key_at;
  if (lat > kProbeMaxMs) {
    ++g_none;
    return;
  }
  probe_add(g_start, lat);
  g_probe_key_at = g_key_at;
  g_probe_armed = true;
}

void probe_on_done() {
  if (g_probe_armed) {
    probe_add(g_done, millis() - g_probe_key_at);
    g_probe_armed = false;
  }
}

// `shot`: the last drawn frame as hex, page by page (8 pages x 128 column bytes, bit 0 = top row), so a
// host script can compare the glass with the design (007 T069). Debug builds only: ~2.3 KB of console
// output in one go. Runs in the loop, between frames, so the buffer holds a finished frame.
void cmd_shot(uint8_t, char**) {
  const uint8_t* b = static_cast<U8G2*>(core0::display::panel()->gfx().native())->getBufferPtr();
  static const char kHex[] = "0123456789abcdef";
  char line[2 * 64 + 1];
  core0::cli::print("shot begin 128x64");
  for (uint8_t row = 0; row < 16; ++row) {  // 16 lines of 64 bytes
    const uint8_t* p = b + row * 64;
    for (uint8_t i = 0; i < 64; ++i) {
      line[2 * i] = kHex[p[i] >> 4];
      line[2 * i + 1] = kHex[p[i] & 0x0F];
    }
    line[128] = 0;
    core0::cli::print("shot %02u %s", static_cast<unsigned>(row), line);
  }
  core0::cli::print("shot end");
}

const core0::CliCommand kShotCmd = {"shot", "debug: dump the panel buffer as hex (T069)", cmd_shot};

// `lat`: the latency probe's counts, max and p95 (ms); `lat reset` clears it.
void cmd_lat(uint8_t argc, char** argv) {
  if (argc > 1 && strcmp(argv[1], "reset") == 0) {
    g_start = ProbeStats{};
    g_done = ProbeStats{};
    g_none = 0;
    g_key_pending = false;
    core0::cli::print("lat reset");
    return;
  }
  core0::cli::print("lat n %lu  start max %u p95 %u p50 %u  done max %u p95 %u p50 %u  none %lu",
                    static_cast<unsigned long>(g_start.n), g_start.max, probe_pct(g_start, 95), probe_pct(g_start, 50),
                    g_done.max, probe_pct(g_done, 95), probe_pct(g_done, 50), static_cast<unsigned long>(g_none));
}

const core0::CliCommand kLatCmd = {"lat", "debug: key -> flush latency probe [reset] (T070)", cmd_lat};
}  // namespace

void ssd1306_register_debug_cli() {
  detail::g_ssd1306_probe_flush = probe_on_flush;
  detail::g_ssd1306_probe_done = probe_on_done;
  core0::cli::add(kShotCmd);
  core0::cli::add(kLatCmd);
  if (!ok(core0::bus::subscribe(core0::EventType::Input, probe_on_input))) C0_LOGW("disp", "lat: no subscriber slot");
}

}  // namespace panel

#endif  // ARDUINO_ARCH_ESP32
