// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include <esp_gattc_api.h>
#include <esp_hidh.h>
#include "../core/KeyboardInput.h"

namespace pocket {
class BleKeyboard {
public:
  struct Device {
    uint8_t address[6]{}, type=0;
    char name[32]{};
    bool valid() const { for (auto b:address) if(b) return true; return false; }
  };
  static constexpr int maxDevices=5;
  bool enabled=false, hideTouch=true;
  Device paired{}, found[maxDevices]{};
  int count=0;
private:
  enum class Kind : uint8_t { Found, ScanDone, Passkey, Auth, Open, Closed, OpenDone };
  struct Event {
    Kind kind;
    Device device;
    uint32_t value;
    Event()=default;
    Event(Kind k,Device d,uint32_t v):kind(k),device(d),value(v) {}
  };
  QueueHandle_t events=nullptr, reports=nullptr;
  bool active=false, scanning=false, opening=false, link=false, authenticated=false;
  bool failed=false, stopping=false, pairAgain=false, forgetting=false;
  uint32_t nextRetry=0, pairingCode=1000000, connectStarted=0;
  Device target{};
  KeyboardInput decoder;
  const char* message="Off";
  static BleKeyboard*& instance() { static BleKeyboard* self=nullptr; return self; }
  void post(const Event& e) {
    // Discovery can be dropped under load; connection state must not be lost.
    xQueueSend(events,&e,e.kind==Kind::Found?0:pdMS_TO_TICKS(100));
  }
  static bool same(const Device& a,const Device& b) { return !memcmp(a.address,b.address,6); }
  static void gap(esp_gap_ble_cb_event_t event,esp_ble_gap_cb_param_t* p) {
    auto* self=instance();
    if (!self) return;
    switch(event) {
      case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
        if (p->scan_param_cmpl.status!=ESP_BT_STATUS_SUCCESS || esp_ble_gap_start_scanning(6)!=ESP_OK)
          self->post({Kind::ScanDone,{},1});
        break;
      case ESP_GAP_BLE_SCAN_START_COMPLETE_EVT:
        if (p->scan_start_cmpl.status!=ESP_BT_STATUS_SUCCESS) self->post({Kind::ScanDone,{},1});
        break;
      case ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT:
        self->post({Kind::ScanDone,{},0}); break;
      case ESP_GAP_BLE_SCAN_RESULT_EVT: {
        auto& r=p->scan_rst;
        if (r.search_evt==ESP_GAP_SEARCH_INQ_CMPL_EVT) { self->post({Kind::ScanDone,{},0}); break; }
        if (r.search_evt!=ESP_GAP_SEARCH_INQ_RES_EVT) break;
        // Look for HID service (0x1812) or keyboard appearance (0x03c1).
        bool hid=false; Device d;
        memcpy(d.address,r.bda,6); d.type=r.ble_addr_type;
        const int bytes=r.adv_data_len+r.scan_rsp_len;
        for (int i=0;i<bytes;) {
          int n=r.ble_adv[i++];
          if (!n) continue;
          if (i+n>bytes) break;
          uint8_t kind=r.ble_adv[i]; const uint8_t* v=r.ble_adv+i+1;
          if (kind==ESP_BLE_AD_TYPE_16SRV_CMPL || kind==ESP_BLE_AD_TYPE_16SRV_PART)
            for (int j=0;j+1<n-1;j+=2) if (v[j]==0x12 && v[j+1]==0x18) hid=true;
          if (kind==ESP_BLE_AD_TYPE_APPEARANCE && n>=3 && v[0]==0xc1 && v[1]==3) hid=true;
          if (kind==ESP_BLE_AD_TYPE_NAME_CMPL || kind==ESP_BLE_AD_TYPE_NAME_SHORT) {
            int len=min(n-1,int(sizeof(d.name)-1));
            for(int j=0;j<len;++j) d.name[j]=v[j]>=32 && v[j]<=126?char(v[j]):'?';
          }
          i+=n;
        }
        if (hid) self->post({Kind::Found,d,0});
        break;
      }
      case ESP_GAP_BLE_SEC_REQ_EVT:
        // No peripheral/server is exposed; the only connection is initiated by Pocket.
        esp_ble_gap_security_rsp(p->ble_security.ble_req.bd_addr,true); break;
      case ESP_GAP_BLE_PASSKEY_NOTIF_EVT:
        self->post({Kind::Passkey,{},p->ble_security.key_notif.passkey}); break;
      case ESP_GAP_BLE_AUTH_CMPL_EVT:
        self->post({Kind::Auth,{},p->ble_security.auth_cmpl.success?1u:0u}); break;
      default: break;
    }
  }
  static void hid(void* arg,esp_event_base_t,int32_t id,void* data) {
    auto* self=static_cast<BleKeyboard*>(arg);
    auto* p=static_cast<esp_hidh_event_data_t*>(data);
    if (id==ESP_HIDH_OPEN_EVENT) {
      size_t n=0; esp_hid_report_item_t* items=nullptr;
      bool supported=false;
      if (p->open.dev && esp_hidh_dev_reports_get(p->open.dev,&n,&items)==ESP_OK)
        for(size_t i=0;i<n;++i)
          if(items[i].usage==ESP_HID_USAGE_KEYBOARD && items[i].report_type==ESP_HID_REPORT_TYPE_INPUT &&
             items[i].value_len==8) supported=true;
      self->post({Kind::Open,{},supported?1u:0u});
    } else if (id==ESP_HIDH_INPUT_EVENT && p->input.usage==ESP_HID_USAGE_KEYBOARD && p->input.length==8) {
      xQueueSend(self->reports,p->input.data,0);
    } else if (id==ESP_HIDH_CLOSE_EVENT) {
      esp_hidh_dev_free(p->close.dev);
      self->post({Kind::Closed,{},0});
    }
  }
  static void openTask(void* arg) {
    auto* self=static_cast<BleKeyboard*>(arg);
    Device d=self->target; // target is immutable until OpenDone
    auto* dev=esp_hidh_dev_open(d.address,ESP_HID_TRANSPORT_BLE,d.type);
    self->post({Kind::OpenDone,{},dev?1u:0u});
    vTaskDelete(nullptr);
  }
  void start() {
    if(active) return;
    message="Bluetooth start failed";
    if(!events) events=xQueueCreate(32,sizeof(Event));
    if(!reports) reports=xQueueCreate(32,8);
    if(!events || !reports) return;
    // Arduino btStart() can wait indefinitely if controller allocation fails.
    esp_bt_controller_config_t controller=BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    if(esp_bt_controller_get_status()==ESP_BT_CONTROLLER_STATUS_IDLE &&
       esp_bt_controller_init(&controller)!=ESP_OK) return;
    if(esp_bt_controller_get_status()!=ESP_BT_CONTROLLER_STATUS_ENABLED &&
       esp_bt_controller_enable(ESP_BT_MODE_BLE)!=ESP_OK) { shutdown(); return; }
    instance()=this;
    if(esp_bluedroid_init()!=ESP_OK || esp_bluedroid_enable()!=ESP_OK ||
       esp_ble_gap_register_callback(gap)!=ESP_OK ||
       esp_ble_gattc_register_callback(esp_hidh_gattc_event_handler)!=ESP_OK) { shutdown(); return; }
    esp_hidh_config_t config{};
    config.callback=hid; config.callback_arg=this; config.event_stack_size=4096;
    if(esp_hidh_init(&config)!=ESP_OK) { shutdown(); return; }
    active=true;
    uint8_t auth=ESP_LE_AUTH_REQ_BOND_MITM, io=ESP_IO_CAP_OUT, size=16;
    uint8_t keys=ESP_BLE_ENC_KEY_MASK|ESP_BLE_ID_KEY_MASK;
    esp_ble_gap_set_security_param(ESP_BLE_SM_AUTHEN_REQ_MODE,&auth,sizeof(auth));
    esp_ble_gap_set_security_param(ESP_BLE_SM_IOCAP_MODE,&io,sizeof(io));
    esp_ble_gap_set_security_param(ESP_BLE_SM_MAX_KEY_SIZE,&size,sizeof(size));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_INIT_KEY,&keys,sizeof(keys));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_RSP_KEY,&keys,sizeof(keys));
    message=paired.valid()?"Looking for saved keyboard":"Ready to pair";
    nextRetry=millis();
  }
  void shutdown() {
    if(active) esp_hidh_deinit();
    if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_ENABLED) esp_bluedroid_disable();
    if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_INITIALIZED) esp_bluedroid_deinit();
    if(esp_bt_controller_get_status()==ESP_BT_CONTROLLER_STATUS_ENABLED) esp_bt_controller_disable();
    if(esp_bt_controller_get_status()==ESP_BT_CONTROLLER_STATUS_INITED) esp_bt_controller_deinit();
    active=false;
    instance()=nullptr;
    if(events) xQueueReset(events);
    if(reports) xQueueReset(reports);
    decoder.reset();
  }
  void disconnect() {
    if(link && !stopping) {
      if(esp_ble_gap_disconnect(target.address)==ESP_OK) stopping=true;
    }
  }
  void connect(const Device& d) {
    if(!active || scanning || opening || link || stopping || !d.valid()) return;
    target=d; failed=false; authenticated=false; pairingCode=1000000;
    decoder.reset(); xQueueReset(reports);
    opening=true; connectStarted=millis(); nextRetry=connectStarted+20000;
    message="Connecting / pairing";
    if(xTaskCreate(openTask,"ble-keyboard",6144,this,2,nullptr)!=pdPASS) {
      opening=false; message="Connection task failed"; nextRetry=millis()+20000;
    }
  }
public:
  bool connected() const { return enabled && link && authenticated && !failed && !stopping; }
  bool busy() const { return scanning || opening || link || stopping; }
  bool blocksSleep() const { return active; }
  bool pairingInProgress() const { return enabled && (scanning || opening || (link && !authenticated && !failed)); }
  bool showTouch() const { return !connected() || !hideTouch; }
  const char* status() const { return message; }
  uint32_t passkey() const { return pairingCode; }
  void load(Preferences& p) {
    enabled=p.getBool("bleKeys",false); hideTouch=p.getBool("bleHide",true);
    if(p.getBytesLength("blePaired")==sizeof(paired)) {
      p.getBytes("blePaired",&paired,sizeof(paired)); paired.name[sizeof(paired.name)-1]=0;
    }
    if(enabled) start();
  }
  void setEnabled(bool value) {
    enabled=value;
    if(value) start();
    else { pairAgain=false; message=active?"Disabling":"Off"; disconnect(); }
  }
  void scan() {
    if(!enabled || !active || opening || stopping || scanning) return;
    if(link) { pairAgain=true; disconnect(); return; }
    count=0; for(auto& d:found) d=Device{}; scanning=true; nextRetry=millis()+30000;
    message="Scanning (6 seconds)";
    esp_ble_scan_params_t p{};
    p.scan_type=BLE_SCAN_TYPE_ACTIVE; p.own_addr_type=BLE_ADDR_TYPE_PUBLIC;
    p.scan_filter_policy=BLE_SCAN_FILTER_ALLOW_ALL;
    p.scan_interval=0x60; p.scan_window=0x30; p.scan_duplicate=BLE_SCAN_DUPLICATE_ENABLE;
    if(esp_ble_gap_set_scan_params(&p)!=ESP_OK) { scanning=false; message="Scan failed"; }
  }
  void select(int i) { if(i>=0 && i<count) connect(found[i]); }
  void reconnect() { if(enabled && active && paired.valid()) connect(paired); }
  void forget(Preferences& p) {
    if(!active || opening || scanning || stopping) return;
    if(!p.remove("blePaired") && p.isKey("blePaired")) { message="Forget not saved"; return; }
    if(active && paired.valid()) esp_ble_remove_bond_device(paired.address);
    paired=Device{}; forgetting=link; disconnect();
    if(!link) message=enabled?"Ready to pair":"Off";
  }
  // All application and preference state is owned by the UI loop.
  bool poll(Preferences& p,bool writable,bool pairingPage) {
    bool changed=false;
    if(!active) return false;
    Event e;
    while(xQueueReceive(events,&e,0)==pdTRUE) {
      changed=true;
      switch(e.kind) {
        case Kind::Found:
          if(scanning) {
            int i=0; while(i<count && !same(found[i],e.device)) ++i;
            if(i<count || count<maxDevices) {
              if(i==count) ++count;
              if(e.device.name[0] || !same(found[i],e.device))
                found[i]=e.device;
            }
          }
          break;
        case Kind::ScanDone: scanning=false; message=e.value?"Scan failed":count?"Select a keyboard":"No HID devices found"; break;
        case Kind::Passkey: pairingCode=e.value; message="Type code on keyboard"; break;
        case Kind::Auth: authenticated=e.value; if(!e.value) { failed=true; message="Pairing failed"; } break;
        case Kind::Open: link=true; if(!e.value) { failed=true; message="Unsupported HID report"; } break;
        case Kind::OpenDone:
          opening=false;
          if(!e.value) { failed=true; if(!link) stopping=false; message="Could not connect"; nextRetry=millis()+20000; }
          break;
        case Kind::Closed:
          link=authenticated=stopping=false; pairingCode=1000000;
          decoder.reset(); xQueueReset(reports);
          if(!failed) message=forgetting?"Ready to pair":"Disconnected";
          if(failed && !same(paired,target)) esp_ble_remove_bond_device(target.address);
          forgetting=false; nextRetry=millis()+15000;
          break;
      }
    }
    if((opening || link) && !authenticated && millis()-connectStarted>45000 && !failed) {
      failed=true; message="Pairing timed out"; changed=true;
    }
    if(link && !opening && (failed || !enabled || forgetting)) disconnect();
    // The SDK open call may still be waiting for pairing when disabled.
    if(opening && (!enabled || failed) && !stopping &&
       esp_ble_gap_disconnect(target.address)==ESP_OK) stopping=true;
    if(connected() && !opening) {
      pairingCode=1000000;
      if(strcmp(message,"Connected") && strcmp(message,"Connected; not saved")) {
        message="Connected"; changed=true;
        if(!same(paired,target) || paired.type!=target.type) {
          if(writable && p.putBytes("blePaired",&target,sizeof(target))==sizeof(target)) {
            if(paired.valid() && !same(paired,target)) esp_ble_remove_bond_device(paired.address);
            paired=target;
          } else message="Connected; not saved";
        }
      }
    }
    if(!enabled && !busy()) { shutdown(); message="Off"; return true; }
    if(enabled && pairAgain && !busy()) { pairAgain=false; scan(); changed=true; }
    if(enabled && !pairingPage && !busy() && paired.valid() && int32_t(millis()-nextRetry)>=0) {
      connect(paired); changed=true;
    }
    return changed;
  }
  template<class Emit> void input(Emit emit) {
    if(!reports) return;
    uint8_t data[8];
    while(xQueueReceive(reports,data,0)==pdTRUE)
      if(connected()) decoder.report(data,sizeof(data),emit);
  }
};
}
