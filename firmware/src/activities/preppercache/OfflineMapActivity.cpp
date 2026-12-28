/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * License terms: CrossPoint LICENSE
 * SPDX-License-Identifier: MIT
 */

#if defined(PREPPERCACHE_POCKET)

#include "OfflineMapActivity.h"

#include <HalDisplay.h>
#include <HalStorage.h>

#include <algorithm>
#include <cstdio>
#include <sstream>

#include "fontIds.h"

namespace preppercache {
namespace {
constexpr int tileSize = 128;
constexpr int headerHeight = 54;
constexpr int footerHeight = 30;
constexpr int refreshInterval = 8;
using Button = MappedInputManager::Button;

int viewStart(double center, int extent, int viewport) {
  if (extent <= viewport) return (extent - viewport) / 2;
  return std::clamp(static_cast<int>(center * extent) - viewport / 2, 0, extent - viewport);
}
}  // namespace

OfflineMapActivity::OfflineMapActivity(GfxRenderer& renderer, MappedInputManager& input, std::string directory,
                                       std::string title)
    : Activity("PrepperCacheMap", renderer, input), directory(std::move(directory)), title(std::move(title)) {}

void OfflineMapActivity::loadLevels() {
  std::string manifest;
  if (!Storage.readFileToString("PCMAP", directory + "/map.txt", 512, manifest)) return;

  std::istringstream stream(manifest);
  std::string version;
  int count = 0;
  if (!(stream >> version >> count) || version != "PCMAP1" || count < 1 || count > static_cast<int>(levels.size())) {
    return;
  }
  for (int index = 0; index < count; ++index) {
    auto& level = levels[index];
    if (!(stream >> level.width >> level.height) || level.width < 1 || level.height < 1 || level.width > 65536 ||
        level.height > 65536)
      return;
    if (index > 0 && (level.width < levels[index - 1].width || level.height < levels[index - 1].height)) return;
  }
  if (stream >> version) return;
  levelCount = count;
}

void OfflineMapActivity::onEnter() {
  Activity::onEnter();
  loadLevels();
  if (levelCount > 0) {
    // Open near screen scale, leaving smaller overview levels available when zooming out.
    const int width = renderer.getScreenWidth();
    const int height = renderer.getScreenHeight() - headerHeight - footerHeight;
    while (zoom + 1 < levelCount) {
      const auto& level = levels[zoom];
      const int visibleArea = std::min(level.width, width) * std::min(level.height, height);
      if (visibleArea * 2 >= width * height) break;
      ++zoom;
    }
    Storage.readFileToString("PCMAP", directory + "/credit.txt", 96, credit);
    credit = credit.substr(0, credit.find_first_of("\r\n"));
  }
  requestUpdate();
}

void OfflineMapActivity::zoomBy(int step) { zoom = std::clamp(zoom + step, 0, levelCount - 1); }

void OfflineMapActivity::loop() {
  if (mappedInput.wasReleased(Button::Back)) {
    finish();
    return;
  }
  if (levelCount == 0) return;

  // Left/Right are the front page-turn controls. Up/Down are separate side controls.
  const int x = static_cast<int>(mappedInput.wasReleased(Button::Right)) -
                static_cast<int>(mappedInput.wasReleased(Button::Left));
  const int y = static_cast<int>(mappedInput.wasReleased(Button::Down)) -
                static_cast<int>(mappedInput.wasReleased(Button::Up));
  const bool confirm = mappedInput.wasReleased(Button::Confirm);
  if (!confirm && x == 0 && y == 0) return;

  {
    RenderLock lock(*this);
    const int oldZoom = zoom;
    const bool oldMode = zoomMode;
    const double oldX = centerX;
    const double oldY = centerY;
    if (confirm) {
      zoomMode = !zoomMode;
    } else if (zoomMode) {
      zoomBy(x != 0 ? x : -y);
    } else {
      const auto& level = levels[zoom];
      const int width = renderer.getScreenWidth();
      const int height = renderer.getScreenHeight() - headerHeight - footerHeight;
      // Derive movement from the clamped view so a direction key always works at an edge.
      if (x != 0 && level.width > width) {
        const int left = std::clamp(viewStart(centerX, level.width, width) + x * width / 3, 0, level.width - width);
        centerX = static_cast<double>(left + width / 2) / level.width;
      }
      if (y != 0 && level.height > height) {
        const int top = std::clamp(viewStart(centerY, level.height, height) + y * height / 3, 0, level.height - height);
        centerY = static_cast<double>(top + height / 2) / level.height;
      }
    }
    if (zoom == oldZoom && zoomMode == oldMode && centerX == oldX && centerY == oldY) return;
  }
  requestUpdate();
}

bool OfflineMapActivity::handleForcedRefresh() {
  {
    RenderLock lock(*this);
    fullRefresh = true;
  }
  requestUpdate();
  return true;
}

bool OfflineMapActivity::drawTile(int column, int row, int x, int y, int width, int height) {
  char suffix[48];
  std::snprintf(suffix, sizeof(suffix), "/%d/%d/%d.bin", zoom, column, row);
  auto file = Storage.open((directory + suffix).c_str());
  constexpr int rowBytes = tileSize / 8;
  std::array<uint8_t, tileSize * rowBytes> tile;
  if (!file || file.isDirectory() || file.fileSize64() != tile.size() ||
      file.read(tile.data(), tile.size()) != static_cast<int>(tile.size()))
    return false;

  const int right = std::min(tileSize, width - x);
  const int bottom = std::min(tileSize, height - y);
  for (int ty = std::max(0, -y); ty < bottom; ++ty) {
    for (int tx = std::max(0, -x); tx < right; ++tx) {
      if (tile[ty * rowBytes + tx / 8] & (0x80 >> (tx % 8))) {
        renderer.drawPixel(x + tx, headerHeight + y + ty);
      }
    }
  }
  return true;
}

void OfflineMapActivity::drawMap(int width, int height) {
  const auto& level = levels[zoom];
  const int left = viewStart(centerX, level.width, width);
  const int top = viewStart(centerY, level.height, height);
  const int right = std::min(left + width, level.width);
  const int bottom = std::min(top + height, level.height);
  bool complete = true;
  for (int row = std::max(top, 0) / tileSize; row * tileSize < bottom; ++row) {
    for (int column = std::max(left, 0) / tileSize; column * tileSize < right; ++column) {
      if (!drawTile(column, row, column * tileSize - left, row * tileSize - top, right - left, bottom - top)) {
        complete = false;
      }
    }
  }
  if (!complete) {
    renderer.fillRect(8, headerHeight + 6, width - 16, 26, false);
    renderer.drawText(UI_10_FONT_ID, 14, headerHeight + 10, "Map tiles missing or unreadable");
  }
}

void OfflineMapActivity::render(RenderLock&&) {
  const int width = renderer.getScreenWidth();
  const int height = renderer.getScreenHeight();
  renderer.clearScreen();
  renderer.drawText(UI_12_FONT_ID, 10, 5, renderer.truncatedText(UI_12_FONT_ID, title.c_str(), width - 20).c_str());
  if (!credit.empty()) {
    renderer.drawText(SMALL_FONT_ID, 10, 31, renderer.truncatedText(SMALL_FONT_ID, credit.c_str(), width - 20).c_str());
  }
  renderer.drawLine(0, headerHeight - 1, width - 1, headerHeight - 1);

  if (levelCount > 0) {
    drawMap(width, height - headerHeight - footerHeight);
    char controls[96];
    std::snprintf(
        controls, sizeof(controls), "%s   %d/%d",
        zoomMode ? "Back: Exit | Select: Pan | Left - / Right +" : "Back: Exit | Select: Zoom | Directions: Pan",
        zoom + 1, levelCount);
    renderer.drawText(UI_10_FONT_ID, 10, height - footerHeight + 5, controls);
  } else {
    renderer.drawText(UI_12_FONT_ID, 10, headerHeight + 16, "Map pack missing or invalid");
    renderer.drawText(UI_10_FONT_ID, 10, height - footerHeight + 5, "Back: Maps");
  }

  if (fullRefresh || fastFrames >= refreshInterval) {
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
    fullRefresh = false;
    fastFrames = 0;
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
    ++fastFrames;
  }
}

}  // namespace preppercache

#endif
