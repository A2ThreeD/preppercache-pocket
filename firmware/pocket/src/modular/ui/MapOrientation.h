// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../../touch_points.h"
#include <stdint.h>

namespace pocket {
// Logical map coordinates, while the LCD always accepts portrait RGB565 rows.
// In landscape, physical (x,y) maps to logical (y, portraitWidth-1-x).
struct MapOrientation {
  int physicalWidth,physicalHeight;
  bool landscape,immersive;
  MapOrientation(int w,int h,bool rotate=false,bool full=true)
    :physicalWidth(w),physicalHeight(h),landscape(rotate),immersive(full) {}
  int width() const {return landscape?physicalHeight:physicalWidth;}
  int height() const {return landscape?physicalWidth:physicalHeight;}
  int headerHeight() const {return physicalWidth==240?44:56;}
  int dockHeight() const {return physicalWidth==240?44:54;}
  int top() const {return immersive?0:headerHeight();}
  int bottom() const {return height()-dockHeight();}
  int zoomSize() const {return physicalWidth==240?56:64;}
  int dockAt(int x,int y) const {
    return x>=0 && x<width() && y>=bottom() && y<height()?x*6/width():-1;
  }
  TouchPoint logical(TouchPoint point) const {
    if(!landscape) return point;
    return {point.y,uint16_t(physicalWidth-1-point.x)};
  }
  TouchPoint physical(TouchPoint point) const {
    if(!landscape) return point;
    return {uint16_t(physicalWidth-1-point.y),point.x};
  }
  TouchFrame logical(TouchFrame frame) const {
    TouchFrame out;out.valid=frame.valid;
    for(unsigned i=0;i<frame.count && i<2;++i) {
      auto p=frame.points[i];
      if(p.x>=physicalWidth || p.y>=physicalHeight) continue;
      auto q=logical(p);out.add(q.x,q.y,width(),height());
    }
    return out;
  }
  // Separate RGB565 buffers. Block the transpose to keep both source and
  // destination memory accesses reasonably local on ESP32 PSRAM.
  void rotateToPortrait(const uint16_t* source,uint16_t* target) const {
    if(!landscape || !source || !target || source==target) return;
    constexpr int block=16;
    for(int y0=0;y0<physicalHeight;y0+=block)
      for(int x0=0;x0<physicalWidth;x0+=block)
        for(int y=y0;y<physicalHeight && y<y0+block;++y)
          for(int x=x0;x<physicalWidth && x<x0+block;++x)
            target[y*physicalWidth+x]=source[(physicalWidth-1-x)*physicalHeight+y];
  }
};
}
