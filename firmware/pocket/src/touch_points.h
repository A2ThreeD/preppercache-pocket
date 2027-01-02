// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace pocket {
struct TouchPoint {
  uint16_t x,y;
  TouchPoint(uint16_t px=0,uint16_t py=0):x(px),y(py) {}
};
struct TouchFrame {
  TouchPoint points[2]{};
  uint8_t count=0;
  bool valid=false; // Distinguish a successful empty sample from a bus error.
  void add(uint16_t x,uint16_t y,uint16_t width,uint16_t height) {
    if(count<2 && x<width && y<height) points[count++]={x,y};
  }
};

// FT6336: TD_STATUS at 0x02, four position bytes per point, six-byte stride.
inline TouchFrame decodeFt6336(const uint8_t* bytes,size_t size) {
  TouchFrame frame;
  if(!bytes || size<5) return frame;
  unsigned count=bytes[0]&0x0f;
  if(count>2 || (count==2 && size<11)) return frame;
  frame.valid=true;
  for(unsigned i=0;i<count;++i) {
    const auto* p=bytes+1+6*i;
    unsigned event=p[0]>>6;
    if(event==1 || event==3) continue; // lift or reserved event
    frame.add(uint16_t((p[0]&0x0f)<<8)|p[1],uint16_t((p[2]&0x0f)<<8)|p[3],240,320);
  }
  return frame;
}

// ST7123: seven-byte reports; bit 7 of first byte marks an active touch.
inline TouchFrame decodeSt7123(const uint8_t* bytes,size_t size,unsigned count,uint16_t width,uint16_t height) {
  TouchFrame frame;
  if(count>10 || (count && (!bytes || size<count*7))) return frame;
  frame.valid=true;
  for(unsigned i=0;i<count;++i) {
    const auto* p=bytes+7*i;
    if(!(p[0]&0x80)) continue;
    frame.add(uint16_t((p[0]&0x3f)<<8)|p[1],uint16_t((p[2]&0x3f)<<8)|p[3],width,height);
  }
  return frame;
}
}
