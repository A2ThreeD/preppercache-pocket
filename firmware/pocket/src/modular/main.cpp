// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "core/Application.h"

static pocket::Application app;
void setup() { app.begin(); }
void loop() {
  app.tick();
  delay(12);
}
