/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * License terms: CrossPoint LICENSE
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <string>

#include "activities/Activity.h"

namespace preppercache {

class OfflineMapActivity final : public Activity {
 public:
  OfflineMapActivity(GfxRenderer& renderer, MappedInputManager& input, std::string directory, std::string title);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool handleForcedRefresh() override;

 private:
  struct Level {
    int width;
    int height;
  };

  void loadLevels();
  void drawMap(int width, int height);
  bool drawTile(int column, int row, int x, int y, int width, int height);
  void zoomBy(int step);

  const std::string directory;
  const std::string title;
  std::string credit;
  std::array<Level, 8> levels{};
  int levelCount = 0;
  int zoom = 0;
  double centerX = 0.5;
  double centerY = 0.5;
  bool zoomMode = false;
  bool fullRefresh = true;
  int fastFrames = 0;
};

}  // namespace preppercache
