// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#include "config.h"
#ifdef BOARD_HOSYOND_S3_35
#include "display_st77922.h"
#include "st77922_init.h"
#include <esp_heap_caps.h>
#include <cstring>

bool PocketQspiDisplay::transfer(uint8_t command, const void *data, size_t bytes, bool quad) {
  spi_transaction_ext_t t = {};
  t.base.flags = SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR;
  if (quad) t.base.flags |= SPI_TRANS_MODE_QIO;
  t.base.cmd = quad ? 0x32 : 0x02;
  t.base.addr = uint32_t(command) << 8;
  t.command_bits = 8;
  t.address_bits = 24;
  t.base.length = bytes * 8;
  t.base.tx_buffer = data;
  esp_err_t result = spi_device_polling_transmit(device, &t.base);
  if (result != ESP_OK) Serial.printf("[lcd] QSPI command %02x failed: %s\n", command, esp_err_to_name(result));
  return result == ESP_OK;
}

bool PocketQspiDisplay::beginPanel() {
  if (!psramFound() || !createSprite(SCR_W, SCR_H)) return false;
  previous = static_cast<uint8_t *>(heap_caps_malloc(SCR_W * SCR_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  dma = static_cast<uint8_t *>(heap_caps_malloc(blockBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (!previous || !dma) return false;
  // The sprite and TJpg_Decoder both use big-endian RGB565 bytes.
  setSwapBytes(false);
  pinMode(PIN_BACKLIGHT, OUTPUT);
  digitalWrite(PIN_BACKLIGHT, LOW);
  spi_bus_config_t bus = {};
  bus.mosi_io_num = PIN_LCD_D0;
  bus.miso_io_num = PIN_LCD_D1;
  bus.quadwp_io_num = PIN_LCD_D2;
  bus.quadhd_io_num = PIN_LCD_D3;
  bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
  bus.sclk_io_num = PIN_LCD_CLK;
  bus.max_transfer_sz = blockBytes;
  bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
  if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  spi_device_interface_config_t dev = {};
  dev.clock_speed_hz = 40000000; // conservative relative to vendor's 80MHz example
  dev.mode = 0;
  dev.spics_io_num = PIN_LCD_CS;
  dev.flags = SPI_DEVICE_HALFDUPLEX;
  dev.queue_size = 1;
  if (spi_bus_add_device(SPI2_HOST, &dev, &device) != ESP_OK) return false;

  // LCD RESET is tied to CHIP_PU; allow the power-on reset to settle.
  delay(120);
  for (const auto &reg : st77922Init) {
    // DMA-capable RAM parameters, rather than passing a flash pointer to SPI.
    memcpy(dma, reg.data, reg.len);
    if (!transfer(reg.cmd, reg.len ? dma : nullptr, reg.len)) return false;
    if (reg.waitMs) delay(reg.waitMs);
  }
  // Native portrait, RGB565, with no axis mirroring.
  dma[0] = 0;
  if (!transfer(0x36, dma, 1)) return false;
  ready = true;
  fillSprite(TFT_BLACK);
  flush();
  Serial.println("[lcd] ST77922 QSPI initialized (320x480)");
  return true;
}

void PocketQspiDisplay::invertDisplay(bool inverted) {
  if (ready) transfer(inverted ? 0x21 : 0x20, nullptr, 0);
}

void PocketQspiDisplay::flush() {
  if (!ready) return;
  const auto *frame = static_cast<const uint8_t *>(getPointer());
  // Full-width windows always satisfy the controller's 4-pixel alignment.
  // Compare blocks so idle loops and small status changes don't send the
  // entire display. Each changed block is copied to an internal DMA buffer.
  for (int y = 0; y < SCR_H; y += rowsPerBlock) {
    size_t offset = size_t(y) * SCR_W * 2;
    int rows = min(rowsPerBlock, SCR_H - y);
    size_t bytes = size_t(rows) * SCR_W * 2;
    if (!firstFrame && memcmp(previous + offset, frame + offset, bytes) == 0) continue;
    uint16_t lastX = SCR_W - 1, lastY = y + rows - 1;
    dma[0] = 0; dma[1] = 0; dma[2] = lastX >> 8; dma[3] = lastX;
    if (!transfer(0x2A, dma, 4)) return;
    dma[0] = y >> 8; dma[1] = y; dma[2] = lastY >> 8; dma[3] = lastY;
    if (!transfer(0x2B, dma, 4)) return;
    memcpy(dma, frame + offset, bytes);
    // ST77922 vendor driver uses RAMWRC (0x3C), not RAMWR, for quad pixels.
    if (!transfer(0x3C, dma, bytes, true)) return;
    memcpy(previous + offset, frame + offset, bytes);
  }
  firstFrame = false;
}

void PocketQspiDisplay::readRectRGB(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t *out) {
  for (int32_t yy = y; yy < y + h; ++yy) {
    for (int32_t xx = x; xx < x + w; ++xx) {
      uint16_t c = readPixel(xx, yy);
      *out++ = ((c >> 11) & 31) * 255 / 31;
      *out++ = ((c >> 5) & 63) * 255 / 63;
      *out++ = (c & 31) * 255 / 31;
    }
  }
}
#endif
