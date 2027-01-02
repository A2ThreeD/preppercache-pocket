// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Display.h"
#include "../services/MapData.h"
#include "../services/Gps.h"

namespace pocket {
class MapDisplay {
  TFT_eSprite& gfx;
  Display& ui;
  struct Tile {
    uint16_t* pixels=nullptr;
    int z=-1,x=0,y=0;
    uint32_t stamp=0;
    bool good=false;
    void drawPixel(int x,int y,uint16_t c) { pixels[y*256+x]=c; }
  } tiles[9];
  uint32_t stamp=0;
  Text cachedRoot;
  static constexpr uint16_t ink=0xf7df,sky=0x3dbf,base=0x10e4,card=0x2146;
  struct Request {
    int z,x,y;
    Request(int zoom=-1,int column=0,int row=0):z(zoom),x(column),y(row) {}
  } pending;
  Tile* cached(int z,int x,int y) {
    for(auto& t:tiles) if(t.z==z && t.x==x && t.y==y) {
      t.stamp=stamp; return &t;
    }
    return nullptr;
  }
  void load(const MapData& map,Request request) {
    Tile* t=&tiles[0];
    for(auto& item:tiles) if(item.z==-1 || item.stamp<t->stamp) t=&item;
    t->z=request.z; t->x=request.x; t->y=request.y; t->stamp=stamp; t->good=false;
    char path[90];
    snprintf(path,sizeof(path),"%s/%d/%d/%d.jpg",map.root.c_str(),t->z,t->x,t->y);
    fs::File file=SD_MMC.open(path,FILE_READ);
    if(!file || file.isDirectory() || file.size()>512*1024) return;
    if(!t->pixels) t->pixels=static_cast<uint16_t*>(ps_malloc(256*256*2));
    if(!t->pixels) return;
    std::fill_n(t->pixels,256*256,card);
    t->good=Jpeg<fs::File,Tile>(file,*t).render({0,0,256,256});
  }
  void button(int x,int y,int w,int h,const char* text,bool enabled=true) {
    gfx.fillRoundRect(x,y,w,h,6,card);
    ui.font(0); ui.label(text,x+w/2,y+h/2,w-4,enabled?ink:0x738e,true);
  }
  void field(int row,const char* key,const char* value) {
    int h=(ui.layout.bottom()-ui.layout.top())/10,y=ui.layout.top()+row*h;
    if(row%2==0) gfx.fillRect(5,y,SCR_W-10,h,card);
    // Fit the selected UI size to the available row height; keep values readable.
    int size=ui.uiSize;
    while(size>0 && ui.layout.lineHeight(size)>h) --size;
    ui.font(size);
    int w=gfx.textWidth(value);
    if(gfx.textWidth(key)+w>SCR_W-30) { ui.font(0); w=gfx.textWidth(value); }
    ui.label(value,SCR_W-10-w,y+h/2,SCR_W-20,ink);
    ui.font(size);
    ui.label(key,10,y+h/2,SCR_W-25-w,0xb63a);
  }
public:
  MapDisplay(Board& board,Display& display):gfx(board.canvas()),ui(display) {}
  void clear() {
    for(auto& t:tiles) { free(t.pixels); t={}; }
    cachedRoot.clear();
    pending={}; stamp=0;
  }
  // One cache miss per application tick, never inside the display redraw.
  bool loadNext(const MapData& map) {
    if(pending.z<0 || pending.z!=map.view.zoom || cachedRoot!=map.root || !map.view.ready) return false;
    Request request=pending; pending={};
    load(map,request);
    return true;
  }
  int mapBottom() const { return ui.layout.bottom()-36; }
  bool zoomAt(int x,int y) const { return x>=SCR_W-44 && y>=ui.layout.top()+5 && y<ui.layout.top()+89; }
  int zoomDelta(int y) const { return y<ui.layout.top()+46?1:-1; }
  void draw(const MapData& map,const Gps& gps,uint32_t now,bool installed) {
    auto& v=map.view;
    if(cachedRoot!=map.root) { clear(); cachedRoot=map.root; }
    pending={};
    int top=ui.layout.top(),bottom=mapBottom(),h=bottom-top;
    gfx.setViewport(0,top,SCR_W,h,false);
    gfx.fillRect(0,top,SCR_W,h,0x32aa);
    bool found=false;
    if(v.ready) {
      ++stamp;
      auto p=project(v.center,v.zoom);
      int left=int(p.x)-SCR_W/2,upper=int(p.y)-h/2,n=1<<v.zoom;
      double closest=1e30;
      bool swap=gfx.getSwapBytes();
      gfx.setSwapBytes(true);
      for(int ty=int(floor(upper/256.0));ty<=int(floor((upper+h-1)/256.0));++ty)
        for(int tx=int(floor(left/256.0));tx<=int(floor((left+SCR_W-1)/256.0));++tx) {
          if(tx<0 || ty<0 || tx>=n || ty>=n) continue;
          Tile* t=cached(v.zoom,tx,ty);
          if(t && t->good) { gfx.pushImage(tx*256-left,top+ty*256-upper,256,256,t->pixels); found=true; }
          else if(!t) {
            double dx=tx*256+128-p.x,dy=ty*256+128-p.y;
            double distance=dx*dx+dy*dy;
            if(distance<closest) { closest=distance; pending={v.zoom,tx,ty}; }
          }
        }
      gfx.setSwapBytes(swap);
      auto marker=[&](Coordinate c,uint16_t color) {
        auto w=project(c,v.zoom);
        int x=int(w.x)-left,y=top+int(w.y)-upper;
        if(x>=0 && x<SCR_W && y>=top && y<bottom) {
          gfx.fillCircle(x,y,7,TFT_WHITE); gfx.fillCircle(x,y,5,color);
        }
      };
      for(int i=0;i<8;++i) if(map.waypoints[i].used) marker(map.waypoints[i].point,i==map.target?0xfbe0:0x07e0);
      if(gps.status().valid(now)) marker(gps.status().position,0x047f);
      int x=SCR_W/2,y=top+h/2;
      gfx.drawFastHLine(x-8,y,17,0xf800); gfx.drawFastVLine(x,y-8,17,0xf800);
    }
    gfx.resetViewport();
    ui.font(0);
    if(!found && pending.z>=0) {
      ui.label("Loading map...",SCR_W/2,top+h/2-15,SCR_W-20,ink,true);
    } else if(!found) {
      ui.label(v.ready?"No tiles at this location":"No offline map pack",SCR_W/2,top+h/2-15,SCR_W-20,ink,true);
      ui.label(v.ready?"Pan, zoom out or reset view":"Copy maps to the SD card",SCR_W/2,top+h/2+9,SCR_W-16,ink,true);
    }
    button(SCR_W-43,top+5,38,38,"+",v.ready && v.zoom<v.maxZoom);
    button(SCR_W-43,top+46,38,38,"-",v.ready && v.zoom>v.minZoom);
    gfx.fillRect(0,bottom,SCR_W,36,base);
    char info[60];
    const char* fix=installed && gps.on()?(gps.status().valid(now)?"GPS fix":"No fix"):"";
    if(v.ready) snprintf(info,sizeof(info),"%s  z%d  %s",map.topo?"Topo":"Street",v.zoom,fix);
    else snprintf(info,sizeof(info),"%s  %s",map.topo?"Topo":"Street",fix);
    ui.label(info,SCR_W/2,bottom+9,SCR_W-8,ink,true);
    if(v.ready) {
      snprintf(info,sizeof(info),"%.5f, %.5f",v.center.lat,v.center.lon);
      ui.label(info,SCR_W/2,bottom+26,SCR_W-8,0xb63a,true);
    }
    int fy=ui.layout.bottom(),fh=SCR_H-fy;
    gfx.fillRect(0,fy,SCR_W,fh,card);
    // Five actions: home, GPS information, recenter, waypoints, map settings.
    for(int i=0;i<5;++i) {
      int x=(2*i+1)*SCR_W/10,cy=fy+fh/2-7;
      if(i==0) { gfx.fillTriangle(x-9,cy,x,cy-9,x+9,cy,ink); gfx.fillRect(x-6,cy,12,8,ink); }
      if(i==1) { uint16_t color=installed?sky:0x52aa; gfx.drawCircle(x,cy,9,color); gfx.drawFastHLine(x-13,cy,27,color); gfx.drawFastVLine(x,cy-13,27,color); gfx.fillCircle(x,cy,3,installed && gps.status().valid(now)?0x07e0:color); }
      if(i==2) { gfx.fillTriangle(x,cy-11,x-8,cy+9,x+8,cy+9,!installed?0x52aa:map.follow?0x07e0:sky); gfx.fillTriangle(x,cy+3,x-4,cy+9,x+4,cy+9,card); }
      if(i==3) { gfx.fillCircle(x,cy-4,7,sky); gfx.fillTriangle(x-6,cy,x+6,cy,x,cy+11,sky); gfx.fillCircle(x,cy-4,3,card); }
      if(i==4) drawGlyph(gfx,I_GEAR,x,fy+(fh-dockSize)/2-5);
      const char* names[]={"Home","GPS","Center","Points","Setup"};
      ui.label(names[i],x,fy+fh-8,SCR_W/5-2,!installed && (i==1 || i==2)?0x52aa:ink,true);
    }
    ui.font(ui.uiSize);
  }
  void gpsInfo(const Gps& gps,uint32_t now,bool metric) {
    auto& f=gps.status();
    bool valid=f.valid(now);
    char buf[40];
    int h=(ui.layout.bottom()-ui.layout.top())/10;
    gfx.fillRoundRect(5,ui.layout.top()+1,SCR_W-10,h-2,4,card);
    ui.font(ui.layout.lineHeight(ui.uiSize)<=h?ui.uiSize:(ui.layout.lineHeight(1)<=h?1:0));
    ui.label("GPS receiver",10,ui.layout.top()+h/2,SCR_W-100,ink);
    drawToggle(gfx,SCR_W-54,ui.layout.top()+h/2,gps.on());
    field(1,"Status",!gps.on()?"--":!gps.active()?"Paused":gps.noData(now)?"No valid data":!f.talking(now)?"Waiting for data":valid?"Position fix":"Acquiring fix");
    snprintf(buf,sizeof(buf),"%u",f.satellites); field(2,"Satellites used",f.ggaFresh(now)?buf:"--");
    snprintf(buf,sizeof(buf),"%.6f",f.position.lat); field(3,"Latitude",valid?buf:"--");
    snprintf(buf,sizeof(buf),"%.6f",f.position.lon); field(4,"Longitude",valid?buf:"--");
    snprintf(buf,sizeof(buf),"%.1f %s",f.altitude*(metric?1:3.28084),metric?"m":"ft"); field(5,"Altitude",valid&&f.ggaFresh(now)&&f.hasAltitude?buf:"--");
    snprintf(buf,sizeof(buf),"%.1f %s",f.speed*(metric?1:0.621371),metric?"km/h":"mph"); field(6,"Speed",valid&&f.motionFresh(now)?buf:"--");
    snprintf(buf,sizeof(buf),"%.0f deg true",f.course); field(7,"Course",valid&&f.motionFresh(now)&&f.hasCourse?buf:"--");
    snprintf(buf,sizeof(buf),"%.1f",f.hdop); field(8,"HDOP",f.ggaFresh(now)&&f.hasHdop?buf:"--");
    int sendY=ui.layout.top()+9*h;
    gfx.fillRoundRect(5,sendY+1,SCR_W-10,h-2,4,card);
    ui.font(0);
    ui.label("Send my location to mesh",10,sendY+h/2,SCR_W-65,ink);
    ui.label("Send >",SCR_W-50,sendY+h/2,46,sky);
    ui.footer();
  }
  void settings(const MapData& map,bool gpsInstalled) {
    ui.row(0,map.topo?"Layer: Topographic":"Layer: Street");
    ui.toggleRow(1,gpsInstalled?"Follow GPS":"GPS not installed",gpsInstalled && map.follow,gpsInstalled);
    ui.row(2,map.metric?"Units: Metric":"Units: Imperial");
    ui.row(3,"Reset map view");
    ui.row(4,"Map attribution");
    ui.footer();
  }
  void waypoint(const MapData& map,int index,const Gps& gps,uint32_t now,bool deletePending) {
    auto p=map.waypoints[index].point;
    char buf[48];
    snprintf(buf,sizeof(buf),"%.5f, %.5f",p.lat,p.lon); field(0,"Latitude, longitude",buf);
    if(gps.status().valid(now)) {
      double d=distanceM(gps.status().position,p);
      snprintf(buf,sizeof(buf),"%.2f %s / %.0f deg",d/(map.metric?1000:1609.344),map.metric?"km":"mi",bearingDeg(gps.status().position,p)); field(1,"Distance / true bearing",buf);
    } else { field(1,"Distance / bearing","GPS fix needed"); }
    ui.row(ui.layout.rows()-3,"Name / rename");
    ui.row(ui.layout.rows()-2,"Show on map");
    ui.row(ui.layout.rows()-1,deletePending?"Tap again to delete":"Delete waypoint");
    ui.footer();
  }
};
}
