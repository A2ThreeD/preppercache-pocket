// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <WiFi.h>
#include <esp_wifi.h>
#include "Portal.h"
#include "VectorStorage.h"
#include "project_info.h"

namespace pocket {
class Hotspot {
  Portal server;
  bool active=false;
public:
  char password[13]{};
  Text url;
  bool on() const { return active; }
  unsigned clients() const { return active?WiFi.softAPgetStationNum():0; }
  Text joinCode() const {
    if (!active) return {};
    return Text("WIFI:T:WPA;S:" DEFAULT_SSID ";P:")+password+";;";
  }
  void stop(bool mesh) {
    server.stop();
    WiFi.mode(mesh?WIFI_STA:WIFI_OFF);
    active=false;
    memset(password,0,sizeof(password));
    url.clear();
  }
  bool start(bool mesh) {
    WiFi.persistent(false);
    if (!WiFi.mode(mesh?WIFI_AP_STA:WIFI_AP)) { stop(mesh); return false; }
    const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (size_t i=0;i<12;i++) password[i]=alphabet[esp_random()%32];
    if (!WiFi.softAP(DEFAULT_SSID,password,6,0,2)) { stop(mesh); return false; }
    wifi_config_t applied{};
    if (esp_wifi_get_config(WIFI_IF_AP,&applied)!=ESP_OK ||
        applied.ap.authmode!=WIFI_AUTH_WPA2_PSK ||
        memcmp(applied.ap.password,password,sizeof(password)) ||
        memcmp(applied.ap.ssid,DEFAULT_SSID,sizeof(DEFAULT_SSID))) {
      stop(mesh);
      return false;
    }
    IPAddress address=WiFi.softAPIP();
    if (!uint32_t(address) || !server.begin(uint32_t(address))) { stop(mesh); return false; }
    url="http://"+Text(address.toString().c_str());
    active=true;
    return true;
  }
  void poll(const Library& lib) {
    if (active) server.poll(millis(),lib,readPortalFile);
  }
};
}
