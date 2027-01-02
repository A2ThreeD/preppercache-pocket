// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/GpsPreferences.h"
#include <cassert>
#include <cstring>
using namespace pocket;
struct Store {
  bool fitted=true,on=true,hasFitted=false,failOn=false,failFitted=false;
  bool getBool(const char* key,bool fallback) {
    assert(!strcmp(key,"gpsFitted"));
    return hasFitted?fitted:fallback;
  }
  int putBool(const char* key,bool value) {
    if(!strcmp(key,"gpsOn")) { if(failOn) return 0; on=value; return 1; }
    assert(!strcmp(key,"gpsFitted"));
    if(failFitted) return 0;
    fitted=value; hasFitted=true; return 1;
  }
};
int main() {
  Store s;
  assert(gpsInstalledSetting(s));
  assert(saveGpsInstalled(s,false));
  assert(!gpsInstalledSetting(s));
  s.failOn=true;
  assert(!saveGpsInstalled(s,true));
  assert(!gpsInstalledSetting(s));
  s.failOn=false; s.failFitted=true;
  assert(!saveGpsInstalled(s,true));
  assert(!s.on && !gpsInstalledSetting(s));
  s.failFitted=false; s.on=true;
  assert(saveGpsInstalled(s,true));
  assert(gpsInstalledSetting(s) && !s.on);
}
