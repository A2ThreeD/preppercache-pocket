// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../core/PowerSettings.h"
#include "../hardware/Board.h"
#include "../core/MeshEditor.h"
#include "../core/NoteEditor.h"
#include "../services/BleKeyboard.h"
#include "../services/Document.h"
#include "../services/Triage.h"
#include "../services/Jpeg.h"
#include <SD_MMC.h>
#include "Layout.h"
#include "Artwork.h"
#include <algorithm>
#include "project_info.h"
#include "qrcodegen.h"
#include "generated/pocket_logo.h"

namespace pocket {
class Display {
  TFT_eSprite& gfx;
  enum : uint16_t { ink=0xf7df, sky=0x3dbf, base=0x10e4, card=0x2146, muted=0xb63a };
public:
  uint8_t uiSize=1,docSize=0;
  void font(int size) {
    if (size==0) gfx.setTextFont(2);
    else gfx.setFreeFont(size==1?&FreeSans9pt7b:&FreeSans12pt7b);
  }
  const Layout layout{SCR_W, SCR_H};
  explicit Display(Board& board) : gfx(board.canvas()) {}
  void label(const Text& text, int x, int y, int width, uint16_t color, bool center=false) {
    gfx.setTextDatum(center ? MC_DATUM : ML_DATUM);
    gfx.setTextColor(color);
    Text shown = text;
    if (gfx.textWidth(shown.c_str()) > width) {
      int limit=width-gfx.textWidth("...")-2;
      while (!shown.empty() && gfx.textWidth(shown.c_str()) > limit) shown.pop_back();
      shown += "...";
    }
    gfx.drawString(shown.c_str(), x, y);
  }
  int advance(char c,int size) {
    if (size && c>=32 && c<=126) {
      const auto& face=size==1?FreeSans9pt7b:FreeSans12pt7b;
      return face.glyph[c-32].xAdvance;
    }
    char glyph[] = {c,0};
    return gfx.textWidth(glyph,2);
  }
  void splash() {
    gfx.fillScreen(base);
    gfx.drawBitmap((SCR_W-POCKET_LOGO_W)/2, (SCR_H-POCKET_LOGO_H)/2-10,
                   POCKET_LOGO, POCKET_LOGO_W, POCKET_LOGO_H, ink);
    gfx.setTextFont(2);
    label(FW_VERSION, SCR_W/2, SCR_H-20, SCR_W, sky, true);
  }
  uint8_t radioStatus=0;
  void header(const Text& title, int battery, bool showBattery, bool main=false) {
    gfx.fillScreen(base);
    int cy=layout.top()/2;
    // Two compact rows on the right reserve the same title width for AA and Li-ion.
    int statusLeft=SCR_W-94;
    int iconY=showBattery?cy-10:cy;
    const RadioStatus icons[]={StatusWifi,StatusGps,StatusBluetooth,StatusMesh};
    for (int i=0;i<4;++i)
      drawRadioStatus(gfx,icons[i],statusLeft+11+22*i,iconY,radioStatus & icons[i]);
    int left=9;
    if (main) {
      drawPocketMark(gfx,20,cy,ink);
      left=37;
    }
    font(uiSize);
    int width=statusLeft-left-5;
    if (gfx.textWidth(title.c_str())>width) font(0);
    label(title,left,cy,width,ink);
    if (showBattery) {
      font(0);
      char value[10]="--";
      if (battery>=0) snprintf(value,sizeof(value),"%d%%",battery);
      int textX=SCR_W-8-gfx.textWidth(value);
      drawBattery(gfx,textX-34,cy+10,battery);
      label(value,textX,cy+10,36,ink);
    }
    gfx.drawFastHLine(8,layout.top()-1,SCR_W-16,card);
    font(uiSize);
  }
  int shift=0;
  void beginContent(int top,int height,int offset) {
    shift=offset;
    gfx.setViewport(0,top,SCR_W,height,false);
    gfx.fillRect(0,top,SCR_W,height,base);
    font(uiSize);
  }
  void endContent() {
    gfx.resetViewport();
    shift=0;
  }
  void row(int slot,const Text& name,int count=-1,unsigned rgb=0x38b6ff,const char* id=nullptr) {
    int h=layout.rowHeight(),y=layout.top()+slot*h+shift,cy=y+h/2;
    gfx.fillRoundRect(7,y+3,SCR_W-14,h-6,7,card);
    int left=24,right=SCR_W-15;
    if (id) {
      drawCategory(gfx,12,cy,id,rgb);
      left=12+symbolSize+14;
    } else gfx.fillRoundRect(12,y+10,4,h-20,2,gfx.color565(rgb>>16,rgb>>8,rgb));
    if (count>=0) {
      char total[12];
      snprintf(total,sizeof(total),"%d",count);
      right-=gfx.textWidth(total);
      label(total,right,cy,SCR_W-right,muted);
      right-=7;
    }
    // Preserve a complete single-line label when the normal font fits.
    bool compact=uiSize && gfx.textWidth(name.c_str())>right-left &&
                 gfx.textWidth(name.c_str(),2)<=right-left;
    if (compact) font(0);
    label(name,left,cy,right-left,ink);
    if (compact) font(uiSize);
  }
  void triage(const TriNode& node) {
    font(SCR_W==240?0:uiSize);
    Text words=node.q;
    int y=layout.top()+11;
    while (!words.empty()) {
      size_t end=words.size();
      while (gfx.textWidth(words.substr(0,end).c_str())>SCR_W-20) {
        auto space=words.rfind(' ',end-1);
        if (space==Text::npos || !space) break;
        end=space;
      }
      label(words.substr(0,end),10,y,SCR_W-20,ink);
      words.erase(0,end+1);
      y+=SCR_W==240?18:23;
    }
    int h=layout.answerHeight();
    font(uiSize);
    for (int i=0;i<node.n;i++)
      if (gfx.textWidth(node.o[i].label)>SCR_W-28) font(0);
    for (int i=0;i<node.n;i++) {
      int top=layout.answersTop()+i*h;
      gfx.fillRoundRect(7,top+2,SCR_W-14,h-4,6,card);
      label(node.o[i].label,14,top+h/2,SCR_W-28,ink);
    }
    footer();
  }
  // At most two illustrations intersect a viewport. Cache only scaled
  // thumbnails in PSRAM, falling back to direct decoding on allocation failure.
  struct Preview {
    uint16_t* pixels=nullptr;
    Text path;
    int width=0,height=0;
    void drawPixel(int x,int y,uint16_t color) { pixels[y*width+x]=color; }
    void clear() { free(pixels); pixels=nullptr; path.clear(); }
  } previews[2];
  void clearPreviews() { for (auto& item:previews) item.clear(); }
  bool preview(const Text& path,Box area,int index) {
    auto& item=previews[index%2];
    if (item.path!=path || item.width!=area.w || item.height!=area.h) {
      item.clear();
      item.width=area.w;
      item.height=area.h;
      item.pixels=static_cast<uint16_t*>(ps_malloc(area.w*area.h*2));
      if (!item.pixels) return picture(path,area);
      std::fill_n(item.pixels,area.w*area.h,uint16_t(card));
      fs::File file=SD_MMC.open(path.c_str(),FILE_READ);
      if (!file || file.isDirectory() || file.size()>1024*1024 ||
          !Jpeg<fs::File,Preview>(file,item).render({0,0,area.w,area.h})) {
        item.clear();
        item.path=path; // Avoid retrying a missing image on every drag frame.
        return false;
      }
      item.path=path;
    }
    if (!item.pixels) return false;
    bool swap=gfx.getSwapBytes();
    gfx.setSwapBytes(true);
    gfx.pushImage(area.x,area.y,area.w,area.h,item.pixels);
    gfx.setSwapBytes(swap);
    return true;
  }
  struct Hit { Box area; Text path; } hits[2];
  int hitCount=0;
  bool pickPicture(int x,int y) {
    if (y<layout.top()+4 || y>=layout.top()+4+layout.textRows(docSize)*layout.lineHeight(docSize)) return false;
    for (int i=0;i<hitCount;i++) if (hits[i].area.contains(x,y)) {
      picturePath=hits[i].path;
      return true;
    }
    return false;
  }
  Text picturePath;
  bool picture(const Text& path,Box area) {
    fs::File file=SD_MMC.open(path.c_str(),FILE_READ);
    if (file && !file.isDirectory() && file.size()<=1024*1024 &&
        Jpeg<fs::File,TFT_eSprite>(file,gfx).render(area)) return true;
    gfx.fillRect(area.x,area.y,area.w,area.h,card);
    font(0);
    label("Image unavailable",SCR_W/2,area.y+area.h/2,area.w,muted,true);
    return false;
  }
  void enlarged() {
    gfx.fillScreen(TFT_BLACK);
    picture(picturePath,{0,0,SCR_W,layout.bottom()});
    footer();
  }
  void page(const Document& doc,int first) {
    hitCount=0;
    int n=layout.textRows(docSize)+(shift!=0),step=layout.lineHeight(docSize);
    int y=layout.top()+4+shift;
    for (size_t i=0;i<doc.pictures.size();++i) {
      const auto& pic=doc.pictures[i];
      if (pic.line+pic.rows<=first || pic.line>=first+n) continue;
      Box area{8,y+(pic.line-first)*step,SCR_W-16,step*pic.rows-4};
      if (preview(pic.path,area,i)) {
        if (hitCount<2) hits[hitCount++]={area,pic.path};
      } else {
        gfx.fillRect(area.x,area.y,area.w,area.h,card);
        font(0);
        label("Image unavailable",SCR_W/2,area.y+area.h/2,area.w,muted,true);
      }
    }
    font(docSize);
    for (int i=0;i<n && first+i<doc.lines();++i) {
      Text line=doc.line(first+i);
      if (!line.empty()) label(line,8,y+step/2+i*step,SCR_W-16,ink);
    }
    font(uiSize);
  }
  void setting(int index,const char* name,const char* value=nullptr,int toggle=-1) {
    int h=layout.settingHeight(),y=layout.top()+(index+1)*h,cy=y+h/2;
    if (uiSize==2) font(1);
    gfx.fillRoundRect(7,y+1,SCR_W-14,h-2,6,card);
    if (value && (gfx.textWidth(name)+gfx.textWidth(value)>SCR_W-44 || gfx.textWidth(value)>80)) font(0);
    int valueWidth=value?gfx.textWidth(value):0;
    label(name,15,cy,value?SCR_W-42-valueWidth:SCR_W-100,ink);
    if (toggle>=0) {
      int x=SCR_W-54;
      gfx.fillRoundRect(x,cy-9,38,18,9,toggle?0x05b2:0x526b);
      gfx.fillCircle(x+(toggle?29:9),cy,7,TFT_WHITE);
    } else if (value) {
      label(value,SCR_W-17-valueWidth,cy,valueWidth+2,sky);
    } else gfx.fillTriangle(SCR_W-24,cy-6,SCR_W-24,cy+6,SCR_W-17,cy,sky);
    font(uiSize);
  }
  void brightness(int level) {
    int h=layout.settingHeight(),top=layout.top(),cy=top+h/2;
    if (uiSize==2) font(1);
    gfx.fillRoundRect(7,top+1,SCR_W-14,h*2-2,6,card);
    label("Brightness",15,cy,SCR_W-82,ink);
    char pct[8];
    snprintf(pct,sizeof(pct),"%d%%",(level*100+127)/255);
    label(pct,SCR_W-16-gfx.textWidth(pct),cy,60,sky);
    cy+=h-2;
    int x=layout.sliderX(level);
    gfx.fillRoundRect(20,cy-3,SCR_W-40,6,3,0x52cb);
    if (x>20) gfx.fillRect(20,cy-3,x-20,6,sky);
    gfx.fillCircle(x,cy,10,sky);
    gfx.fillCircle(x,cy,6,TFT_WHITE);
    font(uiSize);
  }
  void settings(int level) {
    const char* sizes[]={"Normal","Large","XL"};
    brightness(level);
    setting(1,"UI font",sizes[uiSize]);
    setting(2,"Reader font",sizes[docSize]);
    setting(3,"Touch / display");
    setting(4,"BLE keyboard");
    setting(5,"Power / sleep");
    setting(6,"Info / About");
  }
  void reboot() {
    font(0);
    label("Mesh history will be cleared.",SCR_W/2,layout.top()+layout.settingHeight(),SCR_W-12,muted,true);
    font(uiSize);
    setting(2,"Cancel");
    setting(3,"Reboot now");
    footer();
  }
  void profiles(const PowerSettings& power) {
    font(0);
    label("Select a profile to apply it",SCR_W/2,layout.top()+layout.settingHeight()/2,SCR_W-12,muted,true);
    char active[48];
    snprintf(active,sizeof(active),"Active: %s / %u MHz",power.preset().name,unsigned(power.preset().mhz));
    label(active,SCR_W/2,layout.top()+3*layout.settingHeight()/2,SCR_W-12,sky,true);
    font(uiSize);
    setting(1,"Custom","Saved settings");
    setting(2,"Max battery","25% / 30 sec");
    setting(3,"Balanced","45% / 1 min");
    setting(4,"Performance","100% / 5 min");
    font(0);
    label("Brightness / screen timeout",SCR_W/2,layout.top()+13*layout.settingHeight()/2,SCR_W-12,muted,true);
    label("Reselect to reset a preset",SCR_W/2,layout.top()+15*layout.settingHeight()/2,SCR_W-12,muted,true);
    font(uiSize);
    footer();
  }
  void powerSettings(const PowerSettings& power,bool supported,bool blocked,bool fault) {
    font(0);
    label(power.batteryMonitoring()?"Tap a value to change it":"AA battery gauge disabled",SCR_W/2,layout.top()+layout.settingHeight()/2,SCR_W-12,muted,true);
    font(uiSize);
    setting(0,"Profile",power.preset().name);
    setting(1,"Battery type",power.batteryLabel());
    setting(2,"Screen off",screenOptions[power.screen].label);
    if (supported) {
      setting(3,"Light sleep",nullptr,power.light);
      setting(4,"Deep sleep",nullptr,power.deep);
      setting(5,"Deep after off",deepOptions[power.deepDelay].label);
      font(0);
      int y=layout.top()+7*layout.settingHeight()+layout.settingHeight()/2;
      label(fault?"Sleep unavailable; screen only":blocked?"MCU sleep paused by active tools":power.deep?"Deep sleep restarts Pocket":"Tap screen to wake",SCR_W/2,y,SCR_W-12,muted,true);
      font(uiSize);
    } else {
      font(0);
      label("Screen blanking only",SCR_W/2,layout.top()+4*layout.settingHeight()+layout.settingHeight()/2,SCR_W-12,muted,true);
      font(uiSize);
    }
  }
  void touchControls(bool smooth,bool momentum,bool swipe,bool invert) {
    font(0);
    label("Drag up or down to scroll",SCR_W/2,layout.top()+layout.settingHeight()/2,SCR_W-12,muted,true);
    label("Swipe left or right to page",SCR_W/2,layout.top()+layout.settingHeight()*3/2,SCR_W-12,muted,true);
    font(uiSize);
    setting(1,"Smooth scroll",nullptr,smooth);
    setting(2,"Momentum",nullptr,momentum);
    setting(3,"Swipe pages",nullptr,swipe);
    setting(4,"Invert colors",nullptr,invert);
  }
  void keyboardSettings(const BleKeyboard& kb,bool pairing) {
    font(0);
    char code[32];
    if(kb.passkey()<1000000) {
      snprintf(code,sizeof(code),"Type %06lu then Enter", (unsigned long)kb.passkey());
      label(code,SCR_W/2,layout.top()+layout.settingHeight()/2,SCR_W-12,sky,true);
    } else label(kb.status(),SCR_W/2,layout.top()+layout.settingHeight()/2,SCR_W-12,muted,true);
    font(uiSize);
    if(pairing) {
      for(int i=0;i<kb.count;++i) {
        const auto& d=kb.found[i];
        char suffix[5];
        snprintf(suffix,sizeof(suffix),"%02X%02X",d.address[4],d.address[5]);
        setting(i+1,d.name[0]?d.name:"HID device",suffix);
      }
      setting(6,"Scan again");
    } else {
      setting(1,"Bluetooth",nullptr,kb.enabled);
      setting(2,"Hide touch keys",nullptr,kb.hideTouch);
      setting(3,"Pair keyboard");
      setting(4,"Reconnect saved");
      setting(5,"Forget keyboard");
      font(0);
      label(kb.paired.valid()?(kb.paired.name[0]?kb.paired.name:"Saved HID device"):"No saved keyboard",
            SCR_W/2,layout.top()+7*layout.settingHeight()+layout.settingHeight()/2,SCR_W-12,muted,true);
      font(uiSize);
    }
    footer();
  }
  void stat(int index,const char* key,const char* value) {
    int h=(layout.reloadY()-layout.top())/8;
    int y=layout.top()+index*h;
    if (index%2==0) gfx.fillRoundRect(7,y,SCR_W-14,h,4,card);
    if (gfx.textWidth(key)+gfx.textWidth(value)>SCR_W-38) font(0);
    int left=SCR_W-14-gfx.textWidth(value);
    label(key,14,y+h/2,left-20,muted);
    label(value,left,y+h/2,SCR_W-left,ink);
    font(uiSize);
  }
  void reloadButton(bool sharing) {
    int y=layout.reloadY(),h=layout.rowHeight();
    gfx.fillRoundRect(7,y+3,SCR_W-14,h-6,6,card);
    label(sharing?"Stop Wi-Fi + reload SD":"Reload SD card",SCR_W/2,y+h/2,SCR_W-24,sky,true);
  }
  void footer(const Text& left="",const Text& right="",const Text& pages="") {
    int h=SCR_H-layout.bottom(),y=layout.bottom()+h/2,cell=SCR_W/4;
    gfx.fillRect(0,layout.bottom(),SCR_W,h,card);
    font(SCR_W==240 || uiSize==2?0:uiSize);
    int x=(cell-gfx.textWidth("Back")-20)/2;
    backArrow(gfx,x,y,ink);
    label("Back",x+20,y,cell-20,ink);
    x=3*cell+(cell-gfx.textWidth("Home")-20)/2;
    gfx.fillTriangle(x,y,x+8,y-8,x+16,y,ink);
    gfx.fillRect(x+3,y,11,7,ink);
    gfx.fillRect(x+7,y+2,3,5,card);
    label("Home",x+20,y,cell-20,ink);
    for (int split:{cell,3*cell}) gfx.fillRect(split,y-10,1,20,0x4269);
    if (!pages.empty()) {
      int cx=SCR_W/2;
      if (!left.empty()) gfx.fillTriangle(cell+8,y,cell+17,y-7,cell+17,y+7,sky);
      if (!right.empty()) gfx.fillTriangle(3*cell-8,y,3*cell-17,y-7,3*cell-17,y+7,sky);
      font(0);
      label(pages,cx,y,2*cell-40,muted,true);
    } else {
      if (gfx.textWidth(left.c_str())>cell-4 || gfx.textWidth(right.c_str())>cell-4) font(0);
      label(left,cell+cell/2,y,cell-4,sky,true);
      label(right,2*cell+cell/2,y,cell-4,sky,true);
    }
    font(uiSize);
  }
  void settingsFooter() {
    footer();
    int cell=SCR_W/4,top=layout.bottom(),h=SCR_H-top;
    for (int i=1;i<=2;++i) {
      int x=i*cell,cx=x+cell/2;
      gfx.fillRoundRect(x+3,top+3,cell-6,h-6,6,base);
      int iconY=top+h/2-7;
      if (i==1) drawProfileIcon(gfx,cx,iconY,sky,base);
      else drawRebootIcon(gfx,cx,iconY,sky,base);
      font(0);
      label(i==1?"Profile":"Reboot",cx,top+h-12,cell-8,ink,true);
    }
    font(uiSize);
  }
  void sendButton() {
    int cell=SCR_W/4,top=layout.bottom(),height=SCR_H-top,cy=top+height/2;
    int x=2*cell+3,w=cell-6;
    gfx.fillRoundRect(x,top+5,w,height-10,7,0x047f);
    int px=x+4,py=cy-7;
    gfx.fillTriangle(px,py,px+15,cy,px,cy+7,TFT_WHITE);
    gfx.fillTriangle(px+1,cy-2,px+11,cy,px+1,cy+2,0x047f);
    font(0);
    label("Send",x+w-5-gfx.textWidth("Send"),cy,w-20,TFT_WHITE);
    font(uiSize);
  }
  void quickConfirm(const char* message) {
    font(0);
    label("Review message",12,layout.top()+18,SCR_W-24,muted);
    font(uiSize);
    Text remaining=message;
    int y=layout.top()+48;
    while (!remaining.empty() && y<layout.bottom()-12) {
      size_t end=remaining.size();
      while (end>1 && gfx.textWidth(remaining.substr(0,end).c_str())>SCR_W-24) {
        auto space=remaining.rfind(' ',end-1);
        if (space==Text::npos || !space) { --end; break; }
        end=space;
      }
      label(remaining.substr(0,end),12,y,SCR_W-24,ink);
      remaining.erase(0,end);
      while (!remaining.empty() && remaining[0]==' ') remaining.erase(0,1);
      y+=uiSize==2?32:24;
    }
    footer();
    sendButton();
  }
  void homePager(int page,int total,bool swipe) {
    int y=layout.bottom()-14;
    gfx.fillRect(0,y-14,SCR_W,28,base);
    if (page>0) gfx.fillTriangle(23,y,33,y-7,33,y+7,sky);
    if (page+1<total) gfx.fillTriangle(SCR_W-23,y,SCR_W-33,y-7,SCR_W-33,y+7,sky);
    char info[32];
    snprintf(info,sizeof(info),"%s   %d / %d",swipe?"Swipe":"Page",page+1,total);
    label(info,SCR_W/2,y,SCR_W-74,muted,true);
  }
  void pager(int page,int total) {
    char info[24];
    snprintf(info,sizeof(info),"%d/%d",page+1,total);
    footer(page?"<":"",page+1<total?">":"",info);
  }
  void dock(bool sharing,bool mesh,bool unread) {
    drawDock(gfx,SCR_W,layout.bottom(),SCR_H-layout.bottom(),sharing,mesh,unread);
  }
  void qr(const Text& payload,int top,int bottom,bool inverted) {
    uint8_t image[qrcodegen_BUFFER_LEN_FOR_VERSION(6)];
    uint8_t work[sizeof(image)];
    if (!qrcodegen_encodeText(payload.c_str(),work,image,qrcodegen_Ecc_MEDIUM,
                              1,6,qrcodegen_Mask_AUTO,true)) {
      label("QR unavailable",SCR_W/2,(top+bottom)/2,SCR_W,muted,true);
      return;
    }
    int modules=qrcodegen_getSize(image);
    int size=layout.qrSize(modules,bottom-top);
    int scale=size/(modules+8);
    int x=(SCR_W-size)/2,y=(top+bottom-size)/2;
    // Keep a four-module white border even with panel inversion enabled.
    gfx.fillRect(x,y,size,size,inverted?TFT_BLACK:TFT_WHITE);
    for (int r=0;r<modules;r++) for (int c=0;c<modules;c++)
      if (qrcodegen_getModule(image,c,r))
        gfx.fillRect(x+(4+c)*scale,y+(4+r)*scale,scale,scale,inverted?TFT_WHITE:TFT_BLACK);
  }
  void wifiDetail(int slot,const char* key,const Text& value,uint16_t color) {
    int h=layout.wifiRowHeight(),y=layout.wifiDetailsTop()+slot*h;
    if (!(slot%2)) gfx.fillRoundRect(6,y,SCR_W-12,h,4,card);
    font(SCR_W==240?0:uiSize);
    if (gfx.textWidth(key)+gfx.textWidth(value.c_str())>SCR_W-32) font(0);
    int left=SCR_W-12-gfx.textWidth(value.c_str());
    label(key,12,y+h/2,left-18,muted);
    label(value,left,y+h/2,SCR_W-left,color);
  }
  void wifi(bool active,const Text& payload,const char* password,const Text& url,
            unsigned clients,const Text& error,bool inverted) {
    if (active) {
      label("Scan to Connect",SCR_W/2,(layout.top()+layout.wifiQrTop())/2,SCR_W-12,ink,true);
      qr(payload,layout.wifiQrTop(),layout.wifiDetailsTop(),inverted);
      wifiDetail(0,"SSID",DEFAULT_SSID,ink);
      wifiDetail(1,"Password",password[0]?password:"None",ink);
      wifiDetail(2,"Address",url,sky);
      char count[20];
      snprintf(count,sizeof(count),"%u / 2",clients);
      wifiDetail(3,"Connected",count,clients?0x67f3:ink);
    } else {
      int cy=(layout.top()+layout.bottom())/2;
      label("Wi-Fi is off",SCR_W/2,cy-35,SCR_W-14,ink,true);
      label(DEFAULT_SSID,SCR_W/2,cy,SCR_W-14,sky,true);
      font(0);
      label(error.empty()?"Tap Wi-Fi below to share":error,SCR_W/2,cy+33,SCR_W-14,
            error.empty()?muted:0xfda0,true);
    }
    footer();
    int cy=(layout.bottom()+SCR_H)/2;
    drawGlyph(gfx,I_WIFI,SCR_W/2-24,cy-dockSize/2);
    if (!active) {
      for (int i=-dockSize/3;i<=dockSize/3;++i)
        gfx.fillRect(SCR_W/2-25+i,cy+i-1,3,4,0xfffe);
    }
    label(active?"On":"Off",SCR_W/2+16,cy,42,active?0x67f3:muted,true);
    font(uiSize);
  }
  void meshSettings(bool active,const char* name,int peers) {
    row(0,"Mesh radio");
    int cy=layout.top()+layout.rowHeight()/2;
    gfx.fillRoundRect(SCR_W-54,cy-9,38,18,9,active?0x05b2:0x526b);
    gfx.fillCircle(SCR_W-54+(active?29:9),cy,7,TFT_WHITE);
    row(1,Text("Name   ")+name);
    row(2,"Public broadcasts");
    row(3,"Channel 6");
    row(4,"Nearby",peers);
    footer();
  }
  void chatBar(int page,int total) {
    int y=layout.bottom(),cy=(y+SCR_H)/2;
    gfx.fillRect(0,y,SCR_W,SCR_H-y,0x2188);
    backArrow(gfx,SCR_W/12-8,cy,ink);
    const Glyph icons[]={I_GEAR,I_NEARBY,I_QUICK,I_TYPE,I_HOME};
    for (int i=0;i<5;++i) drawGlyph(gfx,icons[i],(2*i+3)*SCR_W/12,cy-dockSize/2);
    font(0);
    gfx.fillRect(0,y-30,SCR_W,30,base);
    if (page+1<total) label("< Older",35,y-15,68,sky,true);
    if (page>0) label("Newer >",SCR_W-35,y-15,68,sky,true);
    label("Public chat",SCR_W/2,y-15,SCR_W-140,muted,true);
    font(uiSize);
  }
  void bubble(int slot,const MeshState::Message& message) {
    int h=layout.chatHeight(),y=layout.top()+slot*h+shift;
    int x=message.mine?28:7,w=SCR_W-35;
    gfx.fillRoundRect(x,y+3,w,h-6,9,message.mine?0x11ec:card);
    font(0);
    const char* sender=message.mine?"You":message.frame.name;
    label(sender,x+10,y+16,w-20,sky);
    if (message.mine) {
      const char* state=message.ack[0]?"Acknowledged":message.failed?"Failed":"No receipt";
      label(state,x+w-10-gfx.textWidth(state),y+16,w-50,message.failed?0xfb49:muted);
    }
    font(uiSize);
    label(message.frame.text,x+10,y+h/2+10,w-20,ink);
  }
  void keyboard(const MeshEditor& edit,bool touchKeys=true,bool connected=false) {
    int top=touchKeys?layout.keyboardTop():layout.bottom()-30,h=layout.keyHeight();
    font(0);
    char count[12];
    snprintf(count,sizeof(count),"%u/%u",unsigned(edit.value().size()),unsigned(edit.limit()));
    label(edit.waypoint?"Waypoint name":edit.naming?"Public device name":connected?"BLE / Broadcast":"Broadcast to all",10,layout.top()+12,SCR_W-70,muted);
    label(count,SCR_W-33,layout.top()+12,60,sky,true);
    gfx.fillRoundRect(6,layout.top()+24,SCR_W-12,top-layout.top()-29,6,card);
    Text lines[5];
    int last=0;
    for (char c:edit.value()) {
      if (gfx.textWidth((lines[last]+c).c_str())>SCR_W-36) ++last;
      lines[last]+=c;
    }
    lines[last]+="|";
    int first=last>2?last-2:0;
    for (int i=first;i<=last;i++)
      label(lines[i],13,layout.top()+35+(i-first)*17,SCR_W-26,ink);
    if(!touchKeys) {
      label("BLE keyboard / Enter to submit",SCR_W/2,layout.bottom()-16,SCR_W-10,sky,true);
    }
    if(touchKeys) for (int r=0;r<4;++r) {
      const char* keys=r==3?nullptr:edit.row(r);
      int n=keys?strlen(keys):4;
      for (int k=0;k<n;++k) {
        int x=k*SCR_W/n,w=(k+1)*SCR_W/n-x,y=top+r*h;
        gfx.fillRoundRect(x+1,y+2,w-2,h-4,4,r==3?0x11ec:card);
        font(keys?uiSize:0);
        label(keys?Text(1,keys[k]):Text(edit.control(k)),x+w/2,y+h/2,w-4,ink,true);
      }
    }
    footer(edit.naming?"Clear":"",edit.naming?"Save":"");
    if (!edit.naming) sendButton();
  }
  void noteEditor(NoteEditor& edit,bool editing,bool touchKeys) {
    const int top=layout.noteTop(), bottom=layout.noteBottom(touchKeys);
    const int rows=layout.noteRows(touchKeys);
    font(0);
    const char* controls[]={ "Page up", "Page down", editing?(touchKeys?"Hide keys":"Show keys"):"Delete" };
    for(int i=0;i<3;++i) {
      int x=i*SCR_W/3,w=(i+1)*SCR_W/3-x;
      gfx.fillRoundRect(x+3,layout.top()+3,w-6,22,4,card);
      label(controls[i],x+w/2,layout.top()+14,w-8,i==2&&!editing?0xfb49:sky,true);
    }
    gfx.fillRoundRect(6,top,SCR_W-12,bottom-top-2,5,card);
    // GLCD font is monospace; 2x gives 12 px cells and a legible 16 px glyph.
    gfx.setTextFont(1); gfx.setTextSize(2); gfx.setTextDatum(TL_DATUM); gfx.setTextColor(ink);
    for(int r=0;r<rows;++r) {
      size_t line=edit.first+r;
      if(line>=edit.lines.size()) break;
      const auto& span=edit.lines[line];
      Text text=edit.text.substr(span.start,span.end-span.start);
      gfx.drawString(text.c_str(),12,top+3+r*18);
      if(editing && line==edit.lineAt(edit.cursor)) {
        int col=edit.cursor-span.start;
        gfx.drawFastVLine(12+col*12,top+3+r*18,16,sky);
      }
    }
    gfx.setTextSize(1); font(0);
    if(edit.text.empty() && !editing) label("Empty note - tap Edit",12,top+13,SCR_W-24,muted);
    if(touchKeys) {
      int keyTop=layout.keyboardTop(),h=layout.keyHeight();
      for(int r=0;r<4;++r) {
        const char* keys=r==3?nullptr:edit.keys.row(r);
        int n=keys?strlen(keys):5;
        for(int k=0;k<n;++k) {
          int x=k*SCR_W/n,w=(k+1)*SCR_W/n-x,y=keyTop+r*h;
          gfx.fillRoundRect(x+1,y+2,w-2,h-4,4,r==3?0x11ec:card);
          font(keys?uiSize:0);
          label(keys?Text(1,keys[k]):Text(edit.control(k)),x+w/2,y+h/2,w-4,ink,true);
        }
      }
    }
    footer(editing?"Discard":"Rename",editing?"Save":"Edit");
  }
  void noteConfirm(bool deleting) {
    row(0,deleting?"Delete this note?":"Discard unsaved changes?");
    row(1,deleting?"Yes, delete":"Yes, discard",-1,0xed5a65);
    row(2,"Cancel",-1,0x66cc77);
    footer();
  }
};
}
