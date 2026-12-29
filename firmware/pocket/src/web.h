// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
// Wi-Fi hotspot + captive portal + web server (runs in its own task on core 0)
#pragma once
#include <Arduino.h>
#include "project_info.h"

struct WifiConfig {
  String ssid = DEFAULT_SSID;
  String password = "";      // empty = open network; otherwise 8+ characters
  uint8_t channel = 6;
};

void webStart(const WifiConfig &cfg);
void webStop();
bool webRunning();
int  webClientCount();
String webIP();
String webQRText(const WifiConfig &cfg);   // "WIFI:..." string for the join QR code
