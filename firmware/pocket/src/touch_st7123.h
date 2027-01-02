// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "touch_points.h"

// ST77922 integrated touch (ST7123 protocol), from the supplied LVGL demo.
class St7123 {
  static constexpr uint8_t address = 0x55;
  bool readRegister(uint16_t reg, uint8_t *data, uint8_t count) {
    Wire.beginTransmission(address);
    Wire.write(uint8_t(reg >> 8));
    Wire.write(uint8_t(reg));
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(address, count) != count) return false;
    for (uint8_t i = 0; i < count; ++i) data[i] = Wire.read();
    return true;
  }
public:
  void begin() {
    Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
    pinMode(PIN_TOUCH_RST, OUTPUT);
    digitalWrite(PIN_TOUCH_RST, LOW);
    delay(100);
    digitalWrite(PIN_TOUCH_RST, HIGH);
    delay(100);
    uint8_t version;
    if (readRegister(0, &version, 1)) Serial.printf("[touch] ST77922 firmware %u\n", version);
    else Serial.println("[touch] controller at 0x55 not responding");
  }
  pocket::TouchFrame readPoints() {
    uint8_t status,count;
    if(!readRegister(0x0010,&status,1)) return {};
    if(!(status&0x08)) return pocket::decodeSt7123(nullptr,0,0,SCR_W,SCR_H);
    if(!readRegister(0x0009,&count,1) || count>10) return {};
    if(!count) return pocket::decodeSt7123(nullptr,0,0,SCR_W,SCR_H);
    // Read all reports together (each is seven bytes); retain up to two.
    uint8_t reports[70];
    if(!readRegister(0x0014,reports,count*7)) return {};
    return pocket::decodeSt7123(reports,count*7,count,SCR_W,SCR_H);
  }
  bool read(uint16_t &x,uint16_t &y) {
    auto frame=readPoints();
    if(!frame.count) return false;
    x=frame.points[0].x;y=frame.points[0].y;
    return true;
  }
};
