// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/apps/flashlight/Flashlight.h"
#include "../src/modular/core/Navigation.h"
#include <cassert>
#include <initializer_list>

using namespace pocket;

struct Panel {
  uint8_t level;
  bool inverted;
  void brightness(uint8_t value) { level=value; }
  void invert(bool value) { inverted=value; }
};

int main() {
  Flashlight light;
  for (bool inverse:{true,false}) for (int prior:{30,123,255}) {
    Panel panel{uint8_t(prior),inverse};
    for (auto mode:{Flashlight::Red,Flashlight::SOS,Flashlight::White}) {
      light.enter(panel,0);
      assert(light.mode()==Flashlight::White && light.lit());
      light.select(mode,10);
      assert(light.mode()==mode && light.lit());
      assert(light.update(230)==(mode==Flashlight::SOS));
      assert(panel.level==255 && !panel.inverted);
      light.exit(panel,prior,inverse);
      assert(panel.level==prior && panel.inverted==inverse);
    }
  }
  // Check every edge of two complete transmissions across millis() rollover.
  uint32_t now=UINT32_MAX-350;
  light.select(Flashlight::SOS,now);
  for (int repeat=0;repeat<2;++repeat) {
    for (int letter=0;letter<3;++letter) {
      for (int pulse=0;pulse<3;++pulse) {
        now+=letter==1?660:220;
        assert(!light.update(now-1) && light.lit());
        assert(light.update(now) && !light.lit());
        now+=pulse<2?220:letter<2?660:1540;
        assert(!light.update(now-1) && !light.lit());
        assert(light.update(now) && light.lit());
      }
    }
  }
  light.update(now+230);
  light.select(Flashlight::Red,now+240);
  assert(light.lit() && !light.update(now+50000));
  Idle idle;
  assert(idle.update(150000,false,true) && !idle.asleep());
  assert(idle.update(150001,false,false) && !idle.asleep());
  assert(!idle.update(270000,false,false) && idle.asleep());
}
