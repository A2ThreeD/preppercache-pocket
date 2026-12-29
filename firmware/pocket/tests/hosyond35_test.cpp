// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#include <cassert>
#include <set>
#define BOARD_HOSYOND_S3_35 1
#include "../src/config.h"
#include "../src/st77922_init.h"

#if defined(PIN_POWER_BUTTON) || defined(POWER_BUTTON_LIGHT_SLEEP)
#error "Momentary power input must not be configured"
#endif

int main() {
  static_assert(SCR_W == 320 && SCR_H == 480, "native portrait dimensions");
  static_assert(SCR_W % 4 == 0, "QSPI window width alignment");
  const int pins[] = {
    PIN_LCD_CS, PIN_LCD_CLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3,
    PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0, PIN_SD_D1, PIN_SD_D2, PIN_SD_D3,
    PIN_TOUCH_SDA, PIN_TOUCH_SCL, PIN_TOUCH_RST, PIN_BACKLIGHT,
    PIN_BATTERY_ADC, PIN_RGB, PIN_AUDIO_EN
  };
  std::set<int> unique;
  for (int pin : pins) assert(pin >= 0 && unique.insert(pin).second);
  assert(unique.count(45) == 0 && unique.count(46) == 0);
  bool rgb565 = false, sleepOut = false, displayOn = false;
  for (const auto &reg : st77922Init) {
    assert(reg.len <= sizeof(reg.data));
    if (reg.cmd == 0x3A) rgb565 = reg.len == 1 && reg.data[0] == 0x01;
    if (reg.cmd == 0x11) sleepOut = reg.waitMs >= 120;
    if (reg.cmd == 0x29) displayOn = sleepOut;
  }
  assert(rgb565 && sleepOut && displayOn);
}
