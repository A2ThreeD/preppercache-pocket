// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/ui/MapPanReuse.h"
#include <cassert>
using namespace pocket;
int main() {
  for(int dx=-9;dx<=9;++dx) for(int dy=-6;dy<=6;++dy) {
    MapPanReuse p;assert(p.plan(10,7,dx,dy));
    assert(p.overlap.w==10-std::abs(dx) && p.overlap.h==7-std::abs(dy));
    for(int y=0;y<7;++y) for(int x=0;x<10;++x) {
      int count=p.overlap.intersects(x,y,x+1,y+1);
      for(int i=0;i<p.count;++i) count+=p.strips[i].intersects(x,y,x+1,y+1);
      assert(count==1);
      if(p.overlap.intersects(x,y,x+1,y+1)) assert(x-dx>=0 && x-dx<10 && y-dy>=0 && y-dy<7);
    }
  }
  MapPanReuse p;assert(!p.plan(10,7,10,0));assert(!p.plan(10,7,0,-7));
}
