// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

namespace pocket {
struct SleepOption { uint32_t ms; const char* label; };
constexpr SleepOption screenOptions[]={{15000,"15 sec"},{30000,"30 sec"},{60000,"1 min"},{120000,"2 min"},{300000,"5 min"},{600000,"10 min"},{0,"Never"}};
constexpr SleepOption deepOptions[]={{30000,"30 sec"},{60000,"1 min"},{120000,"2 min"},{300000,"5 min"},{600000,"10 min"},{1800000,"30 min"}};
// Persist explicit values; retain Li-ion as the default for existing devices.
enum class BatteryType : uint8_t { AlkalineAA=0, NiMHAA=1, LithiumAA=2, LithiumIon=3 };
constexpr const char* batteryTypeLabels[]={"Alkaline AA","NiMH AA","Lithium AA","Lithium Ion"};
struct PowerSettings {
  BatteryType batteryType=BatteryType::LithiumIon;
  uint8_t screen=1, deepDelay=1;
  bool light=true, deep=true;
  explicit PowerSettings(bool touchWake=true):screen(touchWake?1:3),light(touchWake),deep(touchWake) {}
  template<class Store> void load(Store& store,bool touchWake) {
    uint8_t s=store.getUChar("screenTime",screen),d=store.getUChar("deepTime",deepDelay);
    if(s<sizeof(screenOptions)/sizeof(*screenOptions)) screen=s;
    if(d<sizeof(deepOptions)/sizeof(*deepOptions)) deepDelay=d;
    uint8_t b=store.getUChar("batteryType",static_cast<uint8_t>(batteryType));
    if(b<sizeof(batteryTypeLabels)/sizeof(*batteryTypeLabels)) batteryType=static_cast<BatteryType>(b);
    light=touchWake && store.getBool("lightSleep",light);
    deep=touchWake && store.getBool("deepSleep",deep);
  }
  bool batteryMonitoring() const { return batteryType==BatteryType::LithiumIon; }
  const char* batteryLabel() const { return batteryTypeLabels[static_cast<uint8_t>(batteryType)]; }
  BatteryType nextBatteryType() const {
    return static_cast<BatteryType>((static_cast<uint8_t>(batteryType)+1)%(sizeof(batteryTypeLabels)/sizeof(*batteryTypeLabels)));
  }
  template<class Store> bool cycleBatteryType(Store& store) {
    BatteryType next=nextBatteryType();
    if(!store.putUChar("batteryType",static_cast<uint8_t>(next))) return false;
    batteryType=next;
    return true;
  }
  uint32_t screenMs() const { return screenOptions[screen].ms; }
  uint32_t deepMs() const { return deepOptions[deepDelay].ms; }
  uint8_t nextScreen() const { return (screen+1)%(sizeof(screenOptions)/sizeof(*screenOptions)); }
  uint8_t nextDeep() const { return (deepDelay+1)%(sizeof(deepOptions)/sizeof(*deepOptions)); }
  // Deep sleep is timed from blanking, not from the last touch.
  bool deepDue(uint32_t blankMs,bool permitted) const { return permitted && deep && blankMs>=deepMs(); }
};
}
