/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * License terms: CrossPoint LICENSE
 * SPDX-License-Identifier: MIT
 */

#pragma once

class GfxRenderer;

namespace preppercache {

void drawSleepBranding(GfxRenderer& renderer);
void drawBootBranding(GfxRenderer& renderer, const char* status, const char* version);

}  // namespace preppercache
