// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../core/NoteEditor.h"
#include <algorithm>
#include <cstdio>

namespace pocket {
struct Note { Text id,title,body; };
struct NoteEntry { Text id,title; };
inline bool noteId(const Text& id) {
  return id.size()==13 && id.compare(0,5,"note-")==0 &&
         id.find_first_not_of("0123456789abcdef",5)==Text::npos;
}
inline Text cleanNoteTitle(const Text& title) {
  size_t first=title.find_first_not_of(' '), end=title.find_last_not_of(' ');
  if(first==Text::npos || end-first+1>noteTitleLimit) return {};
  Text value=title.substr(first,end-first+1);
  for(unsigned char c:value) if(c<32 || c>126) return {};
  return value;
}
inline bool validNoteBody(const Text& body) {
  if(body.size()>noteBodyLimit) return false;
  for(unsigned char c:body) if(c!='\n' && (c<32 || c>126)) return false;
  return true;
}
inline bool decodeNote(Text raw,Note& note) {
  // Accept CRLF from desktop text editors. Reject unsupported data rather
  // than silently losing it on a subsequent edit.
  stripBom(raw);
  raw.erase(std::remove(raw.begin(),raw.end(),'\r'),raw.end());
  size_t sep=raw.find('\n');
  if(sep==Text::npos) return false;
  Text title=cleanNoteTitle(raw.substr(0,sep)), body=raw.substr(sep+1);
  if(title.empty() || !validNoteBody(body)) return false;
  note.title=std::move(title); note.body=std::move(body);
  return true;
}

// Backend methods: exists, read, write, rename, remove, prepare, list.
// Stable identifiers mean renaming a note never changes its filename.
template<class Backend> class NoteStore {
  Backend& fs;
  static Text path(const Text& id,const char* ext=".txt") { return "/notes/"+id+ext; }
public:
  std::vector<NoteEntry> entries;
  explicit NoteStore(Backend& storage):fs(storage) {}
  bool refresh() {
    entries.clear();
    if(!fs.prepare()) return false;
    std::vector<Text> names;
    if(!fs.list(names)) return false;
    for(const Text& name:names) {
      if(name.size()!=17 || (name.substr(13)!=".txt" && name.substr(13)!=".bak")) continue;
      Text id=name.substr(0,13);
      if(!noteId(id)) continue;
      if(std::find_if(entries.begin(),entries.end(),[&](const NoteEntry& e){return e.id==id;})!=entries.end()) continue;
      Note note;
      if(load(id,note)) entries.push_back({id,note.title});
      if(entries.size()>=noteCountLimit) break;
    }
    std::sort(entries.begin(),entries.end(),[](const NoteEntry& a,const NoteEntry& b){
      return a.title==b.title?a.id<b.id:a.title<b.title;
    });
    return true;
  }
  bool load(const Text& id,Note& note) {
    if(!noteId(id)) return false;
    Text raw;
    Text primary=path(id), backup=path(id,".bak");
    // A backup is only used when the primary is absent (interrupted save);
    // an invalid primary must never be silently overwritten.
    if(!fs.read(fs.exists(primary)?primary:backup,raw)) return false;
    Note next; next.id=id;
    if(!decodeNote(std::move(raw),next)) return false;
    note=std::move(next); return true;
  }
  bool available(const Text& id,bool allowTemp=false) {
    return noteId(id) && !fs.exists(path(id)) && !fs.exists(path(id,".bak")) && (allowTemp || !fs.exists(path(id,".tmp")));
  }
  bool save(const Note& note) {
    if(!noteId(note.id) || cleanNoteTitle(note.title)!=note.title || note.title.empty() ||
       !validNoteBody(note.body) || !fs.prepare()) return false;
    Text primary=path(note.id),backup=path(note.id,".bak"),temp=path(note.id,".tmp");
    // Recover a prior interrupted replacement before starting another one.
    if(!fs.exists(primary) && fs.exists(backup) && !fs.rename(backup,primary)) return false;
    if(fs.exists(temp) && !fs.remove(temp)) return false;
    const Text data=note.title+"\n"+note.body;
    if(!fs.write(temp,data)) return false;
    Text check;
    if(!fs.read(temp,check) || check!=data) return false;
    if(fs.exists(backup) && !fs.remove(backup)) return false;
    bool replacing=fs.exists(primary);
    if(replacing && !fs.rename(primary,backup)) return false;
    if(!fs.rename(temp,primary)) {
      if(replacing) fs.rename(backup,primary);
      return false;
    }
    if(replacing) fs.remove(backup);
    return true;
  }
  bool erase(const Text& id) {
    if(!noteId(id)) return false;
    Text temp=path(id,".tmp"), backup=path(id,".bak"), primary=path(id);
    // If only the backup exists it is the surviving note. Remove it last.
    if(fs.exists(temp) && !fs.remove(temp)) return false;
    if(fs.exists(primary)) {
      if(fs.exists(backup) && !fs.remove(backup)) return false;
      return fs.remove(primary);
    }
    return fs.exists(backup) && fs.remove(backup);
  }
};
}
