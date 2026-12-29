// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "Board.h"
#include <SD_MMC.h>
#include <esp32-hal-rgb-led.h>

namespace pocket {
bool Board::begin() {
  pinMode(PIN_AUDIO_EN, OUTPUT);
  digitalWrite(PIN_AUDIO_EN, HIGH);
  neopixelWrite(PIN_RGB, 0, 0, 0);
  pinMode(PIN_BATTERY_ADC, INPUT);
  analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_11db);
#ifdef BOARD_HOSYOND_S3_35
  if (!panel.beginPanel()) return false;
#else
  panel.init();
  if (!frame.createSprite(SCR_W, SCR_H)) return false;
#endif
  panel.setRotation(0);
  panel.invertDisplay(true);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_BACKLIGHT, 0);
  brightness(0);
  sensor.begin();
  return true;
}

TFT_eSprite& Board::canvas() {
#ifdef BOARD_HOSYOND_S3_35
  return panel;
#else
  return frame;
#endif
}

void Board::present(int top,int bottom) {
#ifdef BOARD_HOSYOND_S3_35
  panel.flush();
#else
  if (top==0 && bottom==SCR_H) frame.pushSprite(0,0);
  else frame.pushSprite(0,top,0,top,SCR_W,bottom-top);
#endif
}

void Board::brightness(uint8_t level) { ledcWrite(0, level); }

int Board::batteryMv() {
  uint32_t total = 0;
  for (int i = 0; i < 8; ++i) total += analogReadMilliVolts(PIN_BATTERY_ADC);
  return total / 4; // 8 samples, 2:1 divider
}

bool Board::mount() {
  SD_MMC.end();
  if (!SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0, PIN_SD_D1, PIN_SD_D2, PIN_SD_D3))
    return false;
  return SD_MMC.begin("/sdcard", false, false);
}
}
