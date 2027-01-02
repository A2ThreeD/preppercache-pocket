// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "touch_points.h"

// FT6336G reports native portrait pixel coordinates at I2C address 0x38.
class Ft6336 {
  static constexpr uint8_t address = 0x38;
public:
  void begin() {
    pinMode(PIN_TOUCH_RST, OUTPUT);
    digitalWrite(PIN_TOUCH_RST, LOW);
    delay(10);
    digitalWrite(PIN_TOUCH_RST, HIGH);
    delay(200);
    Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
  }

  pocket::TouchFrame readPoints() {
    Wire.beginTransmission(address);
    Wire.write(0x02);
    if(Wire.endTransmission(false)!=0) return {};
    // Status, first point including its weight/misc bytes, second position.
    uint8_t data[11];
    if(Wire.requestFrom(address,uint8_t(sizeof(data)))!=sizeof(data)) return {};
    for(auto& byte:data) byte=Wire.read();
    return pocket::decodeFt6336(data,sizeof(data));
  }

  bool read(uint16_t &x,uint16_t &y) {
    // Keep the existing lightweight single-contact read for non-map screens.
    Wire.beginTransmission(address);
    Wire.write(0x02);
    if(Wire.endTransmission(false)!=0 || Wire.requestFrom(address,uint8_t(5))!=5) return false;
    uint8_t count=Wire.read()&0x0f;
    uint8_t xh=Wire.read(),xl=Wire.read(),yh=Wire.read(),yl=Wire.read();
    if(!count || count>2 || (xh>>6)==1 || (xh>>6)==3) return false;
    x=((xh&0x0f)<<8)|xl;
    y=((yh&0x0f)<<8)|yl;
    return x<240 && y<320;
  }
};
