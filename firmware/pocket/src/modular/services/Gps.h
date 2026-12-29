// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include "Nmea.h"
#include "config.h"

namespace pocket {
// UART2 uses the board-specific RX pin in config.h. The modular console
// uses native USB CDC. GPS TX connects to that configured RX pin.
// The module's RX and PPS are not needed for NMEA reception.
class Gps {
  Nmea parser;
  bool enabled=false;
public:
  bool on() const { return enabled; }
  const GpsStatus& status() const { return parser.status(); }
  void set(bool value) {
    if(value==enabled) return;
    parser.reset();
    if(value) Serial2.begin(9600,SERIAL_8N1,PIN_GPS_RX,PIN_GPS_TX);
    else Serial2.end();
    enabled=value;
  }
  void poll(uint32_t now) {
    if(!enabled) return;
    // Give other services a chance to run even with a noisy or fast sender.
    for(int i=0;i<512 && Serial2.available();++i) parser.feed(char(Serial2.read()),now);
  }
};
}
