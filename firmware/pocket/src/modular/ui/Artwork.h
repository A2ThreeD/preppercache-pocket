// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "IconData.h"
#include "../apps/AppIcon.h"
#include <cstring>

namespace pocket {
enum Glyph { I_BOOK, I_WIFI, I_BULB, I_TOWER, I_MAP, I_GEAR, I_WHITE, I_RED, I_SOS, I_HOME, I_NEARBY, I_QUICK, I_TYPE, I_APPS=I_BULB };

inline unsigned categorySymbol(const char* id) {
  if (!strcmp(id,"goodboy")) id="pets"; // old SD catalog icon alias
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

// App symbols are original compact shapes on the same sized colored tiles as
// library categories. Initial icons are completed by Display using its font.
template<class Canvas>
void drawAppSymbol(Canvas& gfx,int x,int cy,AppIcon icon,unsigned rgb) {
  constexpr int side=symbolSize+6;
  const int cx=x+side/2;
  const uint16_t bg=gfx.color565(rgb>>16,rgb>>8,rgb);
  const uint16_t c=appIconInk(rgb);
  gfx.fillRoundRect(x,cy-side/2,side,side,6,bg);
  switch(icon) {
    case AppIcon::Notes:
      gfx.drawRoundRect(cx-8,cy-10,16,20,2,c);
      gfx.drawFastVLine(cx-4,cy-9,18,c);
      for(int i=-5;i<=5;i+=5) gfx.drawFastHLine(cx-1,cy+i,6,c);
      break;
    case AppIcon::Flashlight:
      gfx.fillRoundRect(cx-3,cy-1,7,11,2,c);
      gfx.fillTriangle(cx-6,cy-6,cx+6,cy-6,cx+3,cy+1,c);
      gfx.fillTriangle(cx-6,cy-6,cx-3,cy+1,cx+3,cy+1,c);
      gfx.drawFastHLine(cx-7,cy-7,15,c);
      gfx.drawFastVLine(cx,cy-12,3,c);
      gfx.drawLine(cx-5,cy-11,cx-3,cy-9,c);
      gfx.drawLine(cx+5,cy-11,cx+3,cy-9,c);
      break;
    case AppIcon::MineFinder:
      gfx.fillCircle(cx,cy,5,c);
      for(int i=-1;i<=1;++i) for(int j=-1;j<=1;++j)
        if(i||j) gfx.drawLine(cx+i*4,cy+j*4,cx+i*9,cy+j*9,c);
      gfx.fillCircle(cx-2,cy-2,1,bg);
      break;
    case AppIcon::Snake:
      // Pixel-style snake with a contrasting eye and a visible tail.
      gfx.fillRoundRect(cx-8,cy-8,16,5,2,c);
      gfx.fillRoundRect(cx+3,cy-8,5,13,2,c);
      gfx.fillRoundRect(cx-5,cy+1,13,5,2,c);
      gfx.fillRoundRect(cx-5,cy+1,5,9,2,c);
      gfx.fillCircle(cx-5,cy-6,1,bg);
      break;
    case AppIcon::Initial: break;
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

// Compact, monochrome status glyphs, independent of the colored dock icons.
enum RadioStatus : uint8_t { StatusWifi=1, StatusGps=2, StatusBluetooth=4, StatusMesh=8 };

template<class Canvas>
void drawRadioStatus(Canvas& gfx,RadioStatus icon,int x,int y,bool enabled) {
  const uint16_t c=enabled?0x67f3:0x52aa;
  switch(icon) {
    case StatusWifi:
      gfx.drawArc(x,y+6,9,8,135,225,c,0x10e4);
      gfx.drawArc(x,y+6,6,5,135,225,c,0x10e4);
      gfx.fillCircle(x,y+6,1,c);
      break;
    case StatusGps:
      gfx.drawCircle(x,y,6,c);
      gfx.drawFastHLine(x-9,y,4,c);
      gfx.drawFastHLine(x+6,y,4,c);
      gfx.drawFastVLine(x,y-9,4,c);
      gfx.drawFastVLine(x,y+6,4,c);
      gfx.fillCircle(x,y,2,c);
      break;
    case StatusBluetooth:
      gfx.drawFastVLine(x,y-8,17,c);
      gfx.drawLine(x,y-8,x+5,y-4,c);
      gfx.drawLine(x+5,y-4,x-5,y+5,c);
      gfx.drawLine(x,y+8,x+5,y+4,c);
      gfx.drawLine(x+5,y+4,x-5,y-5,c);
      break;
    case StatusMesh:
      gfx.drawLine(x,y-6,x-7,y+6,c);
      gfx.drawLine(x,y-6,x+7,y+6,c);
      gfx.drawFastHLine(x-7,y+6,15,c);
      gfx.fillCircle(x,y-6,3,c);
      gfx.fillCircle(x-7,y+6,3,c);
      gfx.fillCircle(x+7,y+6,3,c);
      break;
  }
}

// Shared switch geometry for every editable binary preference. State is encoded
// by both thumb position and color; unavailable controls have a dimmed track.
template<class Canvas>
void drawToggle(Canvas& gfx,int x,int cy,bool on,bool available=true) {
  const uint16_t track=available?(on?0x05b2:0x526b):0x39e7;
  const uint16_t thumb=available?0xffff:0x8410;
  gfx.fillRoundRect(x,cy-9,38,18,9,track);
  gfx.fillCircle(x+(on?29:9),cy,7,thumb);
}

template<class Canvas>
void drawGpsSetupIcon(Canvas& gfx,int x,int y,uint16_t c) {
  gfx.drawCircle(x,y,9,c);
  gfx.drawCircle(x,y,8,c);
  gfx.drawFastHLine(x-14,y,8,c);
  gfx.drawFastHLine(x+7,y,8,c);
  gfx.drawFastVLine(x,y-14,8,c);
  gfx.drawFastVLine(x,y+7,8,c);
  gfx.fillCircle(x,y,3,c);
}

template<class Canvas>
void drawKeyboardIcon(Canvas& gfx,int x,int y,uint16_t c) {
  gfx.drawRoundRect(x-15,y-10,31,21,3,c);
  for(int row=0;row<2;++row)
    for(int col=0;col<5;++col)
      gfx.fillRoundRect(x-11+col*5,y-6+row*5,3,3,1,c);
  gfx.fillRoundRect(x-8,y+5,17,3,1,c);
}

// Small shield, case and open-book mark based on the project's branding SVG.
template<class Canvas>
void drawPocketMark(Canvas& gfx,int x,int y,uint16_t c) {
  gfx.drawLine(x,y-13,x-11,y-9,c);
  gfx.drawLine(x,y-13,x+11,y-9,c);
  gfx.drawFastVLine(x-11,y-9,11,c);
  gfx.drawFastVLine(x+11,y-9,11,c);
  gfx.drawLine(x-11,y+1,x-7,y+8,c);
  gfx.drawLine(x+11,y+1,x+7,y+8,c);
  gfx.drawLine(x-7,y+8,x,y+13,c);
  gfx.drawLine(x+7,y+8,x,y+13,c);
  gfx.drawRoundRect(x-3,y-8,7,5,1,c);
  gfx.drawRoundRect(x-8,y-5,17,12,2,c);
  gfx.drawFastHLine(x-8,y-1,17,c);
  gfx.drawLine(x-5,y+1,x,y+3,c);
  gfx.drawLine(x+5,y+1,x,y+3,c);
  gfx.drawFastVLine(x,y+3,3,c);
}

template<class Canvas>
void drawProfileIcon(Canvas& gfx,int x,int y,uint16_t c,uint16_t bg) {
  gfx.drawArc(x,y+4,9,7,90,270,c,bg);
  gfx.drawLine(x,y+4,x+5,y-3,c);
  gfx.fillCircle(x,y+4,2,c);
}

template<class Canvas>
void drawRebootIcon(Canvas& gfx,int x,int y,uint16_t c,uint16_t bg) {
  gfx.drawArc(x,y,8,6,45,350,c,bg);
  gfx.fillTriangle(x+1,y+7,x+7,y+8,x+7,y+2,c);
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
