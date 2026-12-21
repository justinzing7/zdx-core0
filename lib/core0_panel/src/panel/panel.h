// panel.h — the ZDX CORE-0 panel library (core0-panel): the B Mk1 "Panel" look for 128x64 mono displays.
// Contract: spec/modules/panel.md. Include this (or a single panel/*.h) to opt in; projects that never include a
// panel header link none of the library.
#pragma once
#include "panel/art.h"
#include "panel/confirm_screen.h"
#include "panel/fonts.h"
#include "panel/kit.h"
#include "panel/menu_style.h"
#include "panel/notice_screen.h"
#include "panel/ssd1306_esp32.h"  // declarations only off ESP32
#include "panel/time_edit.h"
#include "panel/time_edit_screen.h"
#include "panel/tokens.h"
