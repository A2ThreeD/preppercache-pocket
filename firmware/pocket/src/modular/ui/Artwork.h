// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "IconData.h"
#include <cstring>

namespace pocket {
enum Glyph { I_BOOK, I_WIFI, I_BULB, I_TOWER, I_MAP, I_GEAR, I_WHITE, I_RED, I_SOS, I_HOME, I_NEARBY, I_QUICK, I_TYPE, I_APPS=I_BULB };

inline unsigned categorySymbol(const char* id) {
  unsigned i=0;
  while (*categoryIds[i] && strcmp(id,categoryIds[i])) ++i;
  return i;
}

template<class Canvas>
void drawCategory(Canvas& gfx,int x,int cy,const char* id,unsigned rgb) {
  constexpr int side=symbolSize+6;
  auto mask=symbols[categorySymbol(id)];
  int y=cy-side/2;
  uint8_t r=rgb>>16,g=rgb>>8,b=rgb;
  gfx.fillRoundRect(x,y,side,side,6,gfx.color565(r,g,b));
  for(int j=0;j<symbolSize;++j) for(int i=0;i<symbolSize;++i) {
    unsigned alpha=mask[j*symbolSize+i];
    if (alpha) gfx.drawPixel(x+3+i,y+3+j,gfx.color565(
      r+(255-r)*alpha/255,g+(255-g)*alpha/255,b+(255-b)*alpha/255));
  }
}

template<class Canvas>
void drawGlyph(Canvas& gfx,int icon,int cx,int top) {
  for(int j=0;j<dockSize;j++) for(int k=0;k<dockSize;k++) {
    uint16_t pixel=dockPixels[icon][j*dockSize+k];
    gfx.drawPixel(cx-dockSize/2+k,top+j,pixel);
  }
}

template<class Canvas>
void drawDock(Canvas& gfx,int w,int y,int h,bool wifi,bool mesh,bool unread) {
  gfx.fillRect(0,y,w,h,0x2188);
  for(int i=0;i<6;i++) {
    int cx=(2*i+1)*w/12, top=y+(h-dockSize)/2;
    if(i==I_APPS) {
      // Four rounded tiles distinguish the app launcher from the flashlight.
      int left=cx-12, y=top+(dockSize-24)/2;
      for(int r=0;r<2;++r) for(int c=0;c<2;++c)
        gfx.fillRoundRect(left+c*13,y+r*13,11,11,3,0x3dbf);
    } else drawGlyph(gfx,i,cx,top);
    if ((i==I_WIFI && wifi) || (i==I_TOWER && mesh))
      gfx.fillRoundRect(cx-9,y+h-5,18,3,1,0x67f3);
    if (i==I_TOWER && unread) {
      gfx.fillCircle(cx+dockSize/2-3,top+2,6,0x2188);
      gfx.fillCircle(cx+dockSize/2-3,top+2,4,0xfda0);
    }
  }
}

template<class Canvas>
void drawBattery(Canvas& gfx,int x,int cy,int percent) {
  constexpr int w=27,h=14;
  int y=cy-h/2;
  gfx.fillRoundRect(x,y,w,h,3,0xd71e);
  gfx.fillRect(x+w,y+4,2,6,0xd71e);
  gfx.fillRoundRect(x+2,y+2,w-4,h-4,2,0x10e4);
  if (percent>0) {
    int fill=1+(w-7)*percent/100;
    gfx.fillRect(x+3,y+3,fill,h-6,percent<=15?0xfb08:percent<=30?0xfe06:0x57b3);
  } else if (percent<0) gfx.fillRect(x+9,cy-1,9,2,0xd71e);
}

template<class Canvas>
void backArrow(Canvas& gfx,int x,int cy,uint16_t color) {
  gfx.fillTriangle(x,cy,x+8,cy-7,x+8,cy+7,color);
  gfx.fillRect(x+7,cy-2,10,5,color);
}
}
