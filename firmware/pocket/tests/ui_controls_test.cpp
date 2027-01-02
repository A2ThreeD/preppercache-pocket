// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/ui/Artwork.h"
#include "../src/modular/ui/Layout.h"
#include <cassert>

using namespace pocket;

// Verify the shared artwork's geometry without initializing a display driver.
struct Canvas {
  int minX=10000,maxX=-1,minY=10000,maxY=-1;
  int trackX=0,trackY=0,trackW=0,trackH=0,thumbX=0,thumbY=0,thumbR=0;
  uint16_t trackColor=0,thumbColor=0;
  void bounds(int x,int y,int w,int h) {
    if(x<minX) minX=x; if(y<minY) minY=y;
    if(x+w-1>maxX) maxX=x+w-1; if(y+h-1>maxY) maxY=y+h-1;
  }
  void fillRoundRect(int x,int y,int w,int h,int,uint16_t c) {
    bounds(x,y,w,h); trackX=x; trackY=y; trackW=w; trackH=h; trackColor=c;
  }
  void fillCircle(int x,int y,int r,uint16_t c) {
    bounds(x-r,y-r,r*2+1,r*2+1);thumbX=x;thumbY=y;thumbR=r;thumbColor=c;
  }
  void drawCircle(int x,int y,int r,uint16_t) {bounds(x-r,y-r,r*2+1,r*2+1);}
  void drawFastHLine(int x,int y,int w,uint16_t) {bounds(x,y,w,1);}
  void drawFastVLine(int x,int y,int h,uint16_t) {bounds(x,y,1,h);}
  void drawRoundRect(int x,int y,int w,int h,int,uint16_t) {bounds(x,y,w,h);}
  uint16_t color565(uint8_t r,uint8_t g,uint8_t b) {return uint16_t((r&248)<<8|(g&252)<<3|b>>3);}
  void drawLine(int x,int y,int x2,int y2,uint16_t) {bounds(x,y,1,1);bounds(x2,y2,1,1);}
  void fillTriangle(int x,int y,int x2,int y2,int x3,int y3,uint16_t) {
    bounds(x,y,1,1);bounds(x2,y2,1,1);bounds(x3,y3,1,1);
  }
};
int main() {
  assert(categorySymbol("pets")==categorySymbol("goodboy"));
  assert(categorySymbol("pets")!=categorySymbol("unknown"));

  Canvas off,on,disabled;
  drawToggle(off,20,30,false);
  drawToggle(on,20,30,true);
  drawToggle(disabled,20,30,false,false);
  assert(off.trackX==20 && off.trackY==21 && off.trackW==38 && off.trackH==18);
  assert(off.thumbX==29 && on.thumbX==49 && off.thumbY==30 && on.thumbY==30);
  assert(off.trackColor!=on.trackColor && disabled.trackColor!=off.trackColor);
  assert(disabled.thumbColor!=off.thumbColor && on.thumbColor==off.thumbColor);
  assert(off.minX==20 && off.maxX==57 && on.minX==20 && on.maxX==57);
  const int side=symbolSize+6;
  for(AppIcon icon:{AppIcon::Initial,AppIcon::Notes,AppIcon::Flashlight,AppIcon::MineFinder,AppIcon::Snake}) {
    Canvas tile;
    drawAppSymbol(tile,12,40,icon,0xf4c95d);
    assert(tile.minX==12 && tile.maxX==12+side-1);
    assert(tile.minY==40-side/2 && tile.maxY==40-side/2+side-1);
  }
  const Layout layouts[]={{240,320},{320,480}};
  for(const auto& l:layouts) {
    int cell=l.width/4,cy=(l.bottom()+l.height)/2;
    Canvas gps,key,wifi;
    drawGpsSetupIcon(gps,3*cell/2,cy,0xffff);
    drawKeyboardIcon(key,5*cell/2,cy,0xffff);
    drawToggle(wifi,5*cell/2-19,cy,true);
    assert(gps.minX>=cell+3 && gps.maxX<2*cell-3);
    assert(key.minX>=2*cell+3 && key.maxX<3*cell-3);
    assert(gps.minY>=l.bottom()+3 && gps.maxY<l.height-3);
    assert(key.minY>=l.bottom()+3 && key.maxY<l.height-3);
    assert(l.footerAt(gps.minX)==Layout::Previous && l.footerAt(gps.maxX)==Layout::Previous);
    assert(l.footerAt(key.minX)==Layout::Next && l.footerAt(key.maxX)==Layout::Next);
    assert(l.footerAt(wifi.minX)==Layout::Next && l.footerAt(wifi.maxX)==Layout::Next);
    assert(l.settingAt(l.top()+6*l.settingHeight()+l.settingHeight()/2)==5);
  }
}
