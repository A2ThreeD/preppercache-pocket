// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
// Minimal standalone test for both Hosyond ESP32-S3 radios.
// This target does not initialize any of the Pocket hardware or saved settings.
#ifdef MESH_RADIO_PROBE
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "mesh.h"

namespace {
constexpr uint8_t CHANNEL = 6;
const uint8_t broadcast[] = {255, 255, 255, 255, 255, 255};
struct __attribute__((packed)) Packet {
  uint8_t magic, ver, ttl, rsv;
  uint32_t id;
  char from[MESH_NAME_LEN];
  char text[MESH_TEXT_LEN];
};
static_assert(sizeof(Packet) == 84, "Mesh wire format changed");

struct Stats {
  uint32_t ok, fail, rejected, rx, valid;
  int lastLen;
  uint8_t lastMac[6];
  Packet lastPacket;
};
Stats stats = {};
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
char name[MESH_NAME_LEN] = {};
bool ready = false;
bool hello = true;
uint32_t nextTx = 0, lastReport = 0;

bool check(esp_err_t err, const char *step) {
  if (err == ESP_OK) return true;
  Serial.printf("[probe] %s: %s\n", step, esp_err_to_name(err));
  return false;
}

void sent(const uint8_t *, esp_now_send_status_t status) {
  portENTER_CRITICAL(&mux);
  if (status == ESP_NOW_SEND_SUCCESS) ++stats.ok;
  else ++stats.fail;
  portEXIT_CRITICAL(&mux);
}

void received(const uint8_t *mac, const uint8_t *data, int len) {
  portENTER_CRITICAL(&mux);
  ++stats.rx;
  stats.lastLen = len;
  memcpy(stats.lastMac, mac, 6);
  memset(&stats.lastPacket, 0, sizeof(Packet));
  if (data && len == sizeof(Packet) && data[0] == 0x53 &&
      (data[1] == 1 || data[1] == 2)) {
    ++stats.valid;
    memcpy(&stats.lastPacket, data, sizeof(Packet));
    stats.lastPacket.from[MESH_NAME_LEN - 1] = 0;
    stats.lastPacket.text[MESH_TEXT_LEN - 1] = 0;
  }
  portEXIT_CRITICAL(&mux);
}

bool startRadio() {
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) {
    Serial.println("[probe] STA startup failed");
    return false;
  }
  WiFi.disconnect();
  delay(150);
  uint8_t mac[6];
  if (!check(esp_wifi_set_ps(WIFI_PS_NONE), "disable Wi-Fi power save") ||
      !check(esp_wifi_set_promiscuous(false), "disable sniffer") ||
      !check(esp_wifi_set_channel(CHANNEL, WIFI_SECOND_CHAN_NONE), "set channel") ||
      !check(esp_wifi_get_mac(WIFI_IF_STA, mac), "get MAC")) return false;
  snprintf(name, sizeof(name), "Probe-%02X%02X", mac[4], mac[5]);
  Serial.printf("[probe] %s STA MAC %02X:%02X:%02X:%02X:%02X:%02X\n",
      name, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  if (!check(esp_now_init(), "ESP-NOW init") ||
      !check(esp_now_register_send_cb(sent), "send callback") ||
      !check(esp_now_register_recv_cb(received), "receive callback")) return false;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcast, sizeof(broadcast));
  peer.channel = CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  return check(esp_now_add_peer(&peer), "broadcast peer");
}

void report() {
  Stats snap;
  portENTER_CRITICAL(&mux);
  snap = stats;
  portEXIT_CRITICAL(&mux);
  uint8_t channel = 0;
  wifi_second_chan_t secondary;
  check(esp_wifi_get_channel(&channel, &secondary), "read channel");
  Serial.printf("[probe] %s C%u TX OK=%lu Fail=%lu Rejected=%lu RX=%lu Valid=%lu\n",
      name, channel, (unsigned long)snap.ok, (unsigned long)snap.fail,
      (unsigned long)snap.rejected, (unsigned long)snap.rx, (unsigned long)snap.valid);
  if (snap.rx) {
    const uint8_t *m = snap.lastMac;
    Serial.printf("[probe] Last RX %02X:%02X:%02X:%02X:%02X:%02X len=%d from=%s text=%s\n",
        m[0], m[1], m[2], m[3], m[4], m[5], snap.lastLen,
        snap.lastPacket.from, snap.lastPacket.text);
  }
}
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n[probe] PrepperCache ESP-NOW radio-only test");
  ready = startRadio();
  if (!ready) Serial.println("[probe] Initialization failed; reset to retry");
  nextTx = millis() + 1000 + esp_random() % 1000;
}

void loop() {
  if (!ready) {
    Serial.println("[probe] Not initialized; reset to retry");
    delay(3000);
    return;
  }
  const uint32_t now = millis();
  if ((int32_t)(now - nextTx) >= 0) {
    Packet p = {};
    p.magic = 0x53;
    p.ver = 1;
    p.ttl = 1;
    p.rsv = hello ? 1 : 0;
    p.id = esp_random();
    strlcpy(p.from, name, sizeof(p.from));
    if (!hello) strlcpy(p.text, "ESP-NOW radio probe", sizeof(p.text));
    hello = !hello;
    if (!check(esp_now_send(broadcast, reinterpret_cast<const uint8_t *>(&p), sizeof(p)), "send")) {
      portENTER_CRITICAL(&mux);
      ++stats.rejected;
      portEXIT_CRITICAL(&mux);
    }
    nextTx = now + 3500 + esp_random() % 1000;
  }
  if (now - lastReport >= 3000) {
    lastReport = now;
    report();
  }
  delay(10);
}
#endif
