// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#include "../src/swipe.h"
#include <cassert>

int main() {
  SwipeGesture g;
  g.begin(120, 160);
  assert(g.result() == SwipeGesture::Tap);
  assert(g.move(125, 164) == 0);
  assert(g.result() == SwipeGesture::Tap);

  g.begin(120, 200);
  assert(g.move(121, 194) == 0);  // touch jitter
  assert(g.move(122, 186) == 14); // drag begins, including the dead zone
  assert(g.dragging());
  assert(g.move(125, 150) == 36); // incremental motion, follows finger
  assert(g.move(125, 165) == -15); // reverse direction mid-drag
  assert(g.displacement() == 35);
  assert(g.result() == SwipeGesture::Up);

  g.begin(120, 80);
  assert(g.move(112, 140) == -60);
  assert(g.result() == SwipeGesture::Down);

  g.begin(40, 100);
  assert(g.move(160, 105) == 0);
  assert(g.result() == SwipeGesture::Ignore);

  g.begin(100, 100);
  assert(g.move(140, 140) == 0);
  assert(g.result() == SwipeGesture::Ignore);

  g.begin(100, 100);
  assert(g.move(100, 124) == -24);
  assert(g.result() == SwipeGesture::Down);

  // A drag that returns to its origin must never turn into a tap.
  g.begin(100, 100);
  assert(g.move(100, 160) == -60);
  assert(g.move(100, 100) == 60);
  assert(g.result() == SwipeGesture::Ignore);

  g.begin(100, 100);
  assert(!g.dragging());
  assert(g.result() == SwipeGesture::Tap);
}
