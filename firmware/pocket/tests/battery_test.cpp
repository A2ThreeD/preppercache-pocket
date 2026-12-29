// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#include "../src/battery.h"
#include <cassert>

int main() {
  assert(batteryPercentFromMv(0) == -1);
  assert(batteryPercentFromMv(2499) == -1);
  assert(batteryPercentFromMv(4500) == -1);
  assert(batteryPercentFromMv(3000) == 0);
  assert(batteryPercentFromMv(3700) == 20);
  assert(batteryPercentFromMv(3800) == 50);
  assert(batteryPercentFromMv(3850) == 60);
  assert(batteryPercentFromMv(4200) == 100);
  assert(batteryPercentFromMv(4240) == 100);
  for (int mv = 2500; mv < 4400; ++mv) {
    int percent = batteryPercentFromMv(mv);
    assert(percent >= 0 && percent <= 100);
    assert(batteryPercentFromMv(mv + 1) >= percent);
  }
}
