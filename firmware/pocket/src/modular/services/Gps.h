// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include "Nmea.h"
#include "config.h"
#ifdef PIN_GPS_POWER
#include <driver/gpio.h>
#endif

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
  bool enabled=false, listening=false;
  uint32_t started=0;
public:
  static constexpr bool switchedPower() {
#ifdef PIN_GPS_POWER
    return true;
#else
    return false;
#endif
  }
  void begin() {
#ifdef PIN_GPS_POWER
    // The external gate pull-down keeps the receiver off through reset/deep sleep.
    digitalWrite(PIN_GPS_POWER,LOW);
    pinMode(PIN_GPS_POWER,OUTPUT);
    pinMode(PIN_GPS_RX,INPUT);
    pinMode(PIN_GPS_TX,INPUT);
    gpio_sleep_sel_dis(gpio_num_t(PIN_GPS_POWER));
    gpio_sleep_sel_dis(gpio_num_t(PIN_GPS_RX));
    gpio_sleep_sel_dis(gpio_num_t(PIN_GPS_TX));
#endif
  }
  bool on() const { return enabled; }
  bool active() const { return listening; }
  bool noData(uint32_t now) const { return listening && now-started>=5000 && !parser.status().talking(now); }
  const GpsStatus& status() const { return parser.status(); }
  void set(bool value) {
    enabled=value;
    if(!enabled) listen(false);
  }
  void listen(bool value) {
    value=value && enabled;
    if(value==listening) return;
    parser.reset();
    if(value) {
      started=millis();
#ifdef PIN_GPS_POWER
      digitalWrite(PIN_GPS_POWER,HIGH);
#endif
      Serial2.begin(9600,SERIAL_8N1,PIN_GPS_RX,PIN_GPS_TX);
    } else {
      Serial2.end();
#ifdef PIN_GPS_POWER
      // Release both UART pads before cutting power, with no internal pulls.
      pinMode(PIN_GPS_RX,INPUT);
      pinMode(PIN_GPS_TX,INPUT);
      digitalWrite(PIN_GPS_POWER,LOW);
#endif
    }
    listening=value;
  }
  void poll(uint32_t now) {
    if(!listening) return;
    // Give other services a chance to run even with a noisy or fast sender.
    for(int i=0;i<512 && Serial2.available();++i) parser.feed(char(Serial2.read()),now);
  }
};
}
