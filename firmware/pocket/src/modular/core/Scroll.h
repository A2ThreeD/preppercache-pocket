// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <math.h>
#include <stdlib.h>

namespace pocket {
// Page numbers and continuous drags share an origin. Keep a short final
// page filled by retaining the preceding rows.
struct ScrollRange {
  int count, rows, step;
  int span() const { return rows*step; }
  int limit() const { return count>rows ? (count-rows)*step : 0; }
  int clamp(int px) const { return px<0?0:px>limit()?limit():px; }
  int pageAt(int px) const {
    return px && px==limit() ? (count-1)/rows : px/span();
  }
  int indexAt(int px,int y) const {
    return y<0 || y>=span() ? -1 : (px+y)/step;
  }
};

class ScrollGesture {
  enum Axis { Pending, Vertical, Horizontal, Cancelled } axis=Pending;
  int originX=0,originY=0,lastX=0,lastY=0;
  uint32_t moved=0,frame=0;
  float speed=0,remainder=0;
  bool stopped=false;
public:
  int x() const { return originX; }
  int y() const { return originY; }
  bool tap() const { return axis==Pending && !stopped; }
  bool moving() const { return speed!=0; }
  void stop() { speed=remainder=0; }
  void begin(int x,int y,uint32_t now) {
    stopped=moving();
    stop();
    originX=lastX=x;
    originY=lastY=y;
    moved=now;
    axis=Pending;
  }
  int move(int x,int y,uint32_t now) {
    lastX=x;
    int dx=abs(x-originX),dy=abs(y-originY);
    if (axis==Pending) {
      if (dx<10 && dy<10) return 0;
      if (dy*2>=dx*3) axis=Vertical;
      else if (dx*2>=dy*3) axis=Horizontal;
      else axis=Cancelled;
    }
    if (axis!=Vertical || y==lastY) return 0;
    int delta=lastY-y;
    uint32_t dt=now-moved;
    float sample=float(delta)/(dt<8?8:dt);
    if (dt>100 || sample*speed<0) speed=0;
    speed=0.4f*speed+0.6f*sample;
    if (speed>1.6f) speed=1.6f;
    if (speed< -1.6f) speed=-1.6f;
    moved=now;
    lastY=y;
    return delta;
  }
  int release(uint32_t now,bool momentum,int width) {
    frame=now;
    if (!momentum || axis!=Vertical || now-moved>80 || fabsf(speed)<0.16f) stop();
    if (axis!=Horizontal || abs(lastX-originX)<width/6) return 0;
    return lastX<originX?1:-1;
  }
  int coast(uint32_t now) {
    uint32_t dt=now-frame;
    if (!moving() || dt<16) return 0;
    frame=now;
    if (dt>150) { stop(); return 0; }
    float decay=0.0028f*dt;
    float next=fabsf(speed)<=decay?0:speed+(speed<0?decay:-decay);
    remainder+=(speed+next)*0.5f*dt;
    int delta=int(remainder);
    remainder-=delta;
    speed=next;
    return delta;
  }
};
}
