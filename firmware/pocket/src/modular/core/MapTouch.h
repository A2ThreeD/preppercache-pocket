// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../../touch_points.h"
#include <cstdlib>
#include "../services/Geo.h"

namespace pocket {
// Match the drawn controls to a generous contiguous touch area.
struct MapZoomControls {
  int width,top,buttonSize;
  MapZoomControls(int w,int t,int b=0):width(w),top(t),buttonSize(b) {}
  int size() const { return buttonSize?buttonSize:width<=240?56:64; }
  int x() const { return width-size()-5; }
  int y(int delta) const { return top+5+(delta<0?size()+4:0); }
  int deltaAt(int px,int py) const {
    if(px<x()-4 || px>=width || py<top || py>=y(-1)+size()+5) return 0;
    return py<y(-1)-2?1:-1;
  }
};

// Capture zoom-button taps independently of the general scroll gesture.
// A finger may drift a little without losing the tap; dragging into the other
// button or away from the original target cancels it.
class MapZoomPress {
  int delta=0;
  bool cancelled=false;
public:
  bool active() const { return delta!=0; }
  void start(int d) {delta=d;cancelled=false;}
  void move(int x,int y,const MapZoomControls& controls) {
    if(!delta) return;
    int hit=controls.deltaAt(x,y);
    if(hit && hit!=delta) cancelled=true;
    if(x<controls.x()-20 || y<controls.y(delta)-20 || y>controls.y(delta)+controls.size()+20) cancelled=true;
  }
  int finish() {int result=cancelled?0:delta;reset();return result;}
  void reset() {delta=0;cancelled=false;}
};

class MapPinch {
  bool captured=false,tracking=false;
  unsigned emptySamples=0;
  int lastX=0,lastY=0;
  double distance=0;
  uint32_t lastFrame=0;
public:
  struct Result {
    bool consumed,changed;
    Result(bool c=false,bool m=false):consumed(c),changed(m) {}
  };
  void reset() {captured=tracking=false;emptySamples=0;distance=0;}
  bool active() const {return captured;}
  Result update(const TouchFrame& frame,MapView& view,int width,int top,int bottom,uint32_t now) {
    if(!captured && frame.count<2) return {};
    if(!captured) {captured=true;tracking=false;emptySamples=0;}
    // Ignore short bus failures. After one finger lifts, consume the remainder
    // until both are released; never turn that finger into a tap or pan.
    if(!frame.valid) return {true,false};
    if(!frame.count) {
      if(++emptySamples>=2) reset();
      return {true,false};
    }
    emptySamples=0;
    if(frame.count<2) {tracking=false;return {true,false};}
    auto a=frame.points[0],b=frame.points[1];
    int mx=(int(a.x)+b.x)/2,my=(int(a.y)+b.y)/2;
    double separation=std::hypot(double(a.x)-b.x,double(a.y)-b.y);
    if(!tracking) {
      if(!view.ready || a.y<top || b.y<top || a.y>=bottom || b.y>=bottom || separation<18) return {true,false};
      tracking=true;distance=separation;lastX=mx;lastY=my;lastFrame=now;
      return {true,false};
    }
    if(now-lastFrame<60 || separation<12) return {true,false};
    int delta=0;
    // Discrete map zooms, with a relative and absolute threshold against jitter.
    if(separation>=distance*1.35 && separation-distance>=12) delta=1;
    else if(separation<=distance/1.35 && distance-separation>=12) delta=-1;
    int dx=mx-lastX,dy=my-lastY;
    bool pan=std::abs(dx)+std::abs(dy)>=4 || (delta && (dx||dy));
    if(pan) {view.pan(dx,dy);lastX=mx;lastY=my;}
    bool scaled=delta && view.scaleAt(delta,mx-width/2,my-(top+bottom)/2);
    if(delta) distance=separation;
    if(pan || scaled) lastFrame=now;
    return {true,pan||scaled};
  }
};
}
