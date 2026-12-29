// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
#include <stdlib.h>

// Track a single contact, locking onto a vertical drag after a short dead zone.
// Content moves by each subsequent finger delta, rather than by a page at release.
class SwipeGesture {
public:
  enum Result { Tap, Up, Down, Ignore };

  void begin(int x, int y) {
    startX = lastX = x;
    startY = lastY = y;
    maxTravel = 0;
    verticalDrag = false;
  }

  int move(int x, int y) {
    int delta = lastY - y;
    lastX = x;
    lastY = y;
    int travel = abs(x - startX) + abs(y - startY);
    if (travel > maxTravel) maxTravel = travel;
    if (verticalDrag) return delta;
    int dx = abs(x - startX), dy = abs(y - startY);
    if (dy >= 10 && dy * 2 >= dx * 3) {
      verticalDrag = true;
      return startY - y;
    }
    return 0;
  }

  bool dragging() const { return verticalDrag; }
  int displacement() const { return startY - lastY; }

  Result result() const {
    if (verticalDrag) {
      if (displacement() > 0) return Up;
      if (displacement() < 0) return Down;
      return Ignore;
    }
    return maxTravel <= 12 ? Tap : Ignore;
  }

  int x() const { return startX; }
  int y() const { return startY; }

private:
  int startX = 0, startY = 0, lastX = 0, lastY = 0, maxTravel = 0;
  bool verticalDrag = false;
};
