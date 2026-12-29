// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "MeshState.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>

namespace pocket {
class Mesh : public MeshState {
  struct Incoming { uint8_t mac[6]; Frame frame; };
  // Lifetime spans radio restarts. No display, SD or history access in callbacks.
  static QueueHandle_t queue() {
    static QueueHandle_t q=xQueueCreate(12,sizeof(Incoming));
    return q;
  }
  static void received(const uint8_t* mac,const uint8_t* data,int length) {
    if (!mac || !data || length!=sizeof(Frame)) return;
    Incoming item;
    memcpy(item.mac,mac,6);
    memcpy(&item.frame,data,length);
    xQueueSend(queue(),&item,0);
  }
  static QueueHandle_t results() {
    static QueueHandle_t q=xQueueCreate(1,sizeof(esp_now_send_status_t));
    return q;
  }
  static void completed(const uint8_t*,esp_now_send_status_t status) {
    xQueueOverwrite(results(),&status);
  }
  struct Pending { Frame frame; uint32_t due; };
  Pending pending[12]{};
  uint8_t mac[6]{}, broadcast[6]={255,255,255,255,255,255};
  bool active=false,busy=false,local=false;
  uint32_t nextHello=0,lastSend=0,current=0;
  bool transmit(const Frame& f,bool own=false) {
    if (busy || esp_now_send(broadcast,reinterpret_cast<const uint8_t*>(&f),sizeof(f))!=ESP_OK)
      return false;
    busy=true;
    local=own;
    current=f.id;
    return true;
  }
  void schedule(Frame f,uint32_t now) {
    for (auto& slot:pending) if (!slot.frame.magic) {
      slot={f,now+40u+esp_random()%180u};
      return;
    }
  }
  void failed() {
    if (busy && local) for (int i=0;i<messages;i++)
      if (history[i].mine && history[i].frame.id==current) { history[i].failed=true; ++revision; }
  }
public:
  char name[12]{};
  void defaultName() {
    uint8_t address[6]{};
    esp_read_mac(address,ESP_MAC_WIFI_STA);
    snprintf(name,sizeof(name),"PC-%02X%02X%02X",address[3],address[4],address[5]);
  }
  void rename(const char* value) {
    snprintf(name,sizeof(name),"%s",value);
    if (active) nextHello=millis();
  }
  bool on() const { return active; }
  void stop(bool sharing) {
    if (active) {
      esp_now_unregister_recv_cb();
      esp_now_unregister_send_cb();
      esp_now_deinit();
    }
    failed();
    active=busy=false;
    peers=0;
    memset(pending,0,sizeof(pending));
    WiFi.mode(sharing?WIFI_AP:WIFI_OFF);
  }
  bool start(bool sharing) {
    WiFi.persistent(false);
    if (!queue() || !results() || !WiFi.mode(sharing?WIFI_AP_STA:WIFI_STA)) {
      stop(sharing);
      return false;
    }
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();
    xQueueReset(queue());
    xQueueReset(results());
    uint8_t channel=0;
    wifi_second_chan_t secondary;
    if ((!sharing && esp_wifi_set_channel(6,WIFI_SECOND_CHAN_NONE)!=ESP_OK) ||
        esp_wifi_get_channel(&channel,&secondary)!=ESP_OK || channel!=6 ||
        esp_wifi_get_mac(WIFI_IF_STA,mac)!=ESP_OK || esp_now_init()!=ESP_OK) {
      stop(sharing);
      return false;
    }
    active=true;
    if (!name[0]) defaultName();
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr,broadcast,6);
    peer.ifidx=WIFI_IF_STA;
    peer.channel=6;
    if (esp_now_add_peer(&peer)!=ESP_OK || esp_now_register_recv_cb(received)!=ESP_OK ||
        esp_now_register_send_cb(completed)!=ESP_OK) {
      stop(sharing);
      return false;
    }
    nextHello=millis();
    lastSend=nextHello-800;
    return true;
  }
  bool sendMessage(const char* text) {
    uint32_t now=millis();
    if (!active || now-lastSend<800 || !printable(text,sizeof(Frame::text))) return false;
    Frame f=packet(0,esp_random(),name,text);
    if (!transmit(f,true)) return false;
    remember(f);
    log(f,true);
    lastSend=now;
    return true;
  }
  void poll(uint32_t now) {
    if (!active) return;
    expire(now);
    esp_now_send_status_t status;
    if (busy && xQueueReceive(results(),&status,0)) {
      if (status!=ESP_NOW_SEND_SUCCESS) failed();
      busy=false;
    }
    Incoming item;
    for (int i=0;i<4 && xQueueReceive(queue(),&item,0);i++) {
      Frame& f=item.frame;
      if (!memcmp(mac,item.mac,6) || !receive(f,item.mac,now)) continue;
      if (f.kind==0) {
        Frame ack=packet(2,f.id,name);
        remember(ack);
        schedule(ack,now);
      }
      if (prepareRelay(f)) schedule(f,now);
    }
    if (busy) return;
    if (int32_t(now-nextHello)>=0) {
      transmit(packet(1,esp_random(),name));
      nextHello=now+15000+esp_random()%1500;
      return;
    }
    for (auto& slot:pending) if (slot.frame.magic && int32_t(now-slot.due)>=0) {
      transmit(slot.frame);
      slot.frame.magic=0;
      break;
    }
  }
};
}
