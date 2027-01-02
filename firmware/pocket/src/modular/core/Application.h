// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Navigation.h"
#include "QuickMessages.h"
#include "../ui/Display.h"
#include "../ui/MapDisplay.h"
#include "../services/Card.h"
#include "../services/InternalContent.h"
#include "../services/CatalogV1.h"
#include "../services/LibrarySearch.h"
#include "../services/NoteCard.h"
#include "../apps/AppCatalog.h"
#include "../services/Hotspot.h"
#include "../services/Mesh.h"
#include "../services/MeshPreferences.h"
#include "../services/GpsPreferences.h"
#include "battery.h"
#include <Preferences.h>

namespace pocket {
static const char* const waypointNames[]={"Custom name", "HOME", "VEH-CAR", "CMP-BASE", "CMP-LAKE", "CMP-RIDGE", "CMP-01", "WTR-SPRNG", "WTR-CREEK", "WTR-FILTR", "WTR-CACHE", "TRL-HEAD", "TRL-JCT1", "TRL-FORK", "TRL-PASS", "TRL-SUMMT", "HAZ-CLIFF", "HAZ-SWAMP", "HAZ-ROCKS", "HAZ-AVAL", "HAZ-SHOAL", "VEH-PARK", "VEH-TRUCK", "VEH-LAUNCH", "VEH-FUEL", "EMG-EXIT", "EMG-CELL", "EMG-MED", "EMG-SHELT", "POI-VIEW", "POI-DROP", "POI-STAND", "POI-REEF"};
class Application {
  Board board;
  Display ui{board};
  MapDisplay mapUi{board,ui};
  MapData maps;
  MapPinch mapPinch;
  MapZoomPress mapZoomPress;
  Gps gps;
  bool gpsInstalled=true;
  int waypointIndex=-1;
  bool mapDrag=false, mapMoved=false, deletePending=false;
  int mapX=0,mapY=0,mapLastX=0,mapLastY=0;
  uint32_t mapRefresh=0,mapInputAt=0,mapZoomChangedAt=0;
  bool mapZoomDirty=false;
  Navigation nav;
  Library library;
  InternalContent internalContent;
  Hotspot hotspot;
  Mesh mesh;
  MeshEditor editor,searchEdit;
  std::vector<SearchHit> searchHits;
  Text editorOriginal, locationMessage;
  bool discardToHome=false;
  BleKeyboard keyboard;
  AppCatalog apps;
  PocketApp* activeApp=nullptr;
  NoteCard noteCard;
  NoteStore<NoteCard> notes{noteCard};
  Note currentNote;
  NoteEditor noteEdit;
  bool noteNew=false,noteFollow=false,noteKeyboardOverride=false,noteTouch=true;
  Text noteStatus;
  static bool noteEditing(Screen s) { return s==Screen::NoteEdit || s==Screen::NoteRename; }
  static bool notePage(Screen s) { return s==Screen::Note || noteEditing(s) || s==Screen::NoteDelete || s==Screen::NoteDiscard; }
  bool noteKeysVisible() const {
    return noteEditing(nav.current().screen) && (noteKeyboardOverride?noteTouch:keyboard.showTouch());
  }
  MeshState::Message selected{};
  uint32_t refreshed=0,shownRevision=0;
  int shownPeers=0;
  MeshState::Message visible[7]{};
  bool shownUnread=false, shownGpsActive=false;
  int quickSelection=-1;
  Document document;
  Preferences settings;
  Idle idle;
  PowerSettings power{Board::supportsSleep()};
  bool sleepFault=false, dimmed=false;
  bool sleepBlocked() const { return mesh.on() || hotspot.on() || (gps.on() && power.continuousGps()) || keyboard.blocksSleep(); }
  bool deepBlocked() const {
    Screen screen=nav.current().screen;
    return sleepBlocked() || screen==Screen::Compose || screen==Screen::Rename ||
           screen==Screen::WaypointRename || screen==Screen::Search || screen==Screen::TouchSleepConfirm || screen==Screen::EditorDiscard || noteEditing(screen) || screen==Screen::NoteDiscard ||
           (activeApp && activeApp->preventDeepSleep());
  }
  ScrollGesture gesture;
  bool smooth=true,momentum=true,tracking=false;
  int chatShift=0;
  Text title, error;
  int book=0, battery=-1;
  Text catalogIssue;
  bool showTriage=true;
  int triageRows() const { return showTriage?1:0; }
  int searchRowIndex() const { return triageRows()+(catalogIssue.empty()?0:1); }
  int homePrefix() const { return searchRowIndex()+(mounted?1:0); }
  uint8_t level=Board::supportsSleep()?90:200,beforeSlide=level;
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
      case Screen::Apps: return apps.entries.size();
      case Screen::Notes: return 1+notes.entries.size();
      case Screen::Quick: return quickMessageCount;
      case Screen::WaypointNames: return sizeof(waypointNames)/sizeof(waypointNames[0]);
      case Screen::Waypoints: {
        int n=2;
        for(auto& wp:maps.waypoints) if(wp.used) ++n;
        return n;
      }
      case Screen::Nearby: return mesh.peers;
      case Screen::Inbox: return mesh.messages;
      case Screen::Home: return homePrefix()+library.roots.size();
      case Screen::SearchResults: return searchHits.size();
      case Screen::Articles: {int c=nav.current().question;return library.children[c].size()+library.articles[c].size();}
      case Screen::Books: return 1+library.books.size();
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
    searchHits.clear(); searchEdit.draft.clear();
    library = Library{};
    notes.entries.clear();
    nav.home();
    cardMounted=board.mount();
    catalogIssue.clear();
    mounted=false; booksReady=false;
    // A new pack takes precedence only after all manifests parse successfully.
    if(cardMounted && (SD_MMC.exists("/PrepperCache/pack.csv") ||
                       SD_MMC.exists("/PrepperCache/categories.csv") ||
                       SD_MMC.exists("/PrepperCache/documents.csv"))) {
      Text pack,categories,documents;
      if(!readFile("/PrepperCache/pack.csv",pack)) catalogIssue="Cannot read pack.csv";
      else if(!readFile("/PrepperCache/categories.csv",categories)) catalogIssue="Cannot read categories.csv";
      else if(!readFile("/PrepperCache/documents.csv",documents)) catalogIssue="Cannot read documents.csv";
      else {
        mounted=loadCatalogV1(std::move(pack),std::move(categories),std::move(documents),library,catalogIssue);
        // Missing or oversized readable documents must not hide a usable old pack.
        if(mounted) for(const auto& group:library.articles) {
          for(const auto& entry:group) {
            fs::File file=SD_MMC.open(library.documentPath(entry).c_str(),FILE_READ);
            if(!file || file.isDirectory() || !file.size() || (entry.format!="epub" && file.size()>32768)) {
              catalogIssue="Cannot open: "+entry.id;mounted=false;break;
            }
          }
          if(!mounted) break;
        }
        if(!mounted) library=Library{};
      }
    }
    if(!mounted) {
      mounted=cardMounted && readTable(library,Library::Categories,"/wiki/categories.tsv") &&
              !library.categories.empty() && readTable(library,Library::Articles,"/wiki/catalog.tsv");
      if(!mounted) library=Library{};
    }
    // Existing split TXT books remain a separate Library section in either mode.
    booksReady=mounted && readTable(library,Library::Books,"/library/catalog.tsv") && !library.books.empty();
    if(!booksReady) library.books.clear();
    library.warning=catalogIssue;
    showTriage=triageAvailable(library);
    bool topo=writable && settings.getBool("mapTopo",false);
    maps.preferVector=!writable || settings.getBool("preferVector",true);
    if (cardMounted) {
      if(!maps.load(topo,settings,writable)) {
        if(!maps.load(!topo,settings,writable) && !maps.preferVector) {
          maps.preferVector=true;
          maps.load(topo,settings,writable);
        }
      }
    } else { maps.view=MapView{}; maps.topo=topo; maps.vector=false; maps.vectorStatus=VectorPackStatus::NoCard; maps.root.clear(); }
  }
  void fail(const Text& why) {
    error = why;
    nav.enter(Screen::Error);
  }
  void open(const Text& path, const Text& heading, bool markdown,const Entry* entry=nullptr) {
    ui.clearPreviews();
    Text input;
    if (!readFile(path,input)) return fail("Read failed or over 32 KiB");
    Text details;
    if(entry && library.v1 && (!entry->source.empty() || !entry->review.empty())) {
      details=markdown?"\n\n## Source information\n":"\n\nSource information\n";
      if(!entry->review.empty()) details+="Review: "+entry->review+"\n";
      if(!entry->source.empty()) {
        details+="Source ID: "+entry->source+"\n";
        Text source;
        if(readFile(library.sourcePath(*entry),source) && source.size()<=4096) details+="\n"+source;
        else details+="Source record unavailable or too large\n";
      }
    }
    auto layout=[&](Text content) {
      return document.layoutStyled(std::move(content),markdown,SCR_W-20,
                         [this](char c){ return ui.advance(c,ui.docSize); },ui.layout.textRows(ui.docSize),ui.richReader,
                         ui.docSize,[this](char c,int size){return ui.headingAdvance(c,size);},entry && library.v1?path:Text{});
    };
    bool loaded=false;
    if(!details.empty() && input.size()+details.size()<=32768) loaded=layout(input+details);
    if(!loaded && !layout(std::move(input))) return fail("Invalid or too many lines");
    title = heading;
    nav.enter(Screen::Reader);
  }
  void openEntry(const Entry& entry) {
    if(library.v1 && entry.format=="epub") return fail("EPUB not supported on LCD yet");
    open(library.documentPath(entry),entry.title,library.markdown(entry),&entry);
  }
  void answer(int index) {
    const auto& prompt=TRIAGE[nav.current().question];
    if (index<0 || index>=prompt.n) return;
    const char* target=prompt.o[index].to;
    if (const char* id=guideId(target)) {
      for (const auto& group:library.articles)
        for (const auto& entry:group)
          if (entry.id==id) return openEntry(entry);
      return fail("Guide unavailable on SD");
    }
    int next=questionIndex(target);
    if (next>=0) nav.enter(Screen::Triage,next);
  }
  void openNotes() {
    if(!cardMounted || !notes.refresh()) { fail("Notes need a writable SD card"); return; }
    nav.enter(Screen::Notes);
  }
  void showNoteBody() {
    noteEdit.begin(currentNote.body,true);
    noteFollow=false; noteStatus.clear();
  }
  void startNoteEdit(bool rename) {
    noteEdit.begin(rename?(noteNew?Text{}:currentNote.title):currentNote.body,!rename);
    noteKeyboardOverride=false; noteFollow=true; noteStatus.clear();
    nav.enter(rename?Screen::NoteRename:Screen::NoteEdit);
  }
  void openNote(int index) {
    if(index<0 || index>=count()) return;
    noteNew=false;
    if(!index) {
      if(notes.entries.size()>=noteCountLimit) return fail("Note limit reached");
      currentNote=Note{};
      char id[14];
      for(int i=0;i<16;++i) {
        snprintf(id,sizeof(id),"note-%08lx",(unsigned long)esp_random());
        if(notes.available(id)) { currentNote.id=id; break; }
      }
      if(currentNote.id.empty()) return fail("Could not create note");
      currentNote.title="Untitled note"; noteNew=true;
    } else if(!notes.load(notes.entries[index-1].id,currentNote)) return fail("Could not read note");
    showNoteBody();
    nav.enter(Screen::Note);
    if(noteNew) startNoteEdit(true);
  }
  bool saveNote(bool home=false) {
    Screen screen=nav.current().screen;
    if(!noteEditing(screen)) return false;
    bool creating=noteNew;
    Note next=currentNote;
    if(screen==Screen::NoteRename) {
      next.title=cleanNoteTitle(noteEdit.text);
      if(creating && noteEdit.text.find_first_not_of(' ')==Text::npos) next.title="Untitled note";
      if(next.title.empty()) { noteStatus="Enter a note name"; return false; }
    } else next.body=noteEdit.text;
    if(noteNew || next.title!=currentNote.title || next.body!=currentNote.body) {
      // Never overwrite a different file that appeared while creating a draft.
      if(!cardMounted || (noteNew && !notes.available(next.id,true)) || !notes.save(next)) {
        noteStatus="Save failed - retry"; return false;
      }
      currentNote=std::move(next); noteNew=false;
      notes.refresh();
    }
    nav.back();
    showNoteBody();
    if(home) { nav.home(); closeNote(); }
    else if(creating && screen==Screen::NoteRename) startNoteEdit(false);
    return true;
  }
  void closeNote() { currentNote=Note{}; noteEdit=NoteEditor{}; noteStatus.clear(); noteNew=false; }
  bool noteDirty() const {
    return noteNew || noteEdit.text != (nav.current().screen==Screen::NoteRename ? currentNote.title : currentNote.body);
  }
  void requestNoteExit(bool home) {
    if(noteDirty()) { discardToHome=home; nav.enter(Screen::NoteDiscard); }
    else { nav.back(); if(home) { nav.home(); closeNote(); } }
  }
  void requestEditorExit(bool home) {
    if(editor.value()!=editorOriginal) { discardToHome=home; nav.enter(Screen::EditorDiscard); }
    else if(home) nav.home(); else nav.back();
  }
  void noteKey(char c) {
    if(!noteEditing(nav.current().screen)) return;
    if(c==keyEscape) { requestNoteExit(false); return; }
    if(c==keyEnter && nav.current().screen==Screen::NoteRename) { saveNote(); return; }
    if(c==keyPageUp || c==keyPageDown) {
      noteEdit.page(c==keyPageUp?-1:1,ui.layout.noteRows(noteKeysVisible(),ui.uiSize));
      noteFollow=false; return;
    }
    if(!c) return;
    noteEdit.key(c); noteEdit.wrap(ui.layout.noteColumns(ui.uiSize));
    noteFollow=true; noteStatus.clear();
  }
  void noteTap(int x,int y) {
    Screen s=nav.current().screen;
    bool edit=noteEditing(s);
    int action=ui.layout.footerAt(x),slot=ui.layout.rowAt(y);
    if(s==Screen::NoteDelete || s==Screen::NoteDiscard) {
      if(y<ui.layout.top() || (y>=ui.layout.bottom() && action==Layout::Back) || slot==2) nav.back();
      else if(y>=ui.layout.bottom() && action==Layout::Home) {
        if(s==Screen::NoteDiscard) nav.back();
        else { nav.home(); closeNote(); }
      } else if(y<ui.layout.bottom() && slot==1) {
        if(s==Screen::NoteDelete) {
          if(!cardMounted || !notes.erase(currentNote.id)) { fail("Delete failed"); return; }
          notes.refresh(); nav.back(); nav.back(); closeNote();
        } else {
          nav.back(); nav.back();
          if(noteNew) { nav.back(); closeNote(); }
          else showNoteBody();
          if(discardToHome) { nav.home(); closeNote(); }
        }
      }
      return;
    }
    if(y<ui.layout.top()) {
      if(edit) requestNoteExit(false); else { nav.back(); closeNote(); }
      return;
    }
    if(y>=ui.layout.bottom()) {
      if(edit) {
        if(action==Layout::Previous) { discardToHome=false; nav.enter(Screen::NoteDiscard); }
        else if(action==Layout::Next) saveNote();
        else requestNoteExit(action==Layout::Home);
      } else {
        if(action==Layout::Back) { nav.back(); closeNote(); }
        else if(action==Layout::Home) { nav.home(); closeNote(); }
        else startNoteEdit(action==Layout::Previous);
      }
      return;
    }
    int toolbar=ui.layout.noteToolbarAt(x,y);
    if(toolbar>=0) {
      if(toolbar<2) {
        noteEdit.page(toolbar?1:-1,ui.layout.noteRows(noteKeysVisible(),ui.uiSize)); noteFollow=false;
      } else if(edit) {
        noteTouch=!noteKeysVisible(); noteKeyboardOverride=true; noteFollow=true;
      } else nav.enter(Screen::NoteDelete);
      return;
    }
    if(!edit) return;
    bool touch=noteKeysVisible();
    if(touch && y>=ui.layout.keyboardTop()) {
      noteKey(noteEdit.tapKey((y-ui.layout.keyboardTop())/ui.layout.keyHeight(),x,SCR_W));
    } else if(y>=ui.layout.noteTop() && y<ui.layout.noteBottom(touch)) {
      int line=(y-ui.layout.noteTop())/ui.layout.noteLine(ui.uiSize);
      int col=max(0,(x-12+ui.layout.noteCell(ui.uiSize)/2)/ui.layout.noteCell(ui.uiSize));
      noteEdit.place(noteEdit.first+line,col); noteFollow=true;
    }
  }
  AppContext appContext(uint32_t now) {
    return {ui,board,level,inverted,battery,power.batteryMonitoring(),now};
  }
  void openApp(int index) {
    if(index<0 || index>=int(apps.entries.size())) return;
    const auto& entry=apps.entries[index];
    if(!entry.app) { openNotes(); return; }
    activeApp=entry.app;
    auto ctx=appContext(millis());
    activeApp->begin(ctx,entry.launch);
    nav.enter(Screen::App);
  }
  bool appAction(AppAction action) {
    if(action==AppAction::None) return false;
    if(action==AppAction::Back || action==AppAction::Home) {
      if(activeApp) { auto ctx=appContext(millis()); activeApp->end(ctx); activeApp=nullptr; }
      if(action==AppAction::Home) nav.home(); else nav.back();
    }
    return true;
  }
  void beginSearch() {
    searchEdit.begin(false,"");
    searchEdit.draft.clear();
    searchHits.clear();
    nav.enter(Screen::Search);
  }
  void submitSearch() {
    if(searchEdit.trimmed().empty()) return;
    searchHits=searchLibrary(library,searchEdit.trimmed());
    nav.enter(Screen::SearchResults);
  }
  void select(int index) {
    switch (nav.current().screen) {
      case Screen::Home:
        if(showTriage && !index) {nav.enter(Screen::Triage);break;}
        if(!catalogIssue.empty() && index==triageRows()) {fail(catalogIssue);break;}
        if(mounted && index==searchRowIndex()) {beginSearch();break;}
        if(index>=homePrefix() && index-homePrefix()<int(library.roots.size()))
          nav.enter(Screen::Articles,library.roots[index-homePrefix()]);
        break;
      case Screen::SearchResults: {
        if(index>=0 && index<int(searchHits.size())) {
          const auto& hit=searchHits[index];
          openEntry(library.articles[hit.category][hit.document]);
        }
        break;
      }
      case Screen::Articles: {
        int c=nav.current().question,children=library.children[c].size();
        if(index<children) nav.enter(Screen::Articles,library.children[c][index]);
        else openEntry(library.articles[c][index-children]);
        break;
      }
      case Screen::Books:
        if(!index) openNotes();
        else { book=index-1; nav.enter(Screen::Parts); }
        break;
      case Screen::Apps:
        openApp(index);
        break;
      case Screen::Notes:
        openNote(index);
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
    // The external AA regulator bypasses the board's battery ADC.
    millivolts=power.batteryMonitoring()?board.batteryMv():0;
    battery=power.batteryMonitoring()?batteryPercentFromMv(millivolts):-1;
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
    ui.aboutBrand();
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
    ui.stat(5,"Battery",!power.batteryMonitoring()?"Disabled (AA)":battery<0?"Unavailable":value);
    snprintf(value,sizeof(value),"%u KiB",unsigned(ESP.getFreeHeap()/1024));
    ui.stat(6,"Free heap",value);
    const size_t contentTotal=internalContent.total(),contentUsed=internalContent.used();
    if(contentTotal && contentUsed<=contentTotal) {
      snprintf(value,sizeof(value),"%.2f / %.2f MiB",contentUsed/1048576.0,contentTotal/1048576.0);
      ui.stat(7,"Internal used",value);
    } else ui.stat(7,"Internal library",internalContent.status());
    ui.aboutActions(hotspot.on());
  }
  void changeSetting(int slot) {
    if (slot==1 || slot==2) {
      uint8_t& size=slot==1?ui.uiSize:ui.docSize;
      uint8_t next=(size+1)%3;
      if (writable && settings.putUChar(slot==1?"uiFont":"docFont",next)) size=next;
      else fail("Font size not saved");
    } else if (slot==3) nav.enter(Screen::Touch);
    else if (slot==4) nav.enter(Screen::RadioStatus);
    else if (slot==5) nav.enter(Screen::Power);
    else if (slot==6) showAbout();
  }
  static bool editing(Screen screen) {
    return screen==Screen::Compose || screen==Screen::Rename || screen==Screen::WaypointRename;
  }
  void changeKeyboard(int slot,bool pairing) {
    if(pairing) {
      if(slot==6) keyboard.scan();
      else if(slot>=1 && slot<=keyboard.count) keyboard.select(slot-1);
      return;
    }
    if(slot==1) {
      if(writable && settings.putBool("bleKeys",!keyboard.enabled)) keyboard.setEnabled(!keyboard.enabled);
      else fail("Setting not saved");
    } else if(slot==2) toggle("bleHide",keyboard.hideTouch);
    else if(slot==3) {
      if(!keyboard.enabled) fail("Turn Bluetooth on first");
      else { nav.enter(Screen::KeyboardPair); keyboard.scan(); }
    } else if(slot==4) keyboard.reconnect();
    else if(slot==5) {
      if(!keyboard.enabled) fail("Turn Bluetooth on to forget");
      else if(writable) keyboard.forget(settings);
      else fail("Settings unavailable");
    }
  }
  void toggle(const char* key,bool& flag) {
    if (writable && settings.putBool(key,!flag)) flag=!flag;
    else fail("Setting not saved");
  }
  void loadCustom(PowerSettings& target,uint8_t& brightness) {
    target=PowerSettings(Board::supportsSleep());
    target.load(settings,Board::supportsSleep());
    brightness=max<uint8_t>(30,settings.getUChar("level",Board::supportsSleep()?90:200));
  }
  void chooseProfile(Profile choice) {
    if(!writable) return fail("Settings unavailable");
    PowerSettings next=power;
    uint8_t brightness=level;
    if(choice==Profile::Custom) loadCustom(next,brightness);
    else next.select(choice,Board::supportsSleep(),brightness);
    if(!setCpuFrequencyMhz(next.preset().mhz)) return fail("CPU speed unavailable");
    if(!next.saveProfile(settings,brightness)) {
      setCpuFrequencyMhz(power.preset().mhz);
      return fail("Profile not saved");
    }
    power=next;
    level=brightness;
    board.brightness(level);
    nav.back();
  }
  void changePower(int slot) {
    if(slot==0) { nav.enter(Screen::Profiles); return; }
    if(slot==6 && Board::supportsSleep()) {
      if(power.touchDeep) nav.enter(Screen::TouchSleepConfirm);
      else if(writable && settings.putBool("touchDeep",true)) power.touchDeep=true;
      else fail("Setting not saved");
      return;
    }
    if(slot==1) {
      if (writable && power.cycleBatteryType(settings)) sampleBattery();
      else fail("Battery type not saved");
      return;
    }
    if(!writable) return fail("Settings unavailable");
    PowerSettings next=power;
    bool custom=power.profile==Profile::Custom, saved=false;
    if(slot==2) {
      next.screen=power.nextScreen();
      if(custom) saved=settings.putUChar("screenTime",next.screen);
    } else if(Board::supportsSleep() && slot==3) {
      next.light=!power.light;
      if(custom) saved=settings.putBool("lightSleep",next.light);
    } else if(Board::supportsSleep() && slot==4) {
      next.deep=!power.deep;
      if(custom) saved=settings.putBool("deepSleep",next.deep);
    } else if(Board::supportsSleep() && slot==5) {
      next.deepDelay=power.nextDeep();
      if(custom) saved=settings.putUChar("deepTime",next.deepDelay);
    } else return;
    if(!custom) saved=next.saveProfile(settings,level);
    if(saved) power=next;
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
    if (!writable || !(power.profile==Profile::Custom ? settings.putUChar("level",level)!=0 : power.saveProfile(settings,level))) {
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
      editorOriginal=editor.value();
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
      ui.infoBox(0,{mesh.on()?"No messages yet":"Mesh is off",
                    mesh.on()?"Tap the keyboard to type":"Tap the gear to enable"});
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
      std::vector<Text> details;
      if (!count()) details.push_back("No nearby devices");
      for (int i=start;i<end;++i) {
        auto& peer=mesh.nearby[i];
        char label[40];
        snprintf(label,sizeof(label),"%s  %02X%02X  %us",peer.name,peer.mac[4],peer.mac[5],
                 unsigned((millis()-peer.heard)/1000));
        details.push_back(label);
      }
      ui.infoBox(0,details);
    } else if (v.screen==Screen::Waypoints) {
      for(int i=start;i<end;++i) {
        if(i==0 && !gpsInstalled) ui.infoBox(i-start,{"GPS not installed"});
        else if(i==0) ui.row(i-start,"Mark GPS position",-1,0x38b6ff);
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
    else if(v.screen==Screen::Apps) {
      for(int i=start;i<end;++i) {
        const auto& entry=apps.entries[i];
        ui.appRow(i-start,entry.launch.name,entry.color,entry.launch.icon);
      }
    } else if(v.screen==Screen::Notes) {
      for(int i=start;i<end;++i)
        ui.row(i-start,i?notes.entries[i-1].title:"+ New note",-1,i?0x66cc77:0x38b6ff);
    } else if(v.screen==Screen::Books) {
      for(int i=start;i<end;++i) {
        if(!i) ui.row(i-start,"My notes",-1,0x38b6ff);
        else { const auto& entry=library.books[i-1]; ui.row(i-start,entry.title,entry.count); }
      }
    } else if(v.screen==Screen::SearchResults) {
      if(searchHits.empty()) ui.infoBox(0,{"No matching documents","Back to change search"});
      else for(int i=start;i<end;++i) {
        const auto& hit=searchHits[i];
        ui.searchResult(i-start,library.articles[hit.category][hit.document],library.categories[hit.category]);
      }
    } else if (!mounted) {
      ui.row(0,"Triage",-1,0xd92e42,"triage");
      ui.infoBox(1,{catalogIssue.empty()?"Check SD card or catalog":"Catalog v1 invalid"});
      ui.row(2,"Tap to retry");
    } else if (!count()) ui.infoBox(0,{"No articles"});
    else for (int i=start; i<end; ++i) {
      int slot = i-start;
      if (v.screen == Screen::Parts) ui.row(slot,partName(i));
      else if (v.screen == Screen::Articles) {
        int c=v.question,n=library.children[c].size();
        if(i<n) {
          const auto& e=library.categories[library.children[c][i]];
          ui.catalogCategory(slot,e.title,e.count+library.children[library.children[c][i]].size(),e.color,e.icon.empty()?e.id:e.icon);
        } else {
          const auto& e=library.articles[c][i-n];
          ui.row(slot,e.title+(library.v1 && e.format=="epub"?" [EPUB]":""));
        }
      } else if (v.screen==Screen::Home && showTriage && i==0)
        ui.row(slot,"Triage",-1,0xd92e42,"triage");
      else if(v.screen==Screen::Home && !catalogIssue.empty() && i==triageRows())
        ui.row(slot,"Catalog v1 error",-1,0xf4a958);
      else if(v.screen==Screen::Home && mounted && i==searchRowIndex()) ui.searchRow(slot);
      else if (v.screen==Screen::Home && i>=homePrefix()) {
        size_t c=library.roots[i-homePrefix()];
        const auto& entry=library.categories[c];
        ui.catalogCategory(slot,entry.title,entry.count+library.children[c].size(),entry.color,entry.icon.empty()?entry.id:entry.icon);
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
  uint8_t radioStatus() const {
    return (hotspot.on()?StatusWifi:0) | (gps.on()?StatusGps:0) |
           (keyboard.blocksSleep()?StatusBluetooth:0) | (mesh.on()?StatusMesh:0);
  }
  void paint() {
    ui.radioStatus=radioStatus();
    shownGpsActive=gps.active();
    shownRevision=mesh.revision;
    shownPeers=mesh.peers;
    nav.clamp(pages());
    View v = nav.current();
    Text heading = PRODUCT_NAME;
    switch (v.screen) {
      case Screen::Home: heading="Main"; break;
      case Screen::Triage: heading="Triage"; break;
      case Screen::Search: heading="Library search"; break;
      case Screen::SearchResults: heading=std::to_string(searchHits.size())+" results"; break;
      case Screen::Articles: heading = library.categories[v.question].title; break;
      case Screen::Books: heading = "Library"; break;
      case Screen::Apps: heading="Applications"; break;
      case Screen::Notes: heading="My notes"; break;
      case Screen::Note: heading=currentNote.title; break;
      case Screen::NoteEdit: heading=noteStatus.empty()?currentNote.title:noteStatus; break;
      case Screen::NoteRename: heading=noteStatus.empty()?(noteNew?"Name new note":"Rename note"):noteStatus; break;
      case Screen::NoteDelete: heading="Delete note"; break;
      case Screen::NoteDiscard: heading="Discard changes"; break;
      case Screen::Parts: heading = library.books[book].title; break;
      case Screen::Reader: heading = title; break;
      case Screen::Radio: heading="Mesh settings"; break;
      case Screen::Compose: heading="Type a message"; break;
      case Screen::Rename: heading="Device name"; break;
      case Screen::Nearby: heading="Nearby"; break;
      case Screen::Inbox: heading="Mesh chat"; break;
      case Screen::Message: heading=selected.frame.name; break;
      case Screen::Map: heading="Offline map"; break;
      case Screen::GpsInfo: heading="GPS status"; break;
      case Screen::MapSettings: heading="Map settings"; break;
      case Screen::MapOptions: heading="Map overlays"; break;
      case Screen::Waypoints: heading="Waypoints"; break;
      case Screen::Waypoint: heading=maps.name(waypointIndex)[0]?maps.name(waypointIndex):("Waypoint "+std::to_string(waypointIndex+1)); break;
      case Screen::WaypointNames: heading="Choose a name"; break;
      case Screen::WaypointRename: heading="Waypoint name"; break;
      case Screen::Quick: heading="Quick messages"; break;
      case Screen::QuickConfirm: case Screen::LocationConfirm: heading="Broadcast to all"; break;
      case Screen::EditorDiscard: heading="Discard changes"; break;
      case Screen::RadioStatus: heading="Radio status"; break;
      case Screen::GpsHardware: heading="GPS hardware"; break;
      case Screen::TouchSleepConfirm: heading="Touch sleep test"; break;
      case Screen::JoinQR: heading = "Join Wi-Fi"; break;
      case Screen::ReadQR: heading = "Open library"; break;
      case Screen::Wifi: heading = "Wi-Fi sharing"; break;
      case Screen::About: heading = "Info / About"; break;
      case Screen::Credits: heading="Credits"; break;
      case Screen::WebsiteQR: heading="A2ThreeD"; break;
      case Screen::Touch: heading="Touch / display"; break;
      case Screen::Keyboard: heading="BLE keyboard"; break;
      case Screen::KeyboardPair: heading="Pair keyboard"; break;
      case Screen::Reboot: heading="Reboot Pocket?"; break;
      case Screen::Profiles: heading="Power profile"; break;
      case Screen::Power: heading="Power / sleep"; break;
      case Screen::Settings: heading = "Settings"; break;
      case Screen::Error: heading = PRODUCT_NAME; break;
      default: break;
    }
    if (v.screen!=Screen::Reader && v.screen!=Screen::Picture) ui.clearPreviews();
    if(v.screen==Screen::Map) {
      if(!mapUi.configure(maps.landscape,maps.immersive)) {
        maps.landscape=false; // memory failure: preserve a usable portrait map
        fail("Landscape memory unavailable");paint();return;
      }
      mapUi.draw(maps,gps,millis(),gpsInstalled,battery,power.batteryMonitoring(),ui.radioStatus);
      mapUi.present();
      return;
    }
    mapUi.leaveMap();
    if (v.screen==Screen::Home) mapUi.clear();
    if(v.screen==Screen::App && activeApp) {
      auto ctx=appContext(millis());
      activeApp->draw(ctx);
      board.present();
      return;
    }
    if (v.screen==Screen::Picture) {
      ui.enlarged();
      board.present();
      return;
    }
    ui.header(heading,battery,power.batteryMonitoring(),v.screen==Screen::Home);
    if (v.screen==Screen::Triage) { ui.triage(TRIAGE[v.question]); board.present(); return; }
    if (v.screen==Screen::GpsInfo) {
      mapUi.gpsInfo(gps,millis(),maps.metric);
    } else if (v.screen==Screen::MapSettings) {
      mapUi.settings(maps,gpsInstalled);
    } else if (v.screen==Screen::MapOptions) {
      mapUi.options(maps);
    } else if (v.screen==Screen::Waypoint) {
      mapUi.waypoint(maps,waypointIndex,gps,millis(),deletePending);
    } else if(v.screen==Screen::Note || noteEditing(v.screen)) {
      bool touch=noteKeysVisible();
      noteEdit.wrap(ui.layout.noteColumns(ui.uiSize));
      noteEdit.clamp(ui.layout.noteRows(touch,ui.uiSize),noteFollow);
      noteFollow=false;
      ui.noteEditor(noteEdit,noteEditing(v.screen),touch);
    } else if(v.screen==Screen::NoteDelete || v.screen==Screen::NoteDiscard) {
      ui.noteConfirm(v.screen==Screen::NoteDelete);
    } else if (v.screen==Screen::Radio) {
      ui.meshSettings(mesh.on(),mesh.name,mesh.peers);
    } else if (v.screen==Screen::Inbox) {
      content(true);
    } else if(v.screen==Screen::Search) {
      ui.keyboard(searchEdit,keyboard.showTouch(),keyboard.connected(),true);
    } else if (v.screen==Screen::Rename || v.screen==Screen::Compose || v.screen==Screen::WaypointRename) {
      ui.keyboard(editor,keyboard.showTouch(),keyboard.connected());
    } else if (v.screen == Screen::Quick) {
      content(true);
    } else if (v.screen == Screen::QuickConfirm || v.screen==Screen::LocationConfirm) {
      ui.quickConfirm(v.screen==Screen::LocationConfirm?locationMessage.c_str():quickMessages[quickSelection]);
    } else if (v.screen==Screen::EditorDiscard) {
      ui.noteConfirm(false);
    } else if (v.screen==Screen::RadioStatus) {
      ui.radioDetails(hotspot.on(),gpsInstalled,gps.on(),gps.active(),keyboard.enabled,mesh.on());
    } else if (v.screen==Screen::GpsHardware) {
      ui.gpsHardware(gpsInstalled);
    } else if (v.screen==Screen::TouchSleepConfirm) {
      ui.touchSleepConfirm();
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
        ui.infoBox(4,{selected.ack[0]?Text("Ack from ")+selected.ack:
                         selected.failed?"Send failed. Retry":"No receipt yet"});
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
      ui.settings(level);
      ui.settingsFooter();
    } else if (v.screen==Screen::Reboot) {
      ui.reboot();
    } else if (v.screen==Screen::Profiles) {
      ui.profiles(power);
    } else if (v.screen==Screen::Touch) {
      ui.touchControls(smooth,momentum,swipe,inverted);
      ui.footer();
    } else if (v.screen==Screen::Keyboard || v.screen==Screen::KeyboardPair) {
      ui.keyboardSettings(keyboard,v.screen==Screen::KeyboardPair);
    } else if (v.screen==Screen::Power) {
      ui.powerSettings(power,Board::supportsSleep(),deepBlocked(),sleepFault || !board.sleepReady());
      ui.footer();
    } else if (v.screen==Screen::About) {
      about();
      ui.footer("","Credits");
    } else if (v.screen == Screen::Credits) {
      ui.credits();
    } else if (v.screen == Screen::WebsiteQR) {
      ui.websiteQr(inverted);
    } else if (v.screen == Screen::Error) {
      ui.infoBox(0,{error});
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
  void flushMapZoom() {
    if(!mapZoomDirty) return;
    maps.saveView(settings,writable);
    mapZoomDirty=false;
  }
  void redrawMap() {
    mapUi.draw(maps,gps,millis(),gpsInstalled,battery,power.batteryMonitoring(),ui.radioStatus);
    mapUi.present(false);
  }
  bool zoomMap(int delta) {
    if(!delta || !maps.view.scale(delta)) return false;
    mapZoomDirty=true; mapZoomChangedAt=mapRefresh=millis();
    return true;
  }
  bool mapTap(int x,int y) {
    if(mapUi.zoomAt(x,y)) return zoomMap(mapUi.zoomControls().deltaAt(x,y));
    if(y<mapUi.top() || y>=mapUi.mapBottom()) flushMapZoom();
    if(y<mapUi.top()) { maps.saveView(settings,writable); nav.home(); }
    else if(y>=mapUi.mapBottom()) {
      switch(mapUi.dockAt(x,y)) {
        case 0: maps.saveView(settings,writable); nav.home(); break;
        case 1: if(gpsInstalled) nav.enter(Screen::GpsInfo); break;
        case 2: if(gpsInstalled) centerGps(); break;
        case 3: nav.enter(Screen::Waypoints); break;
        case 4: {
          bool next=!maps.landscape;
          if(!mapUi.configure(next,maps.immersive)) {
            fail("Landscape memory unavailable");
          } else if(writable && !settings.putBool("mapLandscape",next)) {
            mapUi.configure(maps.landscape,maps.immersive);
            fail("Setting not saved");
          } else {
            maps.landscape=next;
            gesture.stop();tracking=false;mapDrag=false;
            mapPinch.reset();mapZoomPress.reset();
          }
          break;
        }
        case 5: if(cardMounted && !maps.vector) maps.probeVector(); nav.enter(Screen::MapSettings); break;
        default: return false;
      }
    } else return false;
    return true;
  }
  void mapSettingsTap(int slot) {
    if(slot==0) {
      maps.saveView(settings,writable);
      // Cycle available sources/modes without leaving a working map for an
      // absent raster layer; keep the view unchanged when only styling changes.
      int current=maps.vector?maps.vectorMode:maps.topo?4:3;
      for(int step=1;step<=5;++step) {
        int next=(current+step)%5;
        if(maps.vector && next<3) { maps.vectorMode=next; break; }
        MapData candidate=maps;
        candidate.preferVector=next<3;
        if(!candidate.load(next==4,settings,writable) || candidate.vector!=(next<3)) continue;
        if(next<3) candidate.vectorMode=next;
        maps=candidate;mapUi.clear();break;
      }
      if(writable) {
        settings.putUChar("vectorMode",maps.vectorMode);
        settings.putBool("preferVector",maps.preferVector);
        settings.putBool("mapTopo",maps.topo);
      }
    } else if(slot==1 && gpsInstalled) followMap(!maps.follow);
    else if(slot==2) {
      maps.metric=!maps.metric;
      if(writable) settings.putBool("mapMetric",maps.metric);
    } else if(slot==3) {
      followMap(false);
      maps.load(maps.topo,settings,false);
      maps.saveView(settings,writable);
      mapUi.clear();
    } else if(slot==4) nav.enter(Screen::MapOptions);
    else if(slot==5) {
      int next=nextVectorThickness(maps.vectorWidth);
      if(writable && !settings.putUChar("vectorWidth",next)) fail("Setting not saved");
      else maps.vectorWidth=next;
    }
  }
  void mapOptionsTap(int slot) {
    bool* values[]={&maps.immersive,&maps.showGps,&maps.showBattery,&maps.showZoom,&maps.showCoordinates,&maps.showScale};
    const char* keys[]={"mapImmersive","mapShowGps","mapShowBatt","mapShowZoom","mapShowCoords","mapShowScale"};
    if(slot>=0 && slot<6) {
      bool& value=*values[slot];
      bool next=!value;
      if(writable && !settings.putBool(keys[slot],next)) fail("Setting not saved");
      else value=next;
    } else if(slot==6) {
      if(maps.root.empty()) fail("No map pack");
      else open(maps.root+"/attribution.txt","Map attribution",false);
    }
  }
  void waypointTap(int index) {
    if(index<0 || index>=count()) return;
    if(index==0 || index==1) {
      if(index==0 && !gpsInstalled) return;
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
    if(s==Screen::Home && y<ui.layout.top() && x>=SCR_W-94) { nav.enter(Screen::RadioStatus); paint(); return; }
    if(s==Screen::EditorDiscard) {
      if(y<ui.layout.top() || (y>=ui.layout.bottom() && ui.layout.footerAt(x)==Layout::Back) || slot==2) nav.back();
      else if(y<ui.layout.bottom() && slot==1) {
        nav.back();
        if(nav.current().screen==Screen::Compose) editor.draft.clear();
        if(discardToHome) nav.home(); else nav.back();
      }
      paint(); return;
    }
    if(editing(s) && (y<ui.layout.top() || (y>=ui.layout.bottom() && (ui.layout.footerAt(x)==Layout::Back || ui.layout.footerAt(x)==Layout::Home)))) {
      requestEditorExit(y>=ui.layout.bottom() && ui.layout.footerAt(x)==Layout::Home); paint(); return;
    }
    if(s==Screen::App && activeApp) {
      gesture.stop();
      auto ctx=appContext(millis());
      if(appAction(activeApp->tap(ctx,x,y))) paint();
      return;
    }
    if(notePage(s)) { gesture.stop(); noteTap(x,y); paint(); return; }
    if (s==Screen::Map) {
      if(mapTap(x,y)) paint(); return;
    }
    if (s==Screen::Picture && y<ui.layout.bottom()) nav.back();
    else if (s != Screen::Home && s!=Screen::Picture && y < ui.layout.top()) nav.back();
    else if (y >= ui.layout.bottom()) {
      int action = ui.layout.footerAt(x);
      if (s == Screen::Home) {
        switch (x*6/SCR_W) {
          case I_TOWER: nav.enter(Screen::Inbox); break;
          case I_WIFI: error.clear(); nav.enter(Screen::Wifi); break;
          case I_BOOK: nav.enter(Screen::Books); break;
          case I_APPS: apps.refresh(cardMounted); nav.enter(Screen::Apps); break;
          case I_MAP: nav.enter(Screen::Map); break;
          case I_GEAR: nav.enter(Screen::Settings); break;
          default: return;
        }
      } else if (s==Screen::Inbox) chatAction(x*6/SCR_W);
      else if (action==Layout::Back) nav.back();
      else if (action==Layout::Home) nav.home();
      else if (s==Screen::RadioStatus && action==Layout::Previous) nav.enter(Screen::GpsHardware);
      else if (s==Screen::RadioStatus && action==Layout::Next) nav.enter(Screen::Keyboard);
      else if (s==Screen::Settings && action==Layout::Previous) nav.enter(Screen::Profiles);
      else if (s==Screen::Settings && action==Layout::Next) nav.enter(Screen::Reboot);
      else if (s==Screen::About && action==Layout::Next) nav.enter(Screen::Credits);
      else if(s==Screen::Search) {
        if(action==Layout::Next) submitSearch();
        else if(action==Layout::Previous) searchEdit.draft.clear();
      }
      else if (s==Screen::Compose || s==Screen::Rename || s==Screen::WaypointRename) {
        if (action==Layout::Next) submitEditor();
        else if (editor.naming) editor.alias.clear();
      }
      else if (s==Screen::LocationConfirm && action==Layout::Next) {
        if(!mesh.on()) fail("Turn mesh on first");
        else if(!mesh.sendMessage(locationMessage.c_str())) fail("Not sent. Try again");
        else { nav.home(); nav.enter(Screen::Inbox); nav.firstPage(); }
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
          locationMessage=location;
          nav.enter(Screen::LocationConfirm);
        }
      }
    } else if (s==Screen::RadioStatus) {
      int control=ui.layout.settingAt(y);
      if(control==1) {
        if(hotspot.on()) hotspot.stop(mesh.on());
        else if(!mounted) fail("Reload SD card first");
        else if(!hotspot.start(mesh.on())) fail("Wi-Fi start failed");
      } else if(control==2 && gpsInstalled) {
        bool next=!gps.on();
        if(writable && settings.putBool("gpsOn",next)) gps.set(next);
        else fail("GPS setting not saved");
      } else if(control==3) changeKeyboard(1,false);
      else if(control==4) {
        if(!writable) fail("Settings unavailable");
        else if(const char* reason=toggleMesh(settings,mesh,hotspot.on())) fail(reason);
      }
    } else if (s==Screen::GpsHardware) {
      if(ui.layout.settingAt(y)==1) {
        bool next=!gpsInstalled;
        if(!writable) fail("Settings unavailable");
        else if(!saveGpsInstalled(settings,next)) fail("Setting not saved");
        else {
          gpsInstalled=next;
          gps.set(false);
          if(!next) followMap(false);
        }
      }
    } else if (s==Screen::TouchSleepConfirm) {
      if(slot==3) {
        if(writable && settings.putBool("touchDeep",false)) { power.touchDeep=false; nav.back(); }
        else fail("Setting not saved");
      } else if(slot==4) nav.back();
    } else if (s==Screen::MapSettings) {
      mapSettingsTap(mapUi.settingAt(y));
    } else if (s==Screen::MapOptions) {
      mapOptionsTap(mapUi.optionAt(y));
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
        editorOriginal=editor.value();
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
        editorOriginal=editor.value();
        nav.enter(Screen::Rename);
      } else if (slot==4 && mesh.on()) nav.enter(Screen::Nearby);
    } else if(s==Screen::Search) {
      if(keyboard.showTouch()) searchEdit.tap(ui.layout,x,y);
    } else if (s==Screen::Compose || s==Screen::Rename || s==Screen::WaypointRename) {
      if(keyboard.showTouch()) editor.tap(ui.layout,x,y);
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
      }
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
      if (control==4) { toggle("invert",inverted); board.invert(inverted); }
      if (control==5) toggle("readerRich",ui.richReader);
    } else if (s==Screen::Keyboard || s==Screen::KeyboardPair) changeKeyboard(ui.layout.settingAt(y),s==Screen::KeyboardPair);
    else if (s==Screen::Reboot) {
      int button=ui.layout.settingAt(y);
      if(button==2) nav.back();
      if(button==3) ESP.restart();
    } else if (s==Screen::Profiles) {
      int choice=ui.layout.settingAt(y)-1;
      if(choice>=0 && choice<int(profileCount)) chooseProfile(Profile(choice));
    }
    else if (s==Screen::Power && y>=ui.layout.top()+ui.layout.settingHeight()) changePower(ui.layout.settingAt(y));
    else if (s==Screen::Settings) changeSetting(ui.layout.settingAt(y));
    else if (s==Screen::About) {
      switch (ui.layout.aboutActionAt(x,y)) {
        case Layout::AboutWebsite: nav.enter(Screen::WebsiteQR); break;
        case Layout::AboutReload: reload(); break;
        default: break;
      }
    }
    else if (s == Screen::Home && !mounted && slot==2) reload();
    else if (s == Screen::Home && !mounted && slot==1 && !catalogIssue.empty()) fail(catalogIssue);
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
    gps.begin();
    if (!board.begin()) {
      Serial.println("Pocket display failed to initialize");
      for (;;) delay(1000);
    }
    writable = settings.begin("pocket-next",false);
    if (writable) {
      loadCustom(power,level);
      power.restoreProfile(settings,Board::supportsSleep(),level);
      if(!setCpuFrequencyMhz(power.preset().mhz)) {
        loadCustom(power,level);
        fail("CPU speed unavailable");
      }
      // Preserve arrow-only setups on upgrade. Each new control then
      // persists independently of the legacy setting.
      bool legacySwipe=settings.getBool("swipe",true);
      swipe=settings.getBool("pageSwipe",legacySwipe);
      smooth=settings.getBool("smooth",legacySwipe);
      momentum=settings.getBool("momentum",true);
      inverted=settings.getBool("invert",false);
      ui.uiSize=settings.getUChar("uiFont",ui.uiSize)%3;
      ui.docSize=settings.getUChar("docFont",0)%3;
      ui.richReader=settings.getBool("readerRich",true);
      gpsInstalled=gpsInstalledSetting(settings);
      maps.follow=gpsInstalled && settings.getBool("mapFollow",false);
      maps.metric=settings.getBool("mapMetric",true);
      maps.immersive=settings.getBool("mapImmersive",true);
      maps.vectorWidth=vectorThickness(settings.getUChar("vectorWidth",vectorDefaultThickness));
      maps.landscape=settings.getBool("mapLandscape",false);
      maps.showGps=settings.getBool("mapShowGps",true);
      maps.showBattery=settings.getBool("mapShowBatt",true);
      maps.showScale=settings.getBool("mapShowScale",true);
      maps.showZoom=settings.getBool("mapShowZoom",true);
      maps.showCoordinates=settings.getBool("mapShowCoords",true);
      maps.restoreWaypoints(settings);
      gps.set(gpsInstalled && settings.getBool("gpsOn",false));
    }
    board.invert(inverted);
    ui.splash();
    board.present();
    board.brightness(level);
    uint32_t started = millis();
    internalContent.begin();
    Serial.printf("[content] flash %u bytes; %s; %u/%u bytes used\n",
                  unsigned(internalContent.flashBytes),internalContent.status(),
                  unsigned(internalContent.used()),unsigned(internalContent.total()));
    reload();
    mesh.defaultName();
    if (writable && !restoreMesh(settings,mesh)) fail("Mesh start failed");
    if (writable) keyboard.load(settings);
    sampleBattery();
    while (millis()-started < 1100) delay(10);
    paint();
    // Start inactivity timing after initialization; consume a deep-wake touch.
    if (board.wokeFromDeepSleep()) idle.wake(millis());
    else idle.reset(millis());
  }
  void tick() {
    Screen current=nav.current().screen;
    bool location=current==Screen::Map || current==Screen::GpsInfo ||
                  current==Screen::Waypoints || current==Screen::Waypoint;
    gps.listen(power.receiveGps(!idle.asleep(),location,millis(),Gps::switchedPower()));
    gps.poll(millis());
    mesh.poll(millis());
    hotspot.poll(library);
    uint16_t x=0, y=0;
    TouchFrame touches;
    bool contact=false;
    if(current==Screen::Map) {
      touches=mapUi.logicalTouches(board.contacts());
      contact=touches.valid?touches.count!=0:down;
      if(touches.count) {x=touches.points[0].x;y=touches.points[0].y;}
    } else contact=board.contact(x,y);
    bool appAwake=activeApp && activeApp->keepAwake();
    bool previous = idle.asleep();
    uint32_t now = millis();
    if(contact || down) mapInputAt=now;
    if(mapZoomDirty && now-mapZoomChangedAt>=500 && !contact && !down && !mapPinch.active()) flushMapZoom();
    Screen before=nav.current().screen;
    bool changedKeyboard=keyboard.poll(settings,writable,before==Screen::KeyboardPair);
    if(changedKeyboard && !keyboard.connected() && noteEditing(before)) {
      noteKeyboardOverride=false; noteFollow=true;
    }
    bool typed=false;
    keyboard.input([&](char c) {
      idle.reset(now);
      typed=true;
      if(nav.current().screen==Screen::App && activeApp) {
        if(previous && (c==keyEnter || c==keyEscape)) return;
        auto ctx=appContext(now);
        appAction(activeApp->key(ctx,c));
        return;
      }
      if(noteEditing(nav.current().screen)) {
        if(previous && c==keyEscape) return;
        if(previous && c==keyEnter && nav.current().screen==Screen::NoteRename) return;
        noteKey(c); return;
      }
      if(nav.current().screen==Screen::Search) {
        if(c==keyEnter) {if(!previous) submitSearch();}
        else if(c==keyEscape) {if(!previous) nav.back();}
        else searchEdit.key(c==keyDelete?keyBackspace:c);
        return;
      }
      if(nav.current().screen==Screen::SearchResults) {
        if(!previous && c==keyEscape) nav.back();
        else if(!previous && c==keyPageUp) nav.turn(-1,pages());
        else if(!previous && c==keyPageDown) nav.turn(1,pages());
        return;
      }
      if(!editing(nav.current().screen)) return;
      if(c==keyDelete) c=keyBackspace;
      if(c==keyEnter) { if(!previous) submitEditor(); }
      else if(c==keyEscape) { if(!previous) requestEditorExit(false); }
      else editor.key(c);
    });
    bool pairing=keyboard.pairingInProgress() && (before==Screen::Keyboard || before==Screen::KeyboardPair);
    bool accept = idle.update(now,contact,appAwake || pairing,power.screenMs());
    if(!idle.asleep()) {
      bool dim=power.dimDue(idle.elapsed(now));
      if(dim!=dimmed) board.brightness(dim?max<int>(12,level/4):level);
      dimmed=dim;
    }
    if (previous!=idle.asleep()) {
      dimmed=false;
      if(idle.asleep() && !power.continuousGps()) gps.listen(false);
      if(activeApp) { auto ctx=appContext(now); activeApp->visibility(ctx,!idle.asleep()); }
      if (idle.asleep()) { sleepFault=false; board.blank(); }
      else { board.unblank(level); paint(); }
    }
    if (!idle.asleep() && !previous && (typed || (changedKeyboard && (editing(before) || noteEditing(before) || before==Screen::Search || before==Screen::Keyboard || before==Screen::KeyboardPair)))) paint();
    if (!accept) {
      gesture.stop(); mapDrag=false; mapPinch.reset(); mapZoomPress.reset(); down=false;
      // Leave active networking and navigation services alone. Flashlight
      // suppresses idle blanking entirely. Sleep is only attempted when blank.
      if (idle.asleep() && !contact && board.sleepReady() && !sleepFault && !sleepBlocked()) {
        uint32_t elapsed=idle.blankMs(now);
        bool canDeep=!deepBlocked();
        bool deepDue=power.deepDue(elapsed,canDeep);
        if (deepDue || (power.light && previous)) {
          uint32_t timer=power.deep && canDeep && !deepDue ? power.deepMs()-elapsed : 0;
          auto result=deepDue ? board.deepSleep(power.touchDeep) : board.lightSleep(timer);
          if (result==Board::SleepResult::Touch) {
            idle.wake(millis());
            if(activeApp) { auto ctx=appContext(millis()); activeApp->visibility(ctx,true); }
            board.unblank(level); paint();
          } else if (result==Board::SleepResult::Failed) {
            sleepFault=true;
            Serial.println("MCU sleep unavailable; using screen blanking");
          }
        }
      }
      return;
    }
    if(activeApp) {
      auto ctx=appContext(now);
      if(appAction(activeApp->tick(ctx))) paint();
    }
    MapPinch::Result pinch;
    if(nav.current().screen==Screen::Map)
      pinch=mapPinch.update(touches,maps.view,mapUi.width(),mapUi.top(),mapUi.mapBottom(),now);
    else {mapPinch.reset();mapZoomPress.reset();}
    if(pinch.consumed) {
      gesture.stop(); tracking=false; mapDrag=false; sliding=false; mapZoomPress.reset();
      if(pinch.changed) {
        followMap(false);
        mapZoomDirty=true;mapZoomChangedAt=mapRefresh=now;
        redrawMap();
      }
    } else if(nav.current().screen==Screen::Map && !touches.valid) {
      // A failed bus sample is not a finger release or a new contact.
    } else if(mapZoomPress.active()) {
      if(contact) mapZoomPress.move(x,y,mapUi.zoomControls());
      else if(zoomMap(mapZoomPress.finish())) redrawMap();
    } else if (contact && !down) {
      if(nav.current().screen==Screen::Map && mapUi.zoomAt(x,y)) {
        mapZoomPress.start(mapUi.zoomControls().deltaAt(x,y));
        gesture.stop(); tracking=false; mapDrag=false; sliding=false;
      } else {
        mapDrag=nav.current().screen==Screen::Map && maps.view.ready &&
          y>=mapUi.top() && y<mapUi.mapBottom() && !mapUi.zoomAt(x,y);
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
      }
    } else if (mapDrag) {
      if(contact) {
        mapLastX=x; mapLastY=y;
        int dx=int(x)-mapX,dy=int(y)-mapY;
        if ((mapMoved || abs(dx)+abs(dy)>=5) && now-mapRefresh>=40 && (dx || dy)) {
          if(!mapMoved) followMap(false);
          mapMoved=true; maps.view.pan(dx,dy); mapX=x; mapY=y;
          mapRefresh=now; mapZoomDirty=true; mapZoomChangedAt=now; redrawMap();
        }
      } else {
        int dx=mapLastX-mapX,dy=mapLastY-mapY;
        if(mapMoved || abs(dx)+abs(dy)>=5) {
          if(!mapMoved) followMap(false);
          maps.view.pan(dx,dy);
          mapZoomDirty=true; mapZoomChangedAt=now;
          if(dx || dy) redrawMap();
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
      int turn=gesture.release(now,tracking && smooth && momentum,nav.current().screen==Screen::Map?mapUi.width():SCR_W);
      if (gesture.tap()) tap(gesture.x(),gesture.y());
      else if (tracking && swipe && turn && nav.turn(turn,pages())) paint();
    } else if (gesture.moving()) scroll(gesture.coast(now));
    down = contact;
    Screen screen=nav.current().screen;
    if(!down && !mapPinch.active() && now-mapRefresh>=1000 && (screen==Screen::Map || screen==Screen::GpsInfo || screen==Screen::Waypoint)) {
      mapRefresh=now;
      if(screen==Screen::Map && maps.follow && gps.status().valid(now) && maps.view.ready)
        maps.view.center=gps.status().position;
      if(screen!=Screen::Map || gps.on()) paint();
    }
    if (!down && (ui.radioStatus!=radioStatus() || (screen==Screen::RadioStatus && shownGpsActive!=gps.active()))) paint();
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
    if (power.batteryMonitoring() && !down && !appAwake && now-sampled >= 15000) {
      int old=battery;
      sampleBattery();
      if (old!=battery || screen==Screen::About) paint();
    }
    // Poll touch and services before another JPEG decode. A short quiet window
    // allows successive zoom taps to replace the pending viewport.
    if(screen==Screen::Map && !contact && !down && !mapPinch.active() && !mapZoomPress.active() && millis()-mapInputAt>=100 &&
       mapUi.loadNext(maps)) redrawMap();
  }
};
}
