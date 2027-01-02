// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/core/MapTouch.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace pocket;
static TouchFrame finger(int ax,int ay,int bx=-1,int by=-1) {
  TouchFrame frame;frame.valid=true;
  frame.add(ax,ay,320,480);
  if(bx>=0) frame.add(bx,by,320,480);
  return frame;
}
int main() {
  // FT6336: two active contacts, event and touch ID bits are not coordinates.
  uint8_t ft[]={2,0x80,25,0x10,90,0,0,0x80,200,0x21,30};
  auto f=decodeFt6336(ft,sizeof(ft));
  assert(f.valid && f.count==2 && f.points[0].x==25 && f.points[0].y==90);
  assert(f.points[1].x==200 && f.points[1].y==286);
  assert(!decodeFt6336(ft,5).valid);
  ft[1]=0x40;
  assert(decodeFt6336(ft,sizeof(ft)).count==1);
  ft[0]=0;
  assert(decodeFt6336(ft,sizeof(ft)).valid && decodeFt6336(ft,sizeof(ft)).count==0);
  // ST7123: active touches and flag bits, unused reports.
  uint8_t st[]={0x80,20,0x40,120,0,0,0,0x81,20,0x41,80,0,0,0,0,1,0,2,0,0,0};
  f=decodeSt7123(st,sizeof(st),3,320,480);
  assert(f.valid && f.count==2 && f.points[0].y==120);
  assert(f.points[1].x==276 && f.points[1].y==336);
  assert(!decodeSt7123(st,7,3,320,480).valid);
  assert(decodeSt7123(nullptr,0,0,320,480).valid);
  for(int width:{240,320}) {
    MapZoomControls c{width,40};
    assert(c.size()>=56 && c.deltaAt(width-1,40)==1);
    assert(c.deltaAt(c.x(),c.y(-1)+c.size()-1)==-1);
    assert(c.deltaAt(c.x()-5,40)==0 && c.deltaAt(width-1,c.y(-1)+c.size()+5)==0);
    MapZoomPress press;
    press.start(1);press.move(c.x()-10,c.y(1)+10,c);assert(press.finish()==1);
    press.start(1);press.move(c.x(),c.y(-1)+10,c);assert(press.finish()==0);
    press.start(-1);press.move(c.x()-30,c.y(-1),c);assert(press.finish()==0);
  }
  MapView view;
  assert(view.load("45.6 -122.5 13 10 19"));
  MapPinch pinch;
  auto a=pinch.update(finger(80,120),view,240,40,264,0);
  assert(!a.consumed);
  a=pinch.update(finger(80,120,160,120),view,240,40,264,10);
  assert(a.consumed && !a.changed);
  WorldPoint before=project(view.center,view.zoom);
  a=pinch.update(finger(65,120,175,120),view,240,40,264,80);
  assert(a.changed && view.zoom==14);
  WorldPoint after=project(view.center,view.zoom);
  // Anchor at midpoint 32 pixels above center.
  assert(std::abs(after.x-before.x*2)<0.001);
  assert(std::abs(after.y-(before.y*2-32))<0.001);
  a=pinch.update(finger(50,130,160,130),view,240,40,264,150);
  assert(a.changed && view.zoom==14);
  auto panned=project(view.center,view.zoom);
  assert(std::abs(panned.x-after.x-15)<0.001 && std::abs(panned.y-after.y+10)<0.001);
  a=pinch.update(finger(70,130,140,130),view,240,40,264,220);
  assert(a.changed && view.zoom==13);
  assert(pinch.update(TouchFrame{},view,240,40,264,230).consumed);
  assert(pinch.update(finger(80,120),view,240,40,264,240).consumed);
  TouchFrame empty;empty.valid=true;
  assert(pinch.update(empty,view,240,40,264,250).consumed && pinch.active());
  assert(pinch.update(empty,view,240,40,264,260).consumed && !pinch.active());
  assert(!pinch.update(finger(80,120),view,240,40,264,270).consumed);
  view.zoom=view.maxZoom;
  assert(!view.scaleAt(1,30,20));
  puts("Touch decoders, zoom controls, midpoint-anchored pinch and release tests passed");
}
