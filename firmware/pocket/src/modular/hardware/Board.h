// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#ifdef BOARD_HOSYOND_S3_35
#include "display_st77922.h"
#include "touch_st7123.h"
#else
#include "touch_ft6336.h"
#endif

namespace pocket {
class Board {
#ifdef BOARD_HOSYOND_S3_35
  St7123 sensor;
  PocketQspiDisplay panel;
#else
  Ft6336 sensor;
  TFT_eSPI panel;
  TFT_eSprite frame{&panel};
  uint32_t panelSleepAt=0;
  bool colorsInverted=false;
#endif
  TFT_eSprite landscapeFrame{&panel};
  bool touchWakeReady=false;
public:
  enum class SleepResult { Touch, Timer, Failed };
  static constexpr bool supportsSleep() {
#ifdef PIN_TOUCH_INT
    return true;
#else
    return false;
#endif
  }
  bool sleepReady() const { return touchWakeReady; }
  bool wokeFromDeepSleep() const;
  void blank();
  void unblank(uint8_t level);
  SleepResult lightSleep(uint32_t timerMs);
  SleepResult deepSleep(bool touchEnabled);
  bool begin();
  TFT_eSprite& canvas();
  TFT_eSprite* mapCanvas(bool landscape);
  void releaseMapCanvas();
  void presentMap(bool landscape,int top=0);
  void present(int top=0,int bottom=SCR_H);
  void brightness(uint8_t level);
  // The panels use inversion on for the normal Pocket palette.
  void invert(bool enabled) {
#ifndef BOARD_HOSYOND_S3_35
    colorsInverted=enabled;
#endif
    panel.invertDisplay(!enabled);
  }
  int batteryMv();
  TouchFrame contacts() { return sensor.readPoints(); }
  bool contact(uint16_t& x, uint16_t& y) { return sensor.read(x, y); }
  bool mount();
};
}
