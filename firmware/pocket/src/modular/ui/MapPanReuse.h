// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cstdlib>

namespace pocket {
struct MapRenderRect {
  int x=0,y=0,w=0,h=0;
  MapRenderRect()=default;
  MapRenderRect(int a,int b,int c,int d):x(a),y(b),w(c),h(d) {}
  bool valid() const {return w>0 && h>0;}
  bool intersects(int left,int top,int right,int bottom) const {
    return valid() && left<x+w && right>x && top<y+h && bottom>y;
  }
};
struct MapPanReuse {
  MapRenderRect overlap,strips[2];
  int count=0;
  // dx/dy are movement of the old map pixels in the new viewport.
  bool plan(int width,int height,int dx,int dy) {
    *this={};
    if(width<=0 || height<=0 || dx<=-width || dx>=width || dy<=-height || dy>=height) return false;
    overlap={std::max(0,dx),std::max(0,dy),width-std::abs(dx),height-std::abs(dy)};
    if(dx) strips[count++]={dx>0?0:width+dx,0,std::abs(dx),height};
    if(dy) strips[count++]={overlap.x,dy>0?0:height+dy,overlap.w,std::abs(dy)};
    return true;
  }
};
}
