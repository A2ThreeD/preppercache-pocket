// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/Notes.h"
#include "../src/modular/core/Navigation.h"
#include <cassert>
#include <map>

using namespace pocket;
struct MemoryCard {
  std::map<Text,Text> files;
  bool ready=true, failWrite=false, failReplace=false, failRestore=false;
  bool prepare() { return ready; }
  bool exists(const Text& path) { return files.count(path); }
  bool read(const Text& path,Text& out) {
    if(!exists(path)) return false;
    out=files[path]; return true;
  }
  bool write(const Text& path,const Text& data) {
    if(failWrite) return false;
    files[path]=data; return true;
  }
  bool rename(const Text& from,const Text& to) {
    if(!exists(from) || exists(to)) return false;
    if(failReplace && from.substr(from.size()-4)==".tmp") return false;
    if(failRestore && from.substr(from.size()-4)==".bak") return false;
    files[to]=files[from]; files.erase(from); return true;
  }
  bool remove(const Text& path) { return files.erase(path)>0; }
  bool list(std::vector<Text>& names) {
    for(auto& f:files) names.push_back(f.first.substr(7));
    return ready;
  }
};
int main() {
  MemoryCard card;
  NoteStore<MemoryCard> notes(card);
  assert(notes.refresh() && notes.entries.empty());
  Note note{"note-0123abcd","Camp checklist","Water\nFood\n"};
  assert(notes.available(note.id) && notes.save(note));
  assert(!notes.available(note.id) && notes.refresh() && notes.entries.size()==1);
  Note loaded;
  assert(notes.load(note.id,loaded) && loaded.title==note.title && loaded.body==note.body);
  assert(card.files["/notes/note-0123abcd.txt"]=="Camp checklist\nWater\nFood\n");
  note.title="Renamed"; note.body="Updated";
  card.failWrite=true;
  assert(!notes.save(note) && notes.load(note.id,loaded) && loaded.title=="Camp checklist");
  card.failWrite=false; card.failReplace=true;
  assert(!notes.save(note) && notes.load(note.id,loaded) && loaded.title=="Camp checklist");
  card.failRestore=true;
  assert(!notes.save(note) && !card.exists("/notes/note-0123abcd.txt"));
  assert(card.exists("/notes/note-0123abcd.bak") && notes.load(note.id,loaded) && loaded.title=="Camp checklist");
  assert(notes.refresh() && notes.entries.size()==1);
  card.failReplace=card.failRestore=false;
  assert(notes.save(note) && notes.load(note.id,loaded) && loaded.title=="Renamed");
  assert(!card.exists("/notes/note-0123abcd.bak"));
  assert(notes.refresh() && notes.entries[0].title=="Renamed");
  Note another{"note-00000001","A note",""};
  assert(notes.save(another) && notes.refresh() && notes.entries[0].id==another.id);
  assert(notes.load(another.id,loaded) && loaded.body.empty());
  assert(notes.erase(note.id) && !notes.load(note.id,loaded));
  assert(!notes.save({"../escape","Bad","body"}));
  assert(!notes.save({"note-99999999","Bad\nName","body"}));
  assert(!notes.save({"note-99999999","Too long",Text(noteBodyLimit+1,'x')}));
  assert(decodeNote("\xef\xbb\xbfTitle\r\nOne\r\nTwo",loaded) && loaded.body=="One\nTwo");
  assert(!decodeNote("Invalid",loaded));
  assert(!decodeNote("Title\n\xc3\xa9",loaded));
  card.ready=false;
  assert(!notes.refresh() && !notes.save(another));

  NoteEditor edit;
  edit.begin("abcd\nef",true); edit.wrap(3);
  assert(edit.lines.size()==3 && edit.lines[0].start==0 && edit.lines[0].end==3);
  assert(edit.lines[1].start==3 && edit.lines[1].end==4 && edit.lines[2].start==5);
  edit.place(0,1); edit.key('X'); assert(edit.text=="aXbcd\nef");
  edit.key(keyBackspace); assert(edit.text=="abcd\nef");
  edit.key(keyDelete); assert(edit.text=="acd\nef");
  edit.key(keyEnd); edit.key(keyEnter); edit.key('Z');
  assert(edit.text=="acd\nef\nZ");
  edit.wrap(3); edit.key(keyUp); assert(edit.cursor==5);
  edit.key(keyHome); edit.key('!'); assert(edit.text.front()=='!');
  edit.begin(Text(noteBodyLimit,'x'),true); edit.key('y'); assert(edit.text.size()==noteBodyLimit);
  edit.wrap(18); edit.clamp(3,true); assert(edit.first+3==edit.lines.size());
  edit.page(-1,3); assert(edit.first+6==edit.lines.size());
  edit.begin("",false); edit.key(keyEnter); assert(edit.text.empty());
  for(size_t i=0;i<noteTitleLimit+1;++i) edit.key('x');
  assert(edit.text.size()==noteTitleLimit);

  // Physical HID arrows, Delete and Enter feed the shared editor path.
  KeyboardInput hid;
  edit.begin("abcd",true);
  auto press=[&](uint8_t key) {
    uint8_t data[8]={0,0,key};
    hid.report(data,8,[&](char c){ edit.key(c); });
    data[2]=0;
    hid.report(data,8,[&](char c){ edit.key(c); });
  };
  press(80); press(76); press(40);
  assert(edit.text=="abc\n");
  for(Layout layout:{Layout{240,320},Layout{320,480}}) {
    assert(layout.noteRows(true)>=3 && layout.noteRows(false)>layout.noteRows(true));
    assert(layout.noteColumns()*12+24<=layout.width);
    assert(layout.noteTop()+layout.noteRows(true)*18<=layout.keyboardTop());
    assert(layout.noteToolbarAt(layout.width-1,layout.top()+4)==2);
    assert(layout.noteToolbarAt(1,layout.noteTop())==-1);
  }
  Navigation nav;
  nav.enter(Screen::Apps); nav.enter(Screen::Notes); nav.enter(Screen::Note); nav.enter(Screen::NoteEdit);
  nav.enter(Screen::NoteDiscard); nav.back(); assert(nav.current().screen==Screen::NoteEdit);
  nav.back(); nav.back(); nav.back(); assert(nav.current().screen==Screen::Apps);
}
