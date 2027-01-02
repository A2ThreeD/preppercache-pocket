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
enum class Profile : uint8_t { Custom, Maximum, Balanced, Performance };
struct Preset {
  const char* name;
  uint8_t mhz, brightness, screen, deepDelay;
  bool sleep;
  uint32_t dimMs;
};
constexpr Preset presets[]={
  {"Custom",240,0,0,0,false,0},
  {"Max battery",80,64,1,0,true,10000},
  {"Balanced",160,115,2,2,true,30000},
  {"Performance",240,255,4,1,false,0}
};
constexpr unsigned profileCount=sizeof(presets)/sizeof(*presets);
struct PowerSettings {
  Profile profile=Profile::Custom;
  const Preset& preset() const { return presets[static_cast<uint8_t>(profile)]; }
  bool continuousGps() const { return profile==Profile::Custom || profile==Profile::Performance; }
  bool receiveGps(bool visible,bool locationPage,uint32_t now,bool switched=false) const {
    // A switched receiver needs enough uninterrupted time to acquire a fix.
    return continuousGps() || (visible && (locationPage ||
           (profile==Profile::Balanced && (switched || now%60000u<10000u))));
  }
  bool dimDue(uint32_t elapsed) const {
    return preset().dimMs && screenMs() && elapsed>=preset().dimMs;
  }
  void select(Profile choice,bool supported,uint8_t& level) {
    profile=choice;
    if(choice==Profile::Custom) return; // Caller restores the saved manual settings.
    level=preset().brightness;
    screen=preset().screen;
    deepDelay=preset().deepDelay;
    light=deep=supported && preset().sleep;
  }
  // Keep the original manual settings separate. One NVS write commits all
  // adjustments to the active preset, including its identity.
  template<class Store> bool saveProfile(Store& store,uint8_t level) const {
    uint8_t data[]={static_cast<uint8_t>(profile),level,screen,deepDelay,uint8_t(light),uint8_t(deep)};
    return store.putBytes("profileV1",data,sizeof(data))==sizeof(data);
  }
  template<class Store> void restoreProfile(Store& store,bool supported,uint8_t& level) {
    uint8_t data[6];
    if(!store.isKey("profileV1") || store.getBytes("profileV1",data,sizeof(data))!=sizeof(data)
       || !data[0] || data[0]>=profileCount || data[1]<30 ||
       data[2]>=sizeof(screenOptions)/sizeof(*screenOptions) ||
       data[3]>=sizeof(deepOptions)/sizeof(*deepOptions) || data[4]>1 || data[5]>1) return;
    profile=Profile(data[0]);
    level=data[1];
    screen=data[2];
    deepDelay=data[3];
    light=supported && data[4];
    deep=supported && data[5];
  }
  BatteryType batteryType=BatteryType::LithiumIon;
  uint8_t screen=1, deepDelay=1;
  bool light=true, deep=true, touchDeep=true;
  explicit PowerSettings(bool touchWake=true):screen(touchWake?1:3),light(touchWake),deep(touchWake) {}
  template<class Store> void load(Store& store,bool touchWake) {
    uint8_t s=store.getUChar("screenTime",screen),d=store.getUChar("deepTime",deepDelay);
    if(s<sizeof(screenOptions)/sizeof(*screenOptions)) screen=s;
    if(d<sizeof(deepOptions)/sizeof(*deepOptions)) deepDelay=d;
    uint8_t b=store.getUChar("batteryType",static_cast<uint8_t>(batteryType));
    if(b<sizeof(batteryTypeLabels)/sizeof(*batteryTypeLabels)) batteryType=static_cast<BatteryType>(b);
    light=touchWake && store.getBool("lightSleep",light);
    deep=touchWake && store.getBool("deepSleep",deep);
    touchDeep=store.getBool("touchDeep",true);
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
