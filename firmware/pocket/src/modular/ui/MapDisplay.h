// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Display.h"
#include "MapPanReuse.h"
#include "MapOrientation.h"
#include "../core/MapTouch.h"
#include "../services/MapData.h"
#include "../services/Gps.h"

namespace pocket {
class MapDisplay {
  Board& board;
  TFT_eSprite* activeCanvas;
  Display& ui;
  MapOrientation orientation{SCR_W,SCR_H};
  TFT_eSprite& surface() {return *activeCanvas;}
  int mapWidth() const {return orientation.width();}
  int mapHeight() const {return orientation.height();}
  void mapFont(int size) {
    if(size==0) surface().setTextFont(2);
    else surface().setFreeFont(size==1?&FreeSans9pt7b:&FreeSans12pt7b);
  }
  void mapLabel(Text value,int x,int y,int width,uint16_t color,bool centered=false) {
    auto& g=surface();
    g.setTextDatum(centered?MC_DATUM:ML_DATUM);g.setTextColor(color);
    if(g.textWidth(value.c_str())>width) {
      int limit=width-g.textWidth("...")-2;
      while(!value.empty() && g.textWidth(value.c_str())>limit) value.pop_back();
      value+="...";
    }
    g.drawString(value.c_str(),x,y);
  }
  struct Tile {
    uint16_t* pixels=nullptr;
    uint8_t* vectors=nullptr;
    size_t vectorSize=0;
    int chunks=0;
    ArchiveCell archive;
    int z=-1,x=0,y=0;
    uint32_t stamp=0;
    bool good=false,invalid=false;
    void drawPixel(int x,int y,uint16_t c) { pixels[y*256+x]=c; }
  } tiles[9];
  uint32_t stamp=0;
  // Bounded dense-chunk cache: at most 32 x 32 KiB in PSRAM, plus
  // the existing tile cache. Large cells stream through these slots.
  struct Chunk {
    uint8_t* bytes=nullptr;
    size_t size=0;
    int z=-1,x=0,y=0,part=0;
    uint32_t stamp=0;
    bool good=false;
  } chunks[32];
  uint32_t chunkStamp=0;
  Text cachedRoot;
  // Unadorned vector framebuffer: bounded to the LCD size, allocated in PSRAM.
  // Never include GPS markers, buttons or scale bars in reusable map pixels.
  uint16_t* basePixels=nullptr;
  bool baseReady=false;
  int baseLeft=0,baseUpper=0,baseZoom=-1,baseMode=-1,baseTop=0,baseHeight=0,baseWidth=0;
  struct LabelCandidate {
    Text name;
    int x=0,y=0,priority=0,score=0;
    LabelCandidate()=default;
    LabelCandidate(Text n,int px,int py,int p,int s):name(std::move(n)),x(px),y(py),priority(p),score(s) {}
  } labelCandidates[64];
  int labelCount=0;
  void addVectorLabel(const VectorFeature& f,int x,int y,int priority,int score) {
    Text name=f.kind==VRoadMajor || f.kind==VRoad || f.kind==VTrail?
      vectorStreetName(f.name,f.nameLength):Text(f.name,f.nameLength);
    if(name.empty()) return;
    int weakest=0;
    auto better=[](int p,int s,const LabelCandidate& other) {
      return p>other.priority || (p==other.priority && s>other.score);
    };
    for(int i=0;i<labelCount;++i) {
      auto& c=labelCandidates[i];
      if(c.name==name) {
        if(better(priority,score,c)) c={std::move(name),x,y,priority,score};
        return;
      }
      if(better(labelCandidates[weakest].priority,labelCandidates[weakest].score,c)) weakest=i;
    }
    if(labelCount<64) labelCandidates[labelCount++]={std::move(name),x,y,priority,score};
    else if(better(priority,score,labelCandidates[weakest])) labelCandidates[weakest]={std::move(name),x,y,priority,score};
  }
  void drawVectorLabels(int top,int bottom) {
    mapFont(0);
    auto& g=surface();
    std::sort(labelCandidates,labelCandidates+labelCount,[](const LabelCandidate& a,const LabelCandidate& b) {
      return a.priority!=b.priority?a.priority>b.priority:a.score>b.score;
    });
    MapRenderRect used[24];
    int count=0,limit=mapWidth()* (bottom-top)>100000?24:14;
    for(int i=0;i<labelCount && count<limit;++i) {
      const auto& c=labelCandidates[i];
      Text name=c.name;
      int maxWidth=std::min(144,mapWidth()/2+16);
      if(g.textWidth(name.c_str())>maxWidth) {
        int ellipsis=g.textWidth("...")+2;
        while(!name.empty() && g.textWidth(name.c_str())>maxWidth-ellipsis) {
          // Remove an entire UTF-8 code point, never leave a partial glyph.
          while(name.size()>1 && (uint8_t(name.back())&0xc0)==0x80) name.pop_back();
          name.pop_back();
        }
        name+="...";
      }
      int w=g.textWidth(name.c_str())+6,h=g.fontHeight()+2;
      if(w>mapWidth()-8 || h>bottom-top) continue;
      int x=std::max(4,std::min(c.x-w/2,mapWidth()-w-4)),y=c.y-h-2;
      // Leave room for the status/coordinate/scale overlays and zoom controls.
      // Try underneath the road as a fallback, but avoid drifting far from it.
      for(int attempt=0;attempt<2;++attempt,y=c.y+3) {
        MapRenderRect r{x,y,w,h};
        if(y<top+29 || y+h>bottom-53) continue;
        if(r.intersects(zoomControls().x()-3,top,mapWidth(),zoomControls().y(-1)+zoomControls().size()+3)) continue;
        bool collision=false;
        for(int j=0;j<count;++j)
          if(used[j].intersects(x-4,y-3,x+w+4,y+h+3)) {collision=true;break;}
        if(collision) continue;
        g.fillRoundRect(x,y,w,h,3,0xf7be);
        g.setTextDatum(MC_DATUM);g.setTextColor(0x2104);
        g.drawString(name.c_str(),x+w/2,y+h/2);
        used[count++]=r;
        break;
      }
    }
  }
  MapRenderRect renderClip;
#ifdef POCKET_MAP_PROFILE
  uint32_t drawCount=0, drawTotalUs=0, drawMaxUs=0, reusedFrames=0, loadCount=0, loadTotalUs=0;
#endif
  void saveBase(uint16_t* frame,int left,int upper,int zoom,int mode,int top,int h,int width) {
    if(!basePixels) return;
    memcpy(basePixels,frame+top*mapWidth(),size_t(mapWidth())*h*2);
    baseLeft=left;baseUpper=upper;baseZoom=zoom;baseMode=mode;baseTop=top;baseHeight=h;baseWidth=width;
    baseReady=true;
  }
  static constexpr uint16_t ink=0xf7df,sky=0x3dbf,base=0x10e4,card=0x2146;
  struct Request {
    int z,x,y;
    Request(int zoom=-1,int column=0,int row=0):z(zoom),x(column),y(row) {}
  } pending,prefetch;
  Tile* cached(int z,int x,int y) {
    for(auto& t:tiles) if(t.z==z && t.x==x && t.y==y) {
      t.stamp=stamp; return &t;
    }
    return nullptr;
  }
  void load(const MapData& map,Request request) {
    Tile* t=&tiles[0];
    for(auto& item:tiles) if(item.z==-1 || item.stamp<t->stamp) t=&item;
    t->z=request.z; t->x=request.x; t->y=request.y; t->stamp=stamp; t->good=false;t->invalid=false;
    free(t->vectors);t->vectors=nullptr;t->vectorSize=0;t->chunks=0;t->archive={};
    if(map.vector) {
      if(map.vectorManifest.version==3) {
        VectorArchiveFile archive;
        auto status=archive.find(t->z,t->x,t->y,t->archive);
        if(status!=ArchiveResult::Ready) {t->invalid=status==ArchiveResult::Invalid;return;}
        if(t->archive.count>1) {t->chunks=t->archive.count;t->good=true;return;}
        uint32_t offset,length;
        t->invalid=true;
        if(!archive.chunk(t->archive,0,offset,length)) return;
        t->vectorSize=length;
        t->vectors=static_cast<uint8_t*>(ps_malloc(length));
        if(!t->vectors) return;
        t->good=archive.read(offset,t->vectors,length) &&
          vectorFeatures(t->vectors,length,[](const VectorFeature&){});
        t->invalid=!t->good;
        return;
      }
      auto path=vectorTilePath(t->z,t->x,t->y);
      fs::File file=SD_MMC.open(path.c_str(),FILE_READ);
      if(!file || file.isDirectory() || file.size()<4 || file.size()>vectorTileLimit) return;
      t->vectorSize=file.size();
      t->vectors=static_cast<uint8_t*>(ps_malloc(t->vectorSize));
      if(!t->vectors) return;
      if(file.read(t->vectors,t->vectorSize)!=t->vectorSize) return;
      t->chunks=vectorChunkCount(t->vectors,t->vectorSize);
      t->good=t->chunks || vectorFeatures(t->vectors,t->vectorSize,[](const VectorFeature&){});
      return;
    }
    char path[90];
    snprintf(path,sizeof(path),"%s/%d/%d/%d.jpg",map.root.c_str(),t->z,t->x,t->y);
    fs::File file=SD_MMC.open(path,FILE_READ);
    if(!file || file.isDirectory() || file.size()>512*1024) return;
    if(!t->pixels) t->pixels=static_cast<uint16_t*>(ps_malloc(256*256*2));
    if(!t->pixels) return;
    std::fill_n(t->pixels,256*256,card);
    t->good=Jpeg<fs::File,Tile>(file,*t).render({0,0,256,256});
  }
  void vectorLine(int x,int y,int xx,int yy,int top,int bottom,uint16_t color) {
    // Most segments are fully inside or outside the viewport. Avoid expensive
    // software floating-point clipping unless a segment crosses its edge.
    if((x<renderClip.x && xx<renderClip.x) || (x>=renderClip.x+renderClip.w && xx>=renderClip.x+renderClip.w) ||
       (y<renderClip.y && yy<renderClip.y) || (y>=renderClip.y+renderClip.h && yy>=renderClip.y+renderClip.h)) return;
    auto outcode=[&](int px,int py) {
      return (px<0?1:px>=mapWidth()?2:0) | (py<top?4:py>=bottom?8:0);
    };
    int a=outcode(x,y),b=outcode(xx,yy);
    if(a&b) return;
    if(!(a|b)) {
      if(x!=xx || y!=yy) surface().drawLine(x,y,xx,yy,color);
      else surface().drawPixel(x,y,color);
      return;
    }
    double dx=xx-x,dy=yy-y,lo=0,hi=1;
    auto clip=[&](double p,double q) {
      if(p==0) return q>=0;
      double t=q/p;
      if(p<0) { if(t>hi)return false; if(t>lo)lo=t; }
      else { if(t<lo)return false; if(t<hi)hi=t; }
      return true;
    };
    if(clip(-dx,x) && clip(dx,mapWidth()-1-x) && clip(-dy,y-top) && clip(dy,bottom-1-y))
      surface().drawLine(int(x+lo*dx),int(y+lo*dy),int(x+hi*dx),int(y+hi*dy),color);
  }
  void vectorStroke(int x,int y,int xx,int yy,int top,int bottom,uint16_t color,int width) {
    // Adjacent parallel pixels are cheaper than polygon strokes on ESP32.
    const bool horizontal=std::abs(xx-x)>=std::abs(yy-y);
    for(int offset=-(width-1)/2;offset<=width/2;++offset) {
      int ox=horizontal?0:offset,oy=horizontal?offset:0;
      vectorLine(x+ox,y+oy,xx+ox,yy+oy,top,bottom,color);
    }
  }
  Chunk& loadChunk(const Tile& tile,int part,VectorArchiveFile& archive) {
    ++chunkStamp;
    Chunk* slot=&chunks[0];
    for(auto& c:chunks) {
      if(c.z==tile.z && c.x==tile.x && c.y==tile.y && c.part==part) {
        c.stamp=chunkStamp;return c;
      }
      if(c.z==-1 || c.stamp<slot->stamp) slot=&c;
    }
    free(slot->bytes);*slot={};
    slot->z=tile.z;slot->x=tile.x;slot->y=tile.y;slot->part=part;slot->stamp=chunkStamp;
    if(tile.archive.count) {
      uint32_t offset,length;
      if(!archive.open(tile.z) || !archive.chunk(tile.archive,part,offset,length)) return *slot;
      slot->size=length;
      slot->bytes=static_cast<uint8_t*>(ps_malloc(length));
      if(!slot->bytes) return *slot;
      slot->good=archive.read(offset,slot->bytes,length) &&
        vectorFeatures(slot->bytes,length,[](const VectorFeature&){});
      return *slot;
    }
    auto path=vectorTilePartPath(tile.z,tile.x,tile.y,part);
    fs::File file=SD_MMC.open(path.c_str(),FILE_READ);
    if(!file || file.isDirectory() || file.size()<4 || file.size()>vectorTileLimit) return *slot;
    slot->size=file.size();
    slot->bytes=static_cast<uint8_t*>(ps_malloc(slot->size));
    if(!slot->bytes) return *slot;
    slot->good=file.read(slot->bytes,slot->size)==slot->size &&
      vectorFeatures(slot->bytes,slot->size,[](const VectorFeature&){});
    return *slot;
  }
  bool drawVector(const Tile& tile,int x0,int y0,int span,int top,int bottom,int mode,int zoom,int width) {
    if(!tile.chunks)
      return drawVectorBytes(tile.vectors,tile.vectorSize,x0,y0,span,top,bottom,mode,zoom,width);
    bool complete=true;
    VectorArchiveFile archive; // Open once, lazily, for all uncached parts of this tile.
    for(int part=0;part<tile.chunks;++part) {
      auto& c=loadChunk(tile,part,archive);
      if(!c.good || !drawVectorBytes(c.bytes,c.size,x0,y0,span,top,bottom,mode,zoom,width)) complete=false;
      yield();
    }
    return complete;
  }
  bool drawVectorBytes(const uint8_t* bytes,size_t size,int x0,int y0,int span,int top,int bottom,int mode,int zoom,int width) {
    static constexpr uint16_t colors[]={0,0x658b,0x9c71,0x34f9,0xc4c5,0x738b,0x8200,0xad12,0x34a4};
    // The span is a power of two (256 pixels at source zoom). Use integer scaling instead of double per point.
    int shift=0;
    for(int n=span;n>1;n>>=1) ++shift;
    auto scale=[&](int coord) {return shift>=12?coord<<(shift-12):coord>>(12-shift);};
    return vectorFeatures<false>(bytes,size,[&](const VectorFeature& f) {
      if(!vectorVisible(mode,f.kind,zoom))return;
      auto x=[&](int i){return x0+scale(f.x(i));};
      auto y=[&](int i){return y0+scale(f.y(i));};
      uint16_t color=colors[f.kind];
      int priority=f.nameLength?vectorLabelPriority(f.kind,zoom):0;
      int anchorX=0,anchorY=0,best=-1000000;
      auto consider=[&](int px,int py,int length) {
        if(!priority || px<8 || px>=mapWidth()-8 || py<top+29 || py>=bottom-53) return;
        if(px>=zoomControls().x()-10 && py<zoomControls().y(-1)+zoomControls().size()+8) return;
        // Prefer longer visible segments, then proximity to the viewport center.
        int score=std::min(length,100)*3-std::abs(px-mapWidth()/2)-std::abs(py-(top+bottom)/2);
        if(score>best) {best=score;anchorX=px;anchorY=py;}
      };
      if(f.kind==VPoi) {
        if(x(0)>=0 && x(0)<mapWidth() && y(0)>=top && y(0)<bottom)
          surface().fillCircle(int(x(0)),int(y(0)),2,color);
        consider(x(0),y(0),0);
      } else {
        int px=x(0),py=y(0),stroke=vectorStrokeWidth(f.kind,width);
        for(int i=1;i<f.count;++i) {
          int nx=x(i),ny=y(i);
          if(px!=nx || py!=ny || i==1) vectorStroke(px,py,nx,ny,top,bottom,color,stroke);
          if(priority) {
            int mx=px+(nx-px)/2,my=py+(ny-py)/2;
            int length=std::max(std::abs(nx-px),std::abs(ny-py));
            consider(mx,my,length);
            // Overzoomed roads can cross the entire screen with both endpoints
            // outside it. Find a midpoint of the visible part only as needed.
            if(mx<8 || mx>=mapWidth()-8 || my<top+29 || my>=bottom-53) {
              int l=8,r=mapWidth()-9,t=top+29,b=bottom-54;
              if(t<=b && std::max(px,nx)>=l && std::min(px,nx)<=r &&
                 std::max(py,ny)>=t && std::min(py,ny)<=b) {
                double dx=nx-px,dy=ny-py,lo=0,hi=1;
                auto clip=[&](double p,double q) {
                  if(p==0) return q>=0;
                  double u=q/p;
                  if(p<0) {if(u>hi) return false;if(u>lo) lo=u;}
                  else {if(u<lo) return false;if(u<hi) hi=u;}
                  return true;
                };
                if(clip(-dx,px-l) && clip(dx,r-px) && clip(-dy,py-t) && clip(dy,b-py)) {
                  double m=(lo+hi)/2;
                  consider(int(px+m*dx),int(py+m*dy),int((hi-lo)*length));
                }
              }
              consider(px,py,0);consider(nx,ny,0);
            }
          }
          px=nx;py=ny;
        }
      }
      if(best!=-1000000) addVectorLabel(f,anchorX,anchorY,priority,best);
    });
  }
  void zoomButton(const MapZoomControls& controls,int delta,bool enabled) {
    int x=controls.x(),y=controls.y(delta),w=controls.size();
    surface().fillRoundRect(x,y,w,w,8,card);
    uint16_t color=enabled?ink:0x738e;
    int cx=x+w/2,cy=y+w/2,half=w/5;
    surface().fillRect(cx-half,cy-2,half*2+1,5,color);
    if(delta>0) surface().fillRect(cx-2,cy-half,5,half*2+1,color);
  }
  void field(int row,const char* key,const char* value) {
    int h=(ui.layout.bottom()-ui.layout.top())/10,y=ui.layout.top()+row*h;
    if(row%2==0) surface().fillRect(5,y,SCR_W-10,h,card);
    // Fit the selected UI size to the available row height; keep values readable.
    int size=ui.uiSize;
    while(size>0 && ui.layout.lineHeight(size)>h) --size;
    ui.font(size);
    int w=surface().textWidth(value);
    if(surface().textWidth(key)+w>SCR_W-30) { ui.font(0); w=surface().textWidth(value); }
    ui.label(value,SCR_W-10-w,y+h/2,SCR_W-20,ink);
    ui.font(size);
    ui.label(key,10,y+h/2,SCR_W-25-w,0xb63a);
  }
public:
  MapDisplay(Board& b,Display& display):board(b),activeCanvas(&b.canvas()),ui(display) {}
  bool configure(bool landscape,bool immersive) {
    bool success=true;
    auto* next=board.mapCanvas(landscape);
    if(!next) {landscape=false;next=&board.canvas();success=false;}
    if(orientation.landscape!=landscape || orientation.immersive!=immersive) baseReady=false;
    activeCanvas=next;orientation=MapOrientation(SCR_W,SCR_H,landscape,immersive);
    if(!landscape) board.releaseMapCanvas();
    return success;
  }
  void leaveMap() {
    if(orientation.landscape) {
      activeCanvas=&board.canvas();board.releaseMapCanvas();baseReady=false;
    }
    orientation=MapOrientation(SCR_W,SCR_H,false,orientation.immersive);
  }
  int width() const {return mapWidth();}
  int top() const {return orientation.top();}
  int dockAt(int x,int y) const {return orientation.dockAt(x,y);}
  TouchFrame logicalTouches(TouchFrame frame) const {return orientation.logical(frame);}
  void present(bool full=true) {board.presentMap(orientation.landscape,full?0:orientation.top());}

  void clear() {
    for(auto& t:tiles) { free(t.pixels); free(t.vectors); t={}; }
    for(auto& c:chunks) {free(c.bytes);c={};}
    free(basePixels);basePixels=nullptr;baseReady=false;
    cachedRoot.clear();
    pending={};prefetch={}; stamp=0;chunkStamp=0;
  }
  // One cache miss per application tick, never inside the display redraw.
  bool loadNext(const MapData& map) {
    if(cachedRoot!=map.root || !map.view.ready) return false;
    if(pending.z==map.tileZoom()) {
      Request request=pending;pending={};baseReady=false;
#ifdef POCKET_MAP_PROFILE
      uint32_t start=micros();
#endif
      load(map,request);
#ifdef POCKET_MAP_PROFILE
      ++loadCount;loadTotalUs+=micros()-start;
#endif
      return true;
    }
    // Only prefetch into an unused slot; never evict a currently visible tile.
    if(prefetch.z==map.tileZoom()) {
      Request request=prefetch;prefetch={};
      for(auto& t:tiles) if(t.z<0) {load(map,request);break;}
    }
    return false;
  }
  int mapBottom() const { return orientation.bottom(); }
  MapZoomControls zoomControls() const { return {mapWidth(),top(),orientation.zoomSize()}; }
  bool zoomAt(int x,int y) const { return zoomControls().deltaAt(x,y)!=0; }
  void draw(const MapData& map,const Gps& gps,uint32_t now,bool installed,int battery,bool batteryMonitoring,uint8_t radios) {
#ifdef POCKET_MAP_PROFILE
    uint32_t started=micros();
#endif
    auto& v=map.view;
    if(cachedRoot!=map.root) { clear(); cachedRoot=map.root; }
    pending={};prefetch={};
    int top=orientation.top(),bottom=mapBottom(),h=bottom-top;
    // Draw the traditional header only when explicitly enabled. The landscape
    // surface is independent of the portrait UI and uses the same status icons.
    surface().resetViewport();
    if(!orientation.immersive) {
      surface().fillRect(0,0,mapWidth(),top,base);
      mapFont(0);
      mapLabel("Offline map",9,top/2,mapWidth()-104,ink);
      int statusLeft=mapWidth()-94,iconY=batteryMonitoring?top/2-10:top/2;
      const RadioStatus icons[]={StatusWifi,StatusGps,StatusBluetooth,StatusMesh};
      for(int i=0;i<4;++i) drawRadioStatus(surface(),icons[i],statusLeft+11+22*i,iconY,radios&icons[i]);
      if(batteryMonitoring) {
        Text value=battery<0?"--":std::to_string(battery)+"%";
        int tx=mapWidth()-8-surface().textWidth(value.c_str());
        drawBattery(surface(),tx-34,top/2+10,battery);
        mapLabel(value,tx,top/2+10,36,ink);
      }
    }
    surface().setViewport(0,top,mapWidth(),h,false);
    if(!v.ready) {surface().fillRect(0,top,mapWidth(),h,map.vector?0xe75a:0x32aa);baseReady=false;}
    bool found=false,incomplete=false;
    if(v.ready) {
      ++stamp;
      auto p=project(v.center,v.zoom);
      int left=int(p.x)-mapWidth()/2,upper=int(p.y)-h/2;
      int sourceZoom=map.tileZoom(),n=1<<sourceZoom,span=256*(1<<(v.zoom-sourceZoom));
      double closest=1e30;
      bool swap=surface().getSwapBytes();
      surface().setSwapBytes(true);
      int minX=int(floor(left/double(span))),maxX=int(floor((left+mapWidth()-1)/double(span)));
      int minY=int(floor(upper/double(span))),maxY=int(floor((upper+h-1)/double(span)));
      // Cache only the undecorated map. At label zooms, pan redraws remain full
      // because label visibility/priority is viewport-dependent.
      auto* frame=surface().getColorDepth()==16?static_cast<uint16_t*>(surface().getPointer()):nullptr;
      bool cacheable=map.vector && frame;
      if(cacheable && !basePixels) basePixels=static_cast<uint16_t*>(ps_malloc(size_t(mapWidth())*mapHeight()*2));
      int dx=baseLeft-left,dy=baseUpper-upper;
      MapPanReuse reuse;
      bool sameTiles=minX==int(floor(baseLeft/double(span))) && maxX==int(floor((baseLeft+mapWidth()-1)/double(span))) &&
        minY==int(floor(baseUpper/double(span))) && maxY==int(floor((baseUpper+h-1)/double(span)));
      bool priorView=baseReady && baseZoom==v.zoom;
      bool reusePixels=cacheable && basePixels && baseReady && baseZoom==v.zoom &&
        baseMode==map.vectorMode && baseTop==top && baseHeight==h && baseWidth==map.vectorWidth &&
        ((dx==0 && dy==0) || (v.zoom<vectorLabelMinZoom && sameTiles)) && reuse.plan(mapWidth(),h,dx,dy);
      MapRenderRect regions[2];
      int regionCount=1;
      regions[0]={0,top,mapWidth(),h};
      if(reusePixels) {
#ifdef POCKET_MAP_PROFILE
        ++reusedFrames;
#endif
        const auto& overlap=reuse.overlap;
        for(int row=overlap.y;row<overlap.y+overlap.h;++row)
          memcpy(frame+(top+row)*mapWidth()+overlap.x,
                 basePixels+(row-dy)*mapWidth()+overlap.x-dx,size_t(overlap.w)*2);
        regionCount=reuse.count;
        for(int i=0;i<regionCount;++i) {
          regions[i]=reuse.strips[i];regions[i].y+=top;
        }
      }
      labelCount=0;
      for(int i=0;i<regionCount;++i) {
        auto r=regions[i];
        surface().setViewport(r.x,r.y,r.w,r.h,false);
        surface().fillRect(r.x,r.y,r.w,r.h,map.vector?0xe75a:0x32aa);
      }
      for(int ty=minY;ty<=maxY;++ty)
        for(int tx=minX;tx<=maxX;++tx) {
          if(tx<0 || ty<0 || tx>=n || ty>=n) continue;
          Tile* t=cached(sourceZoom,tx,ty);
          if(t && t->good) {
            int x=tx*span-left,y=top+ty*span-upper;
            for(int i=0;i<regionCount;++i) {
              auto r=regions[i];
              if(!r.intersects(x-3,y-3,x+span+3,y+span+3)) continue;
              renderClip=r;
              surface().setViewport(r.x,r.y,r.w,r.h,false);
              if(map.vector) {
                if(!drawVector(*t,x,y,span,top,bottom,map.vectorMode,v.zoom,map.vectorWidth)) incomplete=true;
              } else surface().pushImage(x,y,256,256,t->pixels);
            }
            found=true;
          }
          else if(t && t->invalid) incomplete=true;
          else if(!t) {
            double ddx=tx*span+span/2-p.x,ddy=ty*span+span/2-p.y;
            double distance=ddx*ddx+ddy*ddy;
            if(distance<closest) { closest=distance; pending={sourceZoom,tx,ty}; }
          }
        }
      surface().setViewport(0,top,mapWidth(),h,false);
      surface().setSwapBytes(swap);
      if(labelCount) drawVectorLabels(top,bottom);
      baseReady=false;
      if(cacheable && found && !incomplete && pending.z<0) saveBase(frame,left,upper,v.zoom,map.vectorMode,top,h,map.vectorWidth);
      // Directional tile prefetch uses spare cache slots only, after touch settles.
      if(map.vector && pending.z<0 && (dx || dy) && priorView) {
        int tx=dx<0?maxX+1:dx>0?minX-1:(minX+maxX)/2;
        int ty=dy<0?maxY+1:dy>0?minY-1:(minY+maxY)/2;
        if(std::abs(dx)>=std::abs(dy)) ty=(minY+maxY)/2;
        else tx=(minX+maxX)/2;
        if(tx>=0 && ty>=0 && tx<n && ty<n && !cached(sourceZoom,tx,ty)) prefetch={sourceZoom,tx,ty};
      }
      auto marker=[&](Coordinate c,uint16_t color) {
        auto w=project(c,v.zoom);
        int x=int(w.x)-left,y=top+int(w.y)-upper;
        if(x>=0 && x<mapWidth() && y>=top && y<bottom) {
          surface().fillCircle(x,y,7,TFT_WHITE); surface().fillCircle(x,y,5,color);
        }
      };
      for(int i=0;i<8;++i) if(map.waypoints[i].used) marker(map.waypoints[i].point,i==map.target?0xfbe0:0x07e0);
      if(gps.status().valid(now)) marker(gps.status().position,0x047f);
      int x=mapWidth()/2,y=top+h/2;
      surface().drawFastHLine(x-8,y,17,0xf800); surface().drawFastVLine(x,y-8,17,0xf800);
    }
    surface().resetViewport();
    mapFont(0);
    if(v.ready && map.showScale) {
      // Choose a readable physical scale instead of relying only on tile zoom.
      double metersPerPixel=40075016.69*cos(v.center.lat*geoPi/180)/worldSize(v.zoom);
      double unitsPerPixel=metersPerPixel*(map.metric?1.0:3.28084);
      double power=pow(10.0,floor(log10(unitsPerPixel*65)));
      double length=power;
      for(double factor:{1.0,2.0,5.0,10.0}) if(factor*power<=unitsPerPixel*85) length=factor*power;
      int width=int(length/unitsPerPixel);
      if(width>0 && width<=90) {
        char scale[24];
        if(map.metric && length>=1000) snprintf(scale,sizeof(scale),"%g km",length/1000);
        else if(!map.metric && length>=5280) snprintf(scale,sizeof(scale),"%g mi",length/5280);
        else snprintf(scale,sizeof(scale),"%g %s",length,map.metric?"m":"ft");
        surface().fillRoundRect(5,bottom-29,100,25,4,base);
        surface().drawFastHLine(11,bottom-9,width,ink);
        surface().drawFastVLine(11,bottom-12,4,ink);
        surface().drawFastVLine(11+width-1,bottom-12,4,ink);
        mapLabel(scale,55,bottom-20,94,ink,true);
      }
    }
    if(!found && pending.z>=0) {
      mapLabel("Loading map...",mapWidth()/2,top+h/2-15,mapWidth()-20,map.vector?0x2104:ink,true);
    } else if(!found) {
      mapLabel(v.ready?"No tiles at this location":"No offline map pack",mapWidth()/2,top+h/2-15,mapWidth()-20,map.vector?0x2104:ink,true);
      mapLabel(v.ready?"Pan, zoom out or reset view":"Copy maps to the SD card",mapWidth()/2,top+h/2+9,mapWidth()-16,map.vector?0x2104:ink,true);
    }
    int statusY=top+5,statusX=5;
    if(map.showGps && installed) {
      const char* status=!gps.on()?"GPS off":!gps.active()?"GPS paused":gps.status().valid(now)?"GPS fix":"No GPS fix";
      int w=surface().textWidth(status)+12;
      surface().fillRoundRect(statusX,statusY,w,22,4,base);
      mapLabel(status,statusX+w/2,statusY+11,w-6,gps.status().valid(now)&&gps.on()&&gps.active()?0x07e0:ink,true);
      statusX+=w+4;
    }
    if(map.showBattery && batteryMonitoring) {
      Text info=battery<0?"--":std::to_string(battery)+"%";
      int w=surface().textWidth(info.c_str())+40;
      if(statusX+w>zoomControls().x()-5) {statusX=5;statusY+=26;}
      surface().fillRoundRect(statusX,statusY,w,22,4,base);
      drawBattery(surface(),statusX+4,statusY+11,battery);
      mapLabel(info,statusX+35,statusY+11,w-39,ink);
      statusX+=w+4;
    }
    if(incomplete) {
      if(statusX>5) statusY+=26;
      int w=zoomControls().x()-10;
      surface().fillRoundRect(5,statusY,w,21,4,base);
      mapLabel("Incomplete map data",5+w/2,statusY+10,w-4,ink,true);
    }
    zoomButton(zoomControls(),1,v.ready && v.zoom<v.maxZoom);
    zoomButton(zoomControls(),-1,v.ready && v.zoom>v.minZoom);
    // Compact overlays keep the entire area above the navigation dock usable.
    if(v.ready && map.showZoom) {
      char info[32];
      snprintf(info,sizeof(info),"z%d",v.zoom);
      int w=std::min(mapWidth()-112,int(surface().textWidth(info))+14);
      surface().fillRoundRect(mapWidth()-w-5,bottom-29,w,25,4,base);
      mapLabel(info,mapWidth()-w/2-5,bottom-17,w-8,ink,true);
    }
    if(v.ready && map.showCoordinates) {
      char coords[48];
      snprintf(coords,sizeof(coords),"Center: %.5f, %.5f",v.center.lat,v.center.lon);
      int w=std::min(mapWidth()-10,int(surface().textWidth(coords))+14);
      int y=bottom-(map.showScale?52:29);
      // Zoom occupies the lower right. If both are enabled, keep coordinates
      // on the row above even when the distance scale is hidden.
      if(map.showZoom) y=bottom-52;
      surface().fillRoundRect(5,y,w,21,4,base);
      mapLabel(coords,5+w/2,y+10,w-8,ink,true);
    }
    int fy=bottom,fh=mapHeight()-fy;
    surface().fillRect(0,fy,mapWidth(),fh,card);
    // Six actions: home, GPS information, recenter, waypoints, rotate, settings.
    for(int i=0;i<6;++i) {
      int x=(2*i+1)*mapWidth()/12,cy=fy+fh/2-7;
      if(i==0) { surface().fillTriangle(x-9,cy,x,cy-9,x+9,cy,ink); surface().fillRect(x-6,cy,12,8,ink); }
      if(i==1) { uint16_t color=installed?sky:0x52aa; surface().drawCircle(x,cy,9,color); surface().drawFastHLine(x-13,cy,27,color); surface().drawFastVLine(x,cy-13,27,color); surface().fillCircle(x,cy,3,installed && gps.status().valid(now)?0x07e0:color); }
      if(i==2) { surface().fillTriangle(x,cy-11,x-8,cy+9,x+8,cy+9,!installed?0x52aa:map.follow?0x07e0:sky); surface().fillTriangle(x,cy+3,x-4,cy+9,x+4,cy+9,card); }
      if(i==3) { surface().fillCircle(x,cy-4,7,sky); surface().fillTriangle(x-6,cy,x+6,cy,x,cy+11,sky); surface().fillCircle(x,cy-4,3,card); }
      if(i==4) {
        // Original orientation icon: two offset device outlines and arrow.
        surface().drawRoundRect(x-11,cy-10,14,20,2,ink);
        surface().drawRoundRect(x-2,cy-3,16,11,2,sky);
        surface().drawFastHLine(x+5,cy-10,6,sky);
        surface().fillTriangle(x+11,cy-10,x+7,cy-13,x+7,cy-7,sky);
      }
      if(i==5) drawGlyph(surface(),I_GEAR,x,fy+(fh-dockSize)/2-5);
      const char* names[]={"Home","GPS","Center","Points","Rotate","Setup"};
      mapLabel(names[i],x,fy+fh-8,mapWidth()/6-2,!installed && (i==1 || i==2)?0x52aa:ink,true);
    }
    mapFont(ui.uiSize);
#ifdef POCKET_MAP_PROFILE
    if(map.vector) {
      uint32_t elapsed=micros()-started;
      ++drawCount;drawTotalUs+=elapsed;drawMaxUs=std::max(drawMaxUs,elapsed);
      if(drawCount>=20) {
        Serial.printf("[map] PCV%d z%d draw avg=%lu us max=%lu us reused=%lu/%lu tileLoad avg=%lu us n=%lu PSRAM free=%lu\n",
          map.vectorManifest.version,v.zoom,(unsigned long)(drawTotalUs/drawCount),(unsigned long)drawMaxUs,
          (unsigned long)reusedFrames,(unsigned long)drawCount,(unsigned long)(loadCount?loadTotalUs/loadCount:0),
          (unsigned long)loadCount,(unsigned long)ESP.getFreePsram());
        drawCount=drawTotalUs=drawMaxUs=reusedFrames=loadCount=loadTotalUs=0;
      }
    }
#endif
  }
  void gpsInfo(const Gps& gps,uint32_t now,bool metric) {
    auto& f=gps.status();
    bool valid=f.valid(now);
    char buf[40];
    int h=(ui.layout.bottom()-ui.layout.top())/10;
    surface().fillRoundRect(5,ui.layout.top()+1,SCR_W-10,h-2,4,card);
    ui.font(ui.layout.lineHeight(ui.uiSize)<=h?ui.uiSize:(ui.layout.lineHeight(1)<=h?1:0));
    ui.label("GPS receiver",10,ui.layout.top()+h/2,SCR_W-100,ink);
    drawToggle(surface(),SCR_W-54,ui.layout.top()+h/2,gps.on());
    field(1,"Status",!gps.on()?"--":!gps.active()?"Paused":gps.noData(now)?"No valid data":!f.talking(now)?"Waiting for data":valid?"Position fix":"Acquiring fix");
    snprintf(buf,sizeof(buf),"%u",f.satellites); field(2,"Satellites used",f.ggaFresh(now)?buf:"--");
    snprintf(buf,sizeof(buf),"%.6f",f.position.lat); field(3,"Latitude",valid?buf:"--");
    snprintf(buf,sizeof(buf),"%.6f",f.position.lon); field(4,"Longitude",valid?buf:"--");
    snprintf(buf,sizeof(buf),"%.1f %s",f.altitude*(metric?1:3.28084),metric?"m":"ft"); field(5,"Altitude",valid&&f.ggaFresh(now)&&f.hasAltitude?buf:"--");
    snprintf(buf,sizeof(buf),"%.1f %s",f.speed*(metric?1:0.621371),metric?"km/h":"mph"); field(6,"Speed",valid&&f.motionFresh(now)?buf:"--");
    snprintf(buf,sizeof(buf),"%.0f deg true",f.course); field(7,"Course",valid&&f.motionFresh(now)&&f.hasCourse?buf:"--");
    snprintf(buf,sizeof(buf),"%.1f",f.hdop); field(8,"HDOP",f.ggaFresh(now)&&f.hasHdop?buf:"--");
    int sendY=ui.layout.top()+9*h;
    surface().fillRoundRect(5,sendY+1,SCR_W-10,h-2,4,card);
    ui.font(0);
    ui.label("Send my location to mesh",10,sendY+h/2,SCR_W-65,ink);
    ui.label("Send >",SCR_W-50,sendY+h/2,46,sky);
    ui.footer();
  }
  int settingAt(int y) const {
    int top=ui.layout.top(),bottom=ui.layout.bottom()-28;
    return y>=top && y<bottom?(y-top)*6/(bottom-top):-1;
  }
  void settings(const MapData& map,bool gpsInstalled) {
    Text labels[]={map.vector?Text("Vector: ")+vectorModeName(map.vectorMode):map.topo?"Raster: Topographic":"Raster: Street",
      gpsInstalled?"Follow GPS":"GPS not installed",map.metric?"Units: Metric":"Units: Imperial",
      "Reset map view","Overlays / attribution",Text("Vector thickness: ")+std::to_string(map.vectorWidth)+" px"};
    int top=ui.layout.top(),h=ui.layout.bottom()-28-top;
    for(int i=0;i<6;++i) {
      int y=top+(i*h+5)/6,bottom=top+((i+1)*h+5)/6,cy=(y+bottom)/2;
      surface().fillRoundRect(7,y+2,SCR_W-14,bottom-y-4,5,card);
      int size=ui.uiSize;
      while(size>0 && ui.layout.lineHeight(size)>bottom-y-4) --size;
      ui.font(size);
      ui.label(labels[i],15,cy,SCR_W-(i==1?80:30),ink);
      if(i==1) drawToggle(surface(),SCR_W-54,cy,gpsInstalled && map.follow);
    }
    // Reserve the existing blank strip above the footer on both models.
    int diagnosticY=ui.layout.bottom()-14;
    bool ready=map.vectorStatus==VectorPackStatus::Ready1 || map.vectorStatus==VectorPackStatus::Ready2 || map.vectorStatus==VectorPackStatus::Ready3;
    ui.font(0);
    ui.label(vectorPackStatusText(map.vectorStatus),SCR_W/2,diagnosticY,SCR_W-12,ready?0x07e0:0xfbe0,true);
    ui.footer();
  }
  int optionAt(int y) const {
    int top=ui.layout.top(),bottom=ui.layout.bottom();
    return y>=top && y<bottom?(y-top)*7/(bottom-top):-1;
  }
  void options(const MapData& map) {
    const char* labels[]={"Immersive mode","GPS status","Battery level","Zoom level","Center coordinates","Distance scale","Map attribution"};
    const bool values[]={map.immersive,map.showGps,map.showBattery,map.showZoom,map.showCoordinates,map.showScale};
    int top=ui.layout.top(),h=ui.layout.bottom()-top;
    for(int i=0;i<7;++i) {
      int y=top+(i*h+6)/7,bottom=top+((i+1)*h+6)/7,cy=(y+bottom)/2;
      surface().fillRoundRect(7,y+2,SCR_W-14,bottom-y-4,5,card);
      ui.font(0);ui.label(labels[i],15,cy,SCR_W-80,ink);
      if(i<6) drawToggle(surface(),SCR_W-54,cy,values[i]);
      else ui.label(">",SCR_W-25,cy,16,sky);
    }
    ui.font(ui.uiSize);ui.footer();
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
