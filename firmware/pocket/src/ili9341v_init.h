// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
// ES3C28P/ES3N28P hardware register values from LCDWiki's supplied Arduino
// "Replaced files/ILI9341_Init.h". Register data, not vendor driver code.
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
#include <stdint.h>

namespace pocket {
struct Ili9341vRegister {
  uint8_t command, length;
  uint8_t data[15];
};

// Use the vendor's TFT_eSPI-specific profile (B6 = 08 82), rather than the
// standalone LCD example's alternate display-function settings.
constexpr Ili9341vRegister ili9341vRegisters[] = {
  {0xCF, 3, {0x00, 0xC1, 0x30}},
  {0xED, 4, {0x64, 0x03, 0x12, 0x81}},
  {0xE8, 3, {0x85, 0x00, 0x78}},
  {0xCB, 5, {0x39, 0x2C, 0x00, 0x34, 0x02}},
  {0xF7, 1, {0x20}},
  {0xEA, 2, {0x00, 0x00}},
  {0xC0, 1, {0x13}}, // Power control 1
  {0xC1, 1, {0x13}}, // Power control 2
  {0xC5, 2, {0x22, 0x35}}, // VCOM control 1
  {0xC7, 1, {0xBD}}, // VCOM control 2
  {0x21, 0, {}}, // Normal colors for this IPS panel
  {0x36, 1, {0x08}}, // BGR; caller restores TFT_eSPI rotation
  {0xB6, 2, {0x08, 0x82}},
  {0x3A, 1, {0x55}}, // RGB565
  {0xF6, 2, {0x01, 0x30}},
  {0xB1, 2, {0x00, 0x1B}}, // Vendor frame rate
  {0xF2, 1, {0x00}},
  {0x26, 1, {0x01}},
  {0xE0, 15, {0x0F, 0x35, 0x31, 0x0B, 0x0E, 0x06, 0x49, 0xA7, 0x33, 0x07, 0x0F, 0x03, 0x0C, 0x0A, 0x00}},
  {0xE1, 15, {0x00, 0x0A, 0x0F, 0x04, 0x11, 0x08, 0x36, 0x58, 0x4D, 0x07, 0x10, 0x0C, 0x32, 0x34, 0x0F}},
};

template<class Panel> void applyIli9341vRegisters(Panel& panel) {
  panel.startWrite();
  for (const auto& reg : ili9341vRegisters) {
    panel.writecommand(reg.command);
    for (uint8_t i=0; i<reg.length; ++i) panel.writedata(reg.data[i]);
  }
  panel.endWrite();
}

template<class Panel, class Wait> void initIli9341v(Panel& panel, Wait wait) {
  // Let TFT_eSPI establish its SPI bus and graphics state. Reset the panel
  // again so none of the generic ILI9341 register settings survive.
  panel.init();
  panel.writecommand(0x01);
  wait(150);
  applyIli9341vRegisters(panel);
  panel.writecommand(0x11);
  wait(120);
  panel.setRotation(0);
  panel.writecommand(0x29);
}

// Sleep-out can reload register defaults. Restore the tuning before making
// the panel visible, then restore the application's palette and rotation.
template<class Panel, class Wait>
void wakeIli9341v(Panel& panel, Wait wait, uint32_t asleepMs, bool inverted) {
  if (asleepMs<120) wait(120-asleepMs);
  panel.writecommand(0x11);
  wait(120);
  applyIli9341vRegisters(panel);
  panel.setRotation(0);
  panel.invertDisplay(!inverted);
  panel.writecommand(0x29);
}
}
