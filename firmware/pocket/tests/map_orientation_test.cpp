// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/ui/MapOrientation.h"
#include "../src/modular/core/MapTouch.h"
#include <cassert>
#include <vector>
using namespace pocket;

int main() {
  for(auto dimensions:{TouchPoint(240,320),TouchPoint(320,480)}) {
    int pw=dimensions.x,ph=dimensions.y;
    for(bool rotate:{false,true}) for(bool immersive:{false,true}) {
      MapOrientation o(pw,ph,rotate,immersive);
      assert(o.width()==(rotate?ph:pw) && o.height()==(rotate?pw:ph));
      assert(o.top()==(immersive?0:o.headerHeight()));
      assert(o.bottom()==o.height()-o.dockHeight());
      MapZoomControls controls(o.width(),o.top(),o.zoomSize());
      assert(controls.y(-1)+controls.size()<=o.bottom());
      for(int i=0;i<6;++i) {
        int x=(2*i+1)*o.width()/12;
        assert(o.dockAt(x,o.bottom()+1)==i);
        assert(o.dockAt(x,o.bottom()-1)==-1);
        auto physical=o.physical({uint16_t(x),uint16_t(o.bottom()+1)});
        auto logical=o.logical(physical);
        assert(o.dockAt(logical.x,logical.y)==i);
      }
      TouchFrame input;input.valid=true;
      input.add(0,0,pw,ph);input.add(pw-1,ph-1,pw,ph);
      auto output=o.logical(input);
      assert(output.valid && output.count==2);
      assert(output.points[0].x==0 && output.points[0].y==(rotate?pw-1:0));
      assert(output.points[1].x==(rotate?ph-1:pw-1) && output.points[1].y==(rotate?0:ph-1));
      TouchFrame bad;assert(!o.logical(bad).valid);
      // One physical pixel for every logical pixel; no transposition, mirror
      // or off-by-one ambiguity between rendered controls and touch input.
      for(int y=0;y<o.height();++y) for(int x=0;x<o.width();++x) {
        TouchPoint p{uint16_t(x),uint16_t(y)};
        auto q=o.physical(p),r=o.logical(q);
        assert(q.x<pw && q.y<ph && r.x==x && r.y==y);
      }
      if(rotate) {
        std::vector<uint16_t> frame(pw*ph),lcd(pw*ph,0);
        for(size_t i=0;i<frame.size();++i) frame[i]=uint16_t((i*37+13)%65521);
        o.rotateToPortrait(frame.data(),lcd.data());
        for(int y=0;y<ph;++y) for(int x=0;x<pw;++x) {
          auto q=o.logical(TouchPoint{uint16_t(x),uint16_t(y)});
          assert(lcd[y*pw+x]==frame[q.y*ph+q.x]);
        }
      }
      // A standard pinch on the logical screen must have the same effect
      // after both contacts have gone through the physical touch transform.
      MapView v;assert(v.load("45.6 -122.5 12 8 16"));
      MapPinch pinch;
      int cx=o.width()/2,cy=(o.top()+o.bottom())/2;
      auto pair=[&](int radius) {
        TouchFrame f;f.valid=true;
        auto a=o.physical({uint16_t(cx-radius),uint16_t(cy)});
        auto b=o.physical({uint16_t(cx+radius),uint16_t(cy)});
        f.add(a.x,a.y,pw,ph);f.add(b.x,b.y,pw,ph);
        return o.logical(f);
      };
      assert(pinch.update(pair(22),v,o.width(),o.top(),o.bottom(),100).consumed);
      auto scaled=pinch.update(pair(36),v,o.width(),o.top(),o.bottom(),200);
      assert(scaled.changed && v.zoom==13);
    }
  }
  puts("Map orientation, full-screen geometry, dock, RGB565 transpose and pinch tests passed");
}
