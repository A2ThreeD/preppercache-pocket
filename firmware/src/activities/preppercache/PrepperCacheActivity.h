/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * License terms: CrossPoint LICENSE
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <memory>

class Activity;
class GfxRenderer;
class MappedInputManager;

namespace preppercache {
std::unique_ptr<Activity> makeHome(GfxRenderer& renderer, MappedInputManager& input, bool cleanRefresh);
}
