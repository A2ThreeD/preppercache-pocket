/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * License terms: CrossPoint LICENSE
 * SPDX-License-Identifier: MIT
 */

#if defined(PREPPERCACHE_POCKET)

#include "SleepBranding.h"

#include <GfxRenderer.h>

#include "SleepLogo.generated.h"
#include "fontIds.h"

namespace preppercache {
namespace {

int drawLogo(GfxRenderer& renderer) {
  renderer.setOrientation(GfxRenderer::Portrait);
  renderer.clearScreen();

  const int pageWidth = renderer.getScreenWidth();
  const int offsetX = (pageWidth - sleep_logo::width) / 2;
  const int offsetY = (renderer.getScreenHeight() - sleep_logo::height) / 2;
  for (const auto& run : sleep_logo::ink) {
    renderer.fillRect(offsetX + run.x, offsetY + run.y, run.width, 1);
  }

  return offsetY + sleep_logo::bottom + 24;
}

}  // namespace

void drawBootBranding(GfxRenderer& renderer, const char* status, const char* version) {
  const int statusY = drawLogo(renderer);
  renderer.drawCenteredText(UI_12_FONT_ID, statusY, status);
  renderer.drawCenteredText(SMALL_FONT_ID, renderer.getScreenHeight() - 30, version);
}

void drawSleepBranding(GfxRenderer& renderer) {
  const int statusY = drawLogo(renderer);
  renderer.drawCenteredText(UI_12_FONT_ID, statusY, "Sleeping");

  // Keep the cue in portrait so it still points to the physical power button
  // when sleep is entered from a rotated book.
  constexpr int arrowY = 65;
  constexpr int arrowLength = 55;
  constexpr int arrowHead = 12;
  const int tip = renderer.getScreenWidth() - 8;
  const int tail = tip - arrowLength;
  renderer.drawLine(tail, arrowY, tip, arrowY, 3, true);
  renderer.drawLine(tip - arrowHead, arrowY - arrowHead, tip, arrowY, 3, true);
  renderer.drawLine(tip - arrowHead, arrowY + arrowHead, tip, arrowY, 3, true);

  constexpr auto wake = "Wake";
  const int textY = arrowY - renderer.getLineHeight(UI_10_FONT_ID) / 2;
  renderer.drawText(UI_10_FONT_ID, tail - 12 - renderer.getTextWidth(UI_10_FONT_ID, wake), textY, wake);
}

}  // namespace preppercache

#endif
