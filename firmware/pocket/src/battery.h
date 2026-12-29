// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once

// Approximate state of charge for a single 4.2 V lithium-ion/polymer cell.
// Voltage under load and while charging differs from its resting voltage.
// Return -1 for readings outside a plausible single-cell range.
static inline int batteryPercentFromMv(int mv) {
  if (mv < 2500 || mv > 4400) return -1;
  struct Point { int mv, percent; };
  static constexpr Point curve[] = {
    {3300, 0}, {3500, 5}, {3650, 10}, {3700, 20},
    {3750, 35}, {3800, 50}, {3900, 70}, {4000, 85},
    {4100, 95}, {4200, 100}
  };
  if (mv <= curve[0].mv) return 0;
  for (unsigned i = 1; i < sizeof(curve) / sizeof(curve[0]); i++) {
    if (mv <= curve[i].mv) {
      const Point &lo = curve[i - 1], &hi = curve[i];
      return lo.percent + (mv - lo.mv) * (hi.percent - lo.percent) / (hi.mv - lo.mv);
    }
  }
  return 100;
}
