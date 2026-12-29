// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <driver/spi_master.h>
#include "config.h"

// TFT_eSPI's Sprite rasterizer supplies the same fonts and drawing API as the
// other boards. The ST77922 QSPI panel is driven separately through ESP-IDF.
// All rendering happens in a full-screen RGB565 PSRAM framebuffer.
class PocketQspiDisplay : public TFT_eSprite {
public:
  PocketQspiDisplay() : TFT_eSprite(this) {}
  bool beginPanel();
  void flush();
  void invertDisplay(bool inverted);
  // Sprite's internal transaction guard must stay locked; no TFT SPI calls.
  void startWrite() {}
  void endWrite() {}
  void readRectRGB(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t *out);
private:
  static constexpr int rowsPerBlock = 16;
  static constexpr size_t blockBytes = SCR_W * rowsPerBlock * 2;
  spi_device_handle_t device = nullptr;
  uint8_t *previous = nullptr;
  uint8_t *dma = nullptr;
  bool ready = false;
  bool firstFrame = true;
  bool transfer(uint8_t command, const void *data, size_t bytes, bool quad = false);
};
