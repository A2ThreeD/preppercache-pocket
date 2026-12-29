// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Navigation.h"
#include "QuickMessages.h"
#include "../ui/Display.h"
#include "../ui/MapDisplay.h"
#include "../services/Card.h"
#include "../services/Hotspot.h"
#include "../services/Mesh.h"
#include "../services/MeshPreferences.h"
#include "battery.h"
#include <Preferences.h>

namespace pocket {
static const char* const waypointNames[]={"Custom name", "HOME", "VEH-CAR", "CMP-BASE", "CMP-LAKE", "CMP-RIDGE", "CMP-01", "WTR-SPRNG", "WTR-CREEK", "WTR-FILTR", "WTR-CACHE", "TRL-HEAD", "TRL-JCT1", "TRL-FORK", "TRL-PASS", "TRL-SUMMT", "HAZ-CLIFF", "HAZ-SWAMP", "HAZ-ROCKS", "HAZ-AVAL", "HAZ-SHOAL", "VEH-PARK", "VEH-TRUCK", "VEH-LAUNCH", "VEH-FUEL", "EMG-EXIT", "EMG-CELL", "EMG-MED", "EMG-SHELT", "POI-VIEW", "POI-DROP", "POI-STAND", "POI-REEF"};
class Application {
  Board board;
  Display ui{board};
  MapDisplay mapUi{board,ui};
  MapData maps;
  Gps gps;
  int waypointIndex=-1;
  bool mapDrag=false, mapMoved=false, deletePending=false;
  int mapX=0,mapY=0,mapLastX=0,mapLastY=0;
  uint32_t mapRefresh=0;
  Navigation nav;
  Library library;
  Hotspot hotspot;
  Mesh mesh;
  MeshEditor editor;
  MeshState::Message selected{};
  uint32_t refreshed=0,shownRevision=0;
  int shownPeers=0;
  MeshState::Message visible[7]{};
  bool shownUnread=false;
  int quickSelection=-1;
  Document document;
  Preferences settings;
  Idle idle;
  Flashlight flashlight;
  ScrollGesture gesture;
  bool smooth=true,momentum=true,tracking=false;
  int chatShift=0;
  Text title, error;
  int category=0, book=0, battery=-1;
  uint8_t level=200,beforeSlide=200;
  bool swipe=true,inverted=false,sliding=false,cardMounted=false;
  int millivolts=0;
  uint64_t totalBytes=0,freeBytes=0;
  bool down=false, mounted=false, booksReady=false, writable=false;
  uint32_t sampled=0,clientsChecked=0;
  unsigned shownClients=0;

  int capacity() const {
    if (nav.current().screen==Screen::Inbox) return ui.layout.chatRows();
    return nav.current().screen == Screen::Reader ? ui.layout.textRows(ui.docSize) : ui.layout.rows();
  }
  int waypointSlot(int index) const {
    int slots[8], n=0;
    for(int i=0;i<8;++i) if(maps.waypoints[i].used) slots[n++]=i;
    for(int i=1;i<n;++i) {
      int slot=slots[i], j=i;
      while(j>0) {
        const char* a=maps.name(slots[j-1]);
        const char* b=maps.name(slot);
        if(!*b || (*a && strcasecmp(a,b)<=0)) break;
        slots[j]=slots[j-1]; --j;
      }
      slots[j]=slot;
    }
    return index>=0 && index<n?slots[index]:-1;
  }
  int count() const {
    switch (nav.current().screen) {
      case Screen::Quick: return quickMessageCount;
      case Screen::WaypointNames: return sizeof(waypointNames)/sizeof(waypointNames[0]);
      case Screen::Waypoints: {
        int n=2;
        for(auto& wp:maps.waypoints) if(wp.used) ++n;
        return n;
      }
      case Screen::Nearby: return mesh.peers;
      case Screen::Inbox: return mesh.messages;
      case Screen::Home: return 1+library.categories.size();
      case Screen::Articles: return library.articles[category].size();
      case Screen::Books: return library.books.size();
      case Screen::Parts: return library.books[book].count;
      case Screen::Reader: return document.lines();
      default: return 0;
    }
  }
  int pages() const { return max(1,(count()+capacity()-1)/capacity()); }
  void reload() {
    ui.clearPreviews();
    mapUi.clear();
    if (hotspot.on()) hotspot.stop(mesh.on());
    library = Library{};
    nav.home();
    cardMounted=board.mount();
    mounted = cardMounted &&
      readTable(library,Library::Categories,"/wiki/categories.tsv") &&
      !library.categories.empty() && readTable(library,Library::Articles,"/wiki/catalog.tsv");
    if (!mounted) library = Library{};
    booksReady = mounted && readTable(library,Library::Books,"/library/catalog.tsv") &&
                 !library.books.empty();
    if (!booksReady) library.books.clear();
    bool topo=writable && settings.getBool("mapTopo",false);
    if (cardMounted) {
      if (!maps.load(topo,settings,writable) && !topo) {
        if (!maps.load(true,settings,writable)) maps.load(false,settings,writable);
      }
    } else { maps.view=MapView{}; maps.topo=topo; maps.root.clear(); }
  }
  void fail(const Text& why) {
    error = why;
    nav.enter(Screen::Error);
  }
  void open(const Text& path, const Text& heading, bool markdown) {
    ui.clearPreviews();
    Text input;
    if (!readFile(path,input)) return fail("Read failed or over 32 KiB");
    if (!document.layout(std::move(input),markdown,SCR_W-20,
                         [this](char c){ return ui.advance(c,ui.docSize); },ui.layout.textRows(ui.docSize)))
      return fail("Invalid or too many lines");
    title = heading;
    nav.enter(Screen::Reader);
  }
  void answer(int index) {
    const auto& prompt=TRIAGE[nav.current().question];
    if (index<0 || index>=prompt.n) return;
    const char* target=prompt.o[index].to;
    if (const char* id=guideId(target)) {
      for (const auto& group:library.articles)
        for (const auto& entry:group)
          if (entry.id==id) return open("/wiki/articles/"+entry.id+".md",entry.title,true);
      return fail("Guide unavailable on SD");
    }
    int next=questionIndex(target);
    if (next>=0) nav.enter(Screen::Triage,next);
  }
  void select(int index) {
    switch (nav.current().screen) {
      case Screen::Home:
        if (!index) { nav.enter(Screen::Triage); break; }
        category = index-1;
        nav.enter(Screen::Articles);
        break;
      case Screen::Articles: {
        const auto& entry = library.articles[category][index];
        open("/wiki/articles/"+entry.id+".md",entry.title,true);
        break;
      }
      case Screen::Books:
        book = index;
        nav.enter(Screen::Parts);
        break;
      case Screen::Parts: {
        char file[20];
        snprintf(file,sizeof(file),"/%04d.txt",index+1);
        open("/library/"+library.books[book].id+file,partName(index),false);
        break;
      }
      default: break;
    }
  }
  Text partName(int index) const {
    char name[24];
    snprintf(name,sizeof(name),"Part %d of %u",index+1,library.books[book].count);
    return name;
  }
  void sampleBattery() {
    millivolts=board.batteryMv();
    battery=batteryPercentFromMv(millivolts);
    sampled=millis();
  }
  void showAbout() {
    sampleBattery();
    totalBytes=cardMounted?SD_MMC.totalBytes():0;
    uint64_t used=totalBytes?SD_MMC.usedBytes():0;
    freeBytes=used<=totalBytes?totalBytes-used:0;
    nav.enter(Screen::About);
  }
  void about() {
    char value[48];
    ui.stat(0,"Firmware",FW_VERSION);
    ui.stat(1,"ESP32-S3",SCR_W==240?"2.8 in  240x320":"3.5 in  320x480");
    unsigned articles=0;
    for (const auto& group:library.articles) articles+=group.size();
    snprintf(value,sizeof(value),"%u / %u",articles,unsigned(library.categories.size()));
    ui.stat(2,"Articles / categories",mounted?value:"--");
    snprintf(value,sizeof(value),"%u",unsigned(library.books.size()));
    ui.stat(3,"Books",booksReady?value:"Unavailable");
    snprintf(value,sizeof(value),"%.1f of %.1f GiB",freeBytes/1073741824.0,totalBytes/1073741824.0);
    ui.stat(4,"SD free",totalBytes?value:"Unavailable");
    snprintf(value,sizeof(value),"%.3f V",millivolts/1000.0);
    ui.stat(5,"Battery",battery<0?"Unavailable":value);
    snprintf(value,sizeof(value),"%u KiB",unsigned(ESP.getFreeHeap()/1024));
    ui.stat(6,"Free heap",value);
    ui.stat(7,"Screen timeout","2 min");
    ui.reloadButton(hotspot.on());
  }
  void changeSetting(int slot) {
    if (slot==1 || slot==2) {
      uint8_t& size=slot==1?ui.uiSize:ui.docSize;
      uint8_t next=(size+1)%3;
      if (writable && settings.putUChar(slot==1?"uiFont":"docFont",next)) size=next;
      else fail("Font size not saved");
    } else if (slot==3) nav.enter(Screen::Touch);
    else if (slot==4) {
      toggle("invert",inverted);
      board.invert(inverted);
    } else if (slot==5) showAbout();
  }
  void toggle(const char* key,bool& flag) {
    if (writable && settings.putBool(key,!flag)) flag=!flag;
    else fail("Setting not saved");
  }
  void slide(int x) {
    int next=ui.layout.sliderLevel(x);
    if (level==next) return;
    level=next;
    board.brightness(level);
    ui.brightness(level);
    board.present();
  }
  void finishSlide() {
    sliding=false;
    if (level==beforeSlide) return;
    if (!writable || !settings.putUChar("level",level)) {
      level=beforeSlide;
      board.brightness(level);
      fail("Brightness not saved");
      paint();
    }
  }
  void chatAction(int button) {
    if (button==0) nav.back();
    else if (button==1) nav.enter(Screen::Radio);
    else if (button==5) nav.home();
    else if (!mesh.on()) nav.enter(Screen::Radio);
    else if (button==2) nav.enter(Screen::Nearby);
    else if (button==3) nav.enter(Screen::Quick);
    else if (button==4) {
      editor.begin(false,mesh.name);
      nav.enter(Screen::Compose);
    }
  }
  void broadcast(const Text& body) {
    if (!mesh.sendMessage(body.c_str())) return fail("Not sent. Try again");
    if (nav.current().screen==Screen::Compose) editor.draft.clear();
    bool preset=nav.current().screen==Screen::QuickConfirm;
    nav.back();
    if (preset) nav.back();
    nav.firstPage();
  }
  void submitEditor() {
    Text text=editor.trimmed();
    if (text.empty()) return fail(editor.waypoint?"Enter a waypoint name":editor.naming?"Enter a device name":"Enter a message");
    if (editor.waypoint) {
      if(!maps.rename(waypointIndex,text.c_str(),settings,writable)) return fail("Name not saved");
      nav.back(); nav.back(); return;
    }
    if (!editor.naming) return broadcast(text);
    if (!writable || !saveMeshName(settings,mesh,text.c_str())) return fail("Name not saved");
    nav.back();
  }
  ScrollRange range() const {
    Screen screen=nav.current().screen;
    int step=screen==Screen::Reader?ui.layout.lineHeight(ui.docSize):
             screen==Screen::Inbox?ui.layout.chatHeight():ui.layout.rowHeight();
    return {count(),capacity(),step};
  }
  int contentTop() const { return ui.layout.top()+(nav.current().screen==Screen::Reader?4:0); }
  void conversation(int start,int end,int shift) {
    memset(visible,0,sizeof(visible));
    chatShift=shift;
    if (!start && !shift) mesh.unread=false;
    if (!mesh.messages) {
      ui.row(0,mesh.on()?"No messages yet":"Mesh is off");
      ui.row(1,mesh.on()?"Tap the keyboard to type":"Tap the gear to enable");
    }
    for (int i=start;i<end;++i) {
      int index=i-start;
      visible[index]=mesh.history[i];
      ui.bubble(capacity()-1-index,visible[index]);
    }
  }
  void content(bool controls) {
    View v=nav.current();
    ScrollRange r=range();
    int px=nav.pixels(r),start=px/r.step,partial=px%r.step;
    int end=min(r.count,start+r.rows+(partial!=0));
    bool chat=v.screen==Screen::Inbox;
    ui.beginContent(contentTop(),r.span(),chat?partial:-partial);
    if (chat) conversation(start,end,partial);
    else if (v.screen==Screen::Nearby) {
      if (!count()) ui.row(0,"No nearby devices");
      for (int i=start;i<end;++i) {
        auto& peer=mesh.nearby[i];
        char label[40];
        snprintf(label,sizeof(label),"%s  %02X%02X  %us",peer.name,peer.mac[4],peer.mac[5],
                 unsigned((millis()-peer.heard)/1000));
        ui.row(i-start,label);
      }
    } else if (v.screen==Screen::Waypoints) {
      for(int i=start;i<end;++i) {
        if(i==0) ui.row(i-start,"Mark GPS position",-1,0x38b6ff);
        else if(i==1) ui.row(i-start,"Mark map center",-1,0x38b6ff);
        else {
          char name[24];
          int wp=waypointSlot(i-2);
          if(maps.name(wp)[0]) snprintf(name,sizeof(name),"%s",maps.name(wp));
          else snprintf(name,sizeof(name),"Waypoint %02d",wp+1);
          ui.row(i-start,name,-1,0x66cc77);
        }
      }
    } else if (v.screen==Screen::WaypointNames) {
      for(int i=start;i<end;++i) ui.row(i-start,waypointNames[i]);
    } else if (v.screen==Screen::Quick) {
      for (int i=start;i<end;++i) ui.row(i-start,quickMessages[i]);
    } else if (v.screen==Screen::Reader) ui.page(document,start);
    else if (!mounted) {
      ui.row(0,"Triage",-1,0xd92e42,"triage");
      ui.row(1,"Check SD card or catalog");
      ui.row(2,"Tap to retry");
    } else if (!count()) ui.row(0,"No articles");
    else for (int i=start; i<end; ++i) {
      int slot = i-start;
      if (v.screen == Screen::Parts) ui.row(slot,partName(i));
      else if (v.screen == Screen::Articles) ui.row(slot,library.articles[category][i].title);
      else if (v.screen==Screen::Home && i==0) ui.row(slot,"Triage",-1,0xd92e42,"triage");
      else if (v.screen==Screen::Home) {
        const auto& entry=library.categories[i-1];
        ui.row(slot,entry.title,entry.count,entry.color,entry.id.c_str());
      } else {
        const auto& entry=library.books[i];
        ui.row(slot,entry.title,entry.count);
      }
    }
    ui.endContent();
    if (!controls) return;
    if (chat) ui.chatBar(v.page,pages());
    else if (v.screen==Screen::Home) {
      if (mounted) ui.homePager(v.page,pages(),swipe);
    } else ui.pager(v.page,pages());
  }
  void scroll(int delta) {
    if (!delta) return;
    int page=nav.current().page;
    if (!nav.scroll(nav.current().screen==Screen::Inbox?-delta:delta,range())) {
      gesture.stop();
      return;
    }
    bool changed=page!=nav.current().page;
    content(changed);
    board.present(contentTop(),changed?SCR_H:contentTop()+range().span());
  }
  void paint() {
    shownRevision=mesh.revision;
    shownPeers=mesh.peers;
    nav.clamp(pages());
    View v = nav.current();
    Text heading = PRODUCT_NAME;
    switch (v.screen) {
      case Screen::Triage: heading="Triage"; break;
      case Screen::Articles: heading = library.categories[category].title; break;
      case Screen::Books: heading = "Books"; break;
      case Screen::Parts: heading = library.books[book].title; break;
      case Screen::Reader: heading = title; break;
      case Screen::Radio: heading="Mesh settings"; break;
      case Screen::Compose: heading="Type a message"; break;
      case Screen::Rename: heading="Device name"; break;
      case Screen::Nearby: heading="Nearby"; break;
      case Screen::Inbox: heading=mesh.on()?"Mesh chat / On":"Mesh chat / Off"; break;
      case Screen::Message: heading=selected.frame.name; break;
      case Screen::Map: heading="Offline map"; break;
      case Screen::GpsInfo: heading="GPS status"; break;
      case Screen::MapSettings: heading="Map settings"; break;
      case Screen::Waypoints: heading="Waypoints"; break;
      case Screen::Waypoint: heading=maps.name(waypointIndex)[0]?maps.name(waypointIndex):("Waypoint "+std::to_string(waypointIndex+1)); break;
      case Screen::WaypointNames: heading="Choose a name"; break;
      case Screen::WaypointRename: heading="Waypoint name"; break;
      case Screen::Quick: heading="Quick messages"; break;
      case Screen::QuickConfirm: heading="Broadcast to all"; break;
      case Screen::JoinQR: heading = "Join Wi-Fi"; break;
      case Screen::ReadQR: heading = "Open library"; break;
      case Screen::Wifi: heading = "Wi-Fi sharing"; break;
      case Screen::About: heading = "Info / About"; break;
      case Screen::Touch: heading="Touch controls"; break;
      case Screen::Settings: heading = "Settings"; break;
      case Screen::Error: heading = PRODUCT_NAME; break;
      default: break;
    }
    if (v.screen!=Screen::Reader && v.screen!=Screen::Picture) ui.clearPreviews();
    if (v.screen==Screen::Home) mapUi.clear();
    if (v.screen==Screen::Light) {
      ui.light(flashlight);
      board.present();
      return;
    }
    if (v.screen==Screen::Picture) {
      ui.enlarged();
      board.present();
      return;
    }
    ui.header(heading,battery);
    if (v.screen==Screen::Triage) { ui.triage(TRIAGE[v.question]); board.present(); return; }
    if (v.screen==Screen::Map) {
      mapUi.draw(maps,gps,millis());
    } else if (v.screen==Screen::GpsInfo) {
      mapUi.gpsInfo(gps,millis(),maps.metric);
    } else if (v.screen==Screen::MapSettings) {
      mapUi.settings(maps);
    } else if (v.screen==Screen::Waypoint) {
      mapUi.waypoint(maps,waypointIndex,gps,millis(),deletePending);
    } else if (v.screen==Screen::Radio) {
      ui.meshSettings(mesh.on(),mesh.name,mesh.peers);
    } else if (v.screen==Screen::Inbox) {
      content(true);
    } else if (v.screen==Screen::Rename || v.screen==Screen::Compose || v.screen==Screen::WaypointRename) {
      ui.keyboard(editor);
    } else if (v.screen == Screen::Quick) {
      content(true);
    } else if (v.screen == Screen::QuickConfirm) {
      ui.quickConfirm(quickMessages[quickSelection]);
    } else if (v.screen == Screen::Message) {
      Text body=selected.frame.text;
      int line=0;
      while (!body.empty()) {
        size_t n=0;
        int width=0;
        while (n<body.size() && (width+=ui.advance(body[n],ui.uiSize))<SCR_W-24) ++n;
        ui.label(body.substr(0,n),10,ui.layout.top()+20+line++*(ui.uiSize==2?30:22),SCR_W-20,0xf7df);
        body.erase(0,n);
      }
      if (selected.mine) {
        for (int i=0;i<mesh.messages;i++)
          if (mesh.history[i].mine && mesh.history[i].frame.id==selected.frame.id)
            selected=mesh.history[i];
        ui.row(4,selected.ack[0]?Text("Ack from ")+selected.ack:
                     selected.failed?"Send failed. Retry":"No receipt yet");
      }
      ui.footer("",selected.mine?"Resend":"");
    } else if (v.screen == Screen::JoinQR || v.screen == Screen::ReadQR) {
      ui.qr(v.screen==Screen::JoinQR?hotspot.joinCode():hotspot.url,
            ui.layout.top(),ui.layout.bottom(),inverted);
      ui.footer();
    } else if (v.screen==Screen::Wifi) {
      shownClients=hotspot.clients();
      clientsChecked=millis();
      ui.wifi(hotspot.on(),hotspot.joinCode(),hotspot.password,hotspot.url,shownClients,error,inverted);
    } else if (v.screen == Screen::Settings) {
      ui.settings(level,inverted);
      ui.footer();
    } else if (v.screen==Screen::Touch) {
      ui.touchControls(smooth,momentum,swipe);
      ui.footer();
    } else if (v.screen==Screen::About) {
      about();
      ui.footer();
    } else if (v.screen == Screen::Error) {
      ui.row(0,error);
      ui.footer();
    } else {
      content(true);
      if (v.screen==Screen::Home) {
        shownUnread=mesh.unread;
        ui.dock(hotspot.on(),mesh.on(),shownUnread);
      }
    }
    board.present();
  }
  void followMap(bool value) {
    if(maps.follow==value) return;
    maps.follow=value;
    if(writable) settings.putBool("mapFollow",value);
  }
  void centerGps() {
    if(!gps.status().valid(millis())) { nav.enter(Screen::GpsInfo); return; }
    maps.view.center=gps.status().position;
    followMap(true);
    maps.saveView(settings,writable);
  }
  void mapTap(int x,int y) {
    if(y<ui.layout.top()) { maps.saveView(settings,writable); nav.home(); }
    else if(y>=ui.layout.bottom()) {
      switch(x*5/SCR_W) {
        case 0: maps.saveView(settings,writable); nav.home(); break;
        case 1: nav.enter(Screen::GpsInfo); break;
        case 2: centerGps(); break;
        case 3: nav.enter(Screen::Waypoints); break;
        case 4: nav.enter(Screen::MapSettings); break;
      }
    } else if(mapUi.zoomAt(x,y)) {
      maps.view.scale(mapUi.zoomDelta(y)); maps.saveView(settings,writable);
    }
  }
  void mapSettingsTap(int slot) {
    if(slot==0) {
      maps.saveView(settings,writable);
      maps.load(!maps.topo,settings,writable);
      mapUi.clear();
      if(writable) settings.putBool("mapTopo",maps.topo);
    } else if(slot==1) followMap(!maps.follow);
    else if(slot==2) {
      maps.metric=!maps.metric;
      if(writable) settings.putBool("mapMetric",maps.metric);
    } else if(slot==3) {
      followMap(false);
      maps.load(maps.topo,settings,false);
      maps.saveView(settings,writable);
      mapUi.clear();
    } else if(slot==4) {
      if(maps.root.empty()) fail("No map pack");
      else open(maps.root+"/attribution.txt","Map attribution",false);
    }
  }
  void waypointTap(int index) {
    if(index<0 || index>=count()) return;
    if(index==0 || index==1) {
      if(index==0 && !gps.status().valid(millis())) { fail("GPS fix needed"); return; }
      if(index==1 && !maps.view.ready) { fail("Map pack needed"); return; }
      if(!maps.mark(index==0?gps.status().position:maps.view.center,settings,writable)) fail("Waypoints full or not saved");
    } else {
      waypointIndex=waypointSlot(index-2);
      deletePending=false;
      nav.enter(Screen::Waypoint);
    }
  }
  void tap(int x, int y) {
    Screen s = nav.current().screen;
    int slot = ui.layout.rowAt(y);
    if (s==Screen::Map) {
      mapTap(x,y); paint(); return;
    }
    if (s == Screen::Light) {
      if (y<ui.layout.bottom()) return;
      int button=x*4/SCR_W;
      if (button==3) {
        flashlight.exit(board,level,inverted);
        nav.home();
      } else if (button>=0 && button<3) {
        flashlight.select(static_cast<Flashlight::Mode>(button),millis());
      }
    }
    else if (s != Screen::Home && s!=Screen::Picture && y < ui.layout.top()) nav.back();
    else if (y >= ui.layout.bottom()) {
      int action = ui.layout.footerAt(x);
      if (s == Screen::Home) {
        switch (x*6/SCR_W) {
          case I_TOWER: nav.enter(Screen::Inbox); break;
          case I_WIFI: error.clear(); nav.enter(Screen::Wifi); break;
          case I_BOOK: if (booksReady) nav.enter(Screen::Books); else fail("Book catalog unavailable"); break;
          case I_BULB: flashlight.enter(board,millis()); nav.enter(Screen::Light); break;
          case I_MAP: nav.enter(Screen::Map); break;
          case I_GEAR: nav.enter(Screen::Settings); break;
          default: return;
        }
      } else if (s==Screen::Inbox) chatAction(x*6/SCR_W);
      else if (action==Layout::Back) nav.back();
      else if (action==Layout::Home) nav.home();
      else if (s==Screen::Compose || s==Screen::Rename || s==Screen::WaypointRename) {
        if (action==Layout::Next) submitEditor();
        else if (editor.naming) editor.alias.clear();
      }
      else if (s==Screen::QuickConfirm && action==Layout::Next) {
        if (quickSelection>=0 && quickSelection<int(quickMessageCount)) broadcast(quickMessages[quickSelection]);
      }
      else if (s == Screen::Message && action==Layout::Next && selected.mine) {
        if (!mesh.sendMessage(selected.frame.text)) fail("Not sent. Check mesh");
        else selected=mesh.history[0];
      }
      else if (s==Screen::Wifi) {
        error.clear();
        if (hotspot.on()) hotspot.stop(mesh.on());
        else if (!mounted) error="Reload SD card first";
        else if (!hotspot.start(mesh.on())) error="Start failed. Tap Wi-Fi to retry";
      }
      else nav.turn(action==Layout::Previous?-1:1,pages());
    } else if (s==Screen::GpsInfo) {
      if(y<ui.layout.top()+(ui.layout.bottom()-ui.layout.top())/10) {
        bool next=!gps.on();
        if(writable && settings.putBool("gpsOn",next)) gps.set(next);
        else fail("GPS setting not saved");
      } else if(y>=ui.layout.top()+9*((ui.layout.bottom()-ui.layout.top())/10)) {
        if(!mesh.on()) fail("Turn mesh on first");
        else if(!gps.status().valid(millis())) fail("GPS fix needed");
        else {
          char location[64];
          auto pos=gps.status().position;
          snprintf(location,sizeof(location),"My location: %.5f,%.5f",pos.lat,pos.lon);
          if(!mesh.sendMessage(location)) fail("Not sent. Try again");
          else { nav.enter(Screen::Inbox); nav.firstPage(); }
        }
      }
    } else if (s==Screen::MapSettings) {
      mapSettingsTap(slot);
    } else if (s==Screen::Waypoints) {
      waypointTap(range().indexAt(nav.pixels(range()),y-contentTop()));
    } else if (s==Screen::Waypoint) {
      if(slot==ui.layout.rows()-3) {
        deletePending=false; nav.enter(Screen::WaypointNames);
      } else if(slot==ui.layout.rows()-2) {
        followMap(false); maps.target=waypointIndex;
        maps.view.center=maps.waypoints[waypointIndex].point;
        maps.saveView(settings,writable); nav.back(); nav.back();
      } else if(slot==ui.layout.rows()-1) {
        if(!deletePending) deletePending=true;
        else if(maps.remove(waypointIndex,settings,writable)) nav.back();
        else fail("Waypoint not saved");
      }
    } else if (s==Screen::WaypointNames) {
      int i=range().indexAt(nav.pixels(range()),y-contentTop());
      if(i>=0 && i<count()) {
        editor.beginWaypoint(i?waypointNames[i]:maps.name(waypointIndex));
        nav.enter(Screen::WaypointRename);
      }
    } else if (s==Screen::Reader) {
      if (ui.pickPicture(x,y)) nav.enter(Screen::Picture);
    } else if (s==Screen::Triage) answer(ui.layout.answerAt(y));
    else if (s==Screen::Radio) {
      if (slot==0) {
        if (!writable) fail("Settings unavailable");
        else if (const char* reason=toggleMesh(settings,mesh,hotspot.on())) fail(reason);
      } else if (slot==1) {
        editor.begin(true,mesh.name);
        nav.enter(Screen::Rename);
      } else if (slot==4 && mesh.on()) nav.enter(Screen::Nearby);
    } else if (s==Screen::Compose || s==Screen::Rename || s==Screen::WaypointRename) {
      editor.tap(ui.layout,x,y);
    } else if (s==Screen::Quick && slot>=0) {
      int index=range().indexAt(nav.pixels(range()),y-contentTop());
      if (index>=0 && index<int(quickMessageCount)) {
        quickSelection=index;
        nav.enter(Screen::QuickConfirm);
      }
    } else if (s==Screen::Inbox) {
      ScrollRange r=range();
      int pos=r.indexAt(chatShift,r.span()-1-(y-contentTop()));
      if (y>=ui.layout.bottom()-30) nav.turn(x<SCR_W/2?1:-1,pages());
      else if (pos>=0 && visible[pos].frame.magic) {
        selected=visible[pos];
        nav.enter(Screen::Message);
      } else if (!mesh.on() && !mesh.messages) nav.enter(Screen::Radio);
    } else if (s==Screen::Wifi) {
      if (!hotspot.on()) return;
      if (ui.layout.wifiQrAt(x,y)) nav.enter(Screen::JoinQR);
      else if (ui.layout.wifiAddressAt(y)) nav.enter(Screen::ReadQR);
      else return;
    } else if (s==Screen::Touch) {
      int control=ui.layout.settingAt(y);
      if (control==1) toggle("smooth",smooth);
      if (control==2) toggle("momentum",momentum);
      if (control==3) toggle("pageSwipe",swipe);
    } else if (s==Screen::Settings) changeSetting(ui.layout.settingAt(y));
    else if (s==Screen::About && y>=ui.layout.reloadY()) reload();
    else if (s == Screen::Home && !mounted && slot!=0) reload();
    else if (s == Screen::Home && y >= ui.layout.bottom()-28) nav.turn(x<SCR_W/2 ? -1 : 1,pages());
    else if (slot >= 0 && s != Screen::Reader) {
      ScrollRange r=range();
      int index=r.indexAt(nav.pixels(r),y-contentTop());
      if (index>=0 && index<count()) select(index);
    }
    paint();
  }
public:
  void begin() {
    Serial.begin(115200);
    if (!board.begin()) {
      Serial.println("Pocket display failed to initialize");
      for (;;) delay(1000);
    }
    writable = settings.begin("pocket-next",false);
    if (writable) {
      level=max<uint8_t>(30,settings.getUChar("level",200));
      // Preserve arrow-only setups on upgrade. Each new control then
      // persists independently of the legacy setting.
      bool legacySwipe=settings.getBool("swipe",true);
      swipe=settings.getBool("pageSwipe",legacySwipe);
      smooth=settings.getBool("smooth",legacySwipe);
      momentum=settings.getBool("momentum",true);
      inverted=settings.getBool("invert",false);
      ui.uiSize=settings.getUChar("uiFont",ui.uiSize)%3;
      ui.docSize=settings.getUChar("docFont",0)%3;
      maps.follow=settings.getBool("mapFollow",false);
      maps.metric=settings.getBool("mapMetric",true);
      maps.restoreWaypoints(settings);
      gps.set(settings.getBool("gpsOn",false));
    }
    board.invert(inverted);
    ui.splash();
    board.present();
    board.brightness(level);
    uint32_t started = millis();
    reload();
    mesh.defaultName();
    if (writable && !restoreMesh(settings,mesh)) fail("Mesh start failed");
    sampleBattery();
    while (millis()-started < 1100) delay(10);
    paint();
  }
  void tick() {
    gps.poll(millis());
    mesh.poll(millis());
    hotspot.poll(library);
    uint16_t x=0, y=0;
    bool contact = board.contact(x,y);
    bool light = nav.current().screen == Screen::Light;
    bool previous = idle.asleep();
    uint32_t now = millis();
    bool accept = idle.update(now,contact,light);
    if (previous != idle.asleep()) board.brightness(idle.asleep() ? 0 : level);
    if (!accept) { gesture.stop(); mapDrag=false; down=false; return; }
    if (light && flashlight.update(now)) {
      ui.lightField(flashlight);
      board.present();
    }
    if (contact && !down) {
      mapDrag=nav.current().screen==Screen::Map && maps.view.ready &&
        y>=ui.layout.top() && y<mapUi.mapBottom() && !mapUi.zoomAt(x,y);
      if(mapDrag) {
        mapX=mapLastX=x; mapY=mapLastY=y; mapMoved=false; gesture.stop();
      }
      sliding=nav.current().screen==Screen::Settings &&
              ui.layout.settingAt(y)==0 && y>=ui.layout.top()+ui.layout.settingHeight();
      if (mapDrag) { gesture.stop(); }
      else if (sliding) { beforeSlide=level; slide(x); }
      else {
        tracking=pages()>1 && y>=contentTop() && y<contentTop()+range().span();
        gesture.begin(x,y,now);
      }
    } else if (mapDrag) {
      if(contact) {
        mapLastX=x; mapLastY=y;
        int dx=int(x)-mapX,dy=int(y)-mapY;
        if ((mapMoved || abs(dx)+abs(dy)>=8) && now-mapRefresh>=85 && (dx || dy)) {
          if(!mapMoved) followMap(false);
          mapMoved=true; maps.view.pan(dx,dy); mapX=x; mapY=y;
          mapRefresh=now; paint();
        }
      } else {
        int dx=mapLastX-mapX,dy=mapLastY-mapY;
        if(mapMoved || abs(dx)+abs(dy)>=8) {
          if(!mapMoved) followMap(false);
          maps.view.pan(dx,dy);
          maps.saveView(settings,writable);
          paint();
        }
        mapDrag=false;
      }
    } else if (sliding) {
      if (contact) slide(x);
      else finishSlide();
    } else if (contact) {
      int delta=gesture.move(x,y,now);
      if (tracking && smooth) scroll(delta);
    } else if (down) {
      int turn=gesture.release(now,tracking && smooth && momentum,SCR_W);
      if (gesture.tap()) tap(gesture.x(),gesture.y());
      else if (tracking && swipe && turn && nav.turn(turn,pages())) paint();
    } else if (gesture.moving()) scroll(gesture.coast(now));
    down = contact;
    Screen screen=nav.current().screen;
    if(!down && now-mapRefresh>=1000 && (screen==Screen::Map || screen==Screen::GpsInfo || screen==Screen::Waypoint)) {
      mapRefresh=now;
      if(screen==Screen::Map && maps.follow && gps.status().valid(now) && maps.view.ready)
        maps.view.center=gps.status().position;
      if(screen!=Screen::Map || gps.on()) paint();
    }
    bool changed=shownRevision!=mesh.revision;
    if (!down && ((screen==Screen::Home && shownUnread!=mesh.unread) ||
        (screen==Screen::Nearby && now-refreshed>=2000) ||
        (screen==Screen::Radio && (shownPeers!=mesh.peers || changed)) ||
        ((screen==Screen::Inbox || screen==Screen::Message) && changed))) {
      refreshed=now;
      paint();
    }
    if (!down && screen==Screen::Wifi && hotspot.on() && millis()-clientsChecked>=1000) {
      clientsChecked=millis();
      if (hotspot.clients()!=shownClients) paint();
    }
    if (!down && !light && now-sampled >= 15000) {
      int old=battery;
      sampleBattery();
      if (old!=battery || screen==Screen::About) paint();
    }
  }
};
}
