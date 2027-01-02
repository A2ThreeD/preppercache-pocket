// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/core/Navigation.h"
#include "../src/modular/core/PowerSettings.h"
#include "../src/modular/ui/Layout.h"
#include <cassert>
#include <cstring>
#include <initializer_list>

#define BOARD_HOSYOND_S3_28 1
#define POCKET_NEXT 1
#include "../src/config.h"
static_assert(PIN_GPS_RX==44 && PIN_GPS_TX==43,"2.8-inch P2 UART pin mapping");
static_assert(PIN_GPS_POWER==2,"2.8-inch GPS power switch on IO2");

using namespace pocket;
struct Store {
  uint8_t screen=6,deep=5;
  bool light=false,enabled=true,save=true,touchDeep=true;
  int battery=-1;
  uint8_t snapshot[6]={};
  bool present=false;
  bool isKey(const char* key) { return !strcmp(key,"profileV1") && present; }
  size_t putBytes(const char* key,const void* data,size_t len) {
    assert(!strcmp(key,"profileV1") && len==sizeof(snapshot));
    if(!save) return 0;
    present=true;
    memcpy(snapshot,data,len);
    return len;
  }
  size_t getBytes(const char* key,void* data,size_t len) {
    assert(isKey(key) && len==sizeof(snapshot));
    memcpy(data,snapshot,len);
    return len;
  }
  uint8_t getUChar(const char* key,uint8_t fallback) {
    if(strcmp(key,"screenTime")==0) return screen;
    if(strcmp(key,"deepTime")==0) return deep;
    return battery<0?fallback:static_cast<uint8_t>(battery);
  }
  size_t putUChar(const char* key,uint8_t value) {
    assert(strcmp(key,"batteryType")==0);
    if(!save) return 0;
    battery=value;
    return 1;
  }
  bool getBool(const char* key,bool) { return !strcmp(key,"touchDeep")?touchDeep:!strcmp(key,"lightSleep")?light:enabled; }
};
int main() {
  PowerSettings power;
  assert(power.screenMs()==30000 && power.deepMs()==60000 && power.light && power.deep);
  PowerSettings large(false);
  assert(large.screenMs()==120000 && !large.light && !large.deep);
  Idle idle;
  idle.reset(5000);
  assert(idle.update(34999,false,false,power.screenMs()));
  assert(!idle.update(35000,false,false,power.screenMs()) && idle.asleep());
  assert(idle.blankMs(94999)==59999 && !power.deepDue(idle.blankMs(94999),true));
  assert(power.deepDue(idle.blankMs(95000),true));
  assert(!power.deepDue(idle.blankMs(95000),false));
  power.deep=false;
  assert(!power.deepDue(idle.blankMs(100000),true));
  idle.wake(100000);
  assert(!idle.update(100001,true,false,power.screenMs()));
  assert(idle.update(100002,false,false,power.screenMs()) && !idle.asleep());
  assert(idle.update(999999,false,false,0)); // Never.
  assert(idle.update(1000000,false,true,15000)); // Flashlight.
  idle.reset(0xfffffff0);
  assert(idle.update(0x10,false,false,15000));
  assert(!idle.update(0xfffffff0u+15000u,false,false,15000));
  Store store;
  power.load(store,true);
  assert(power.touchDeep);
  store.touchDeep=false;
  PowerSettings touchOff;
  touchOff.load(store,true);
  assert(!touchOff.touchDeep);
  uint8_t testLevel=100;
  touchOff.select(Profile::Balanced,true,testLevel);
  assert(!touchOff.touchDeep); // Profile changes must not re-enable touch wake.
  store.touchDeep=true;
  assert(power.screenMs()==0 && power.deepMs()==1800000 && !power.light && power.deep);
  assert(power.nextScreen()==0 && power.nextDeep()==0);
  large.load(store,false);
  assert(large.screenMs()==0 && !large.light && !large.deep);
  store.screen=255; store.deep=255;
  PowerSettings fresh;
  fresh.load(store,true);
  assert(fresh.screenMs()==30000 && fresh.deepMs()==60000);
  assert(fresh.batteryMonitoring());
  assert(!strcmp(fresh.batteryLabel(),"Lithium Ion"));
  const char* types[]={"Alkaline AA","NiMH AA","Lithium AA","Lithium Ion"};
  for (int i=0;i<4;++i) {
    assert(fresh.cycleBatteryType(store));
    assert(store.battery==i);
    assert(!strcmp(fresh.batteryLabel(),types[i]));
    assert(fresh.batteryMonitoring()==(i==3));
    PowerSettings restored(false);
    restored.load(store,false);
    assert(restored.batteryType==fresh.batteryType);
    assert(restored.batteryMonitoring()==(i==3));
  }
  store.save=false;
  assert(!fresh.cycleBatteryType(store) && fresh.batteryMonitoring());
  store.battery=255;
  PowerSettings invalid;
  invalid.load(store,true);
  assert(invalid.batteryMonitoring());
  Store profiles;
  uint8_t level=90;
  PowerSettings chosen;
  chosen.restoreProfile(profiles,true,level);
  assert(chosen.profile==Profile::Custom && level==90 && chosen.continuousGps());
  chosen.select(Profile::Maximum,true,level);
  assert(level==64 && chosen.preset().mhz==80 && chosen.screenMs()==30000);
  assert(chosen.light && chosen.deep && chosen.deepMs()==30000);
  assert(!chosen.dimDue(9999) && chosen.dimDue(10000));
  assert(!chosen.receiveGps(true,false,0) && chosen.receiveGps(true,true,0));
  assert(!chosen.receiveGps(false,true,0));
  assert(!chosen.receiveGps(true,false,0,true) && chosen.receiveGps(true,true,0,true));
  assert(!chosen.receiveGps(false,true,0,true));
  chosen.select(Profile::Balanced,true,level);
  assert(level==115 && chosen.preset().mhz==160 && chosen.screenMs()==60000);
  assert(chosen.light && chosen.deep && chosen.deepMs()==120000);
  assert(!chosen.dimDue(29999) && chosen.dimDue(30000));
  assert(chosen.receiveGps(true,false,69999) && !chosen.receiveGps(true,false,70000));
  assert(!chosen.receiveGps(false,false,60000) && chosen.receiveGps(true,true,70000));
  assert(chosen.receiveGps(true,false,70000,true) && !chosen.receiveGps(false,true,70000,true));
  chosen.screen=6;
  assert(!chosen.dimDue(999999));
  assert(chosen.saveProfile(profiles,130));
  PowerSettings reboot;
  reboot.restoreProfile(profiles,true,level);
  assert(reboot.profile==Profile::Balanced && reboot.screenMs()==0 && level==130 && reboot.light);
  large.restoreProfile(profiles,false,level);
  assert(!large.light && !large.deep);
  chosen.select(Profile::Performance,true,level);
  assert(level==255 && chosen.preset().mhz==240 && chosen.screenMs()==300000);
  assert(!chosen.deep && !chosen.light && !chosen.dimDue(999999) && chosen.receiveGps(false,false,0));
  profiles.save=false;
  assert(!chosen.saveProfile(profiles,level));
  assert(profiles.snapshot[0]==uint8_t(Profile::Balanced));
  profiles.snapshot[2]=255;
  PowerSettings fallback;
  fallback.restoreProfile(profiles,true,level);
  assert(fallback.profile==Profile::Custom && fallback.screenMs()==30000);
  profiles.save=true;
  assert(fallback.saveProfile(profiles,90));
  PowerSettings manual;
  manual.load(profiles,true);
  manual.restoreProfile(profiles,true,level);
  assert(manual.profile==Profile::Custom && manual.screenMs()==0 && manual.deepMs()==1800000);
  for (Layout l : {Layout{240,320},Layout{320,480}}) {
    assert(l.footerAt(5*l.width/8)==Layout::Next);
    for(int size=0;size<3;++size) {
      assert(l.noteRows(true,size)>=1);
      assert(l.noteColumns(size)*l.noteCell(size)+24<=l.width);
      assert(l.noteTop()+l.noteRows(true,size)*l.noteLine(size)<=l.keyboardTop());
    }
    for(int i=0;i<=6;++i)
      assert(l.settingAt(l.top()+(i+1)*l.settingHeight()+l.settingHeight()/2)==i);
    assert(l.settingAt(l.bottom())==-1);
  }
}
