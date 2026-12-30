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

using namespace pocket;
struct Store {
  uint8_t screen=6,deep=5;
  bool light=false,enabled=true,save=true;
  int battery=-1;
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
  bool getBool(const char* key,bool) { return strcmp(key,"lightSleep")==0?light:enabled; }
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
  for (Layout l : {Layout{240,320},Layout{320,480}}) {
    for(int i=1;i<=6;++i)
      assert(l.settingAt(l.top()+(i+1)*l.settingHeight()+l.settingHeight()/2)==i);
    assert(l.settingAt(l.bottom())==-1);
  }
}
