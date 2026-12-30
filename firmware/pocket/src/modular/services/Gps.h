// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include "Nmea.h"
#include "config.h"

// P2 exposes the UART0 pins, so the debug console must remain on USB CDC.
#if defined(BOARD_HOSYOND_S3_28) && (!defined(ARDUINO_USB_CDC_ON_BOOT) || !ARDUINO_USB_CDC_ON_BOOT)
#error "The 2.8-inch GPS on P2 requires the console on native USB CDC"
#endif

namespace pocket {
// UART2 uses the board-specific RX pin in config.h. The modular console
// uses native USB CDC. GPS TX connects to that configured RX pin.
// On the 2.8-inch P2 UART, GPS RX can also connect to PIN_GPS_TX (GPIO43).
// The 3.5-inch expanded IO connection remains receive-only. PPS is unused.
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
