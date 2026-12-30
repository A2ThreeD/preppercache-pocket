// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Notes.h"
#include <SD_MMC.h>

namespace pocket {
class NoteCard {
public:
  bool prepare() {
    if(!SD_MMC.exists("/notes") && !SD_MMC.mkdir("/notes")) return false;
    fs::File dir=SD_MMC.open("/notes");
    return dir && dir.isDirectory();
  }
  bool exists(const Text& file) { return SD_MMC.exists(file.c_str()); }
  bool remove(const Text& file) { return SD_MMC.remove(file.c_str()); }
  bool rename(const Text& from,const Text& to) { return SD_MMC.rename(from.c_str(),to.c_str()); }
  bool read(const Text& path,Text& out) {
    fs::File f=SD_MMC.open(path.c_str(),FILE_READ);
    // Extra space for CRLF and a UTF-8 BOM from a desktop editor.
    if(!f || f.isDirectory() || !f.size() || f.size()>2*noteBodyLimit+noteTitleLimit+8) return false;
    out.resize(f.size());
    return f.read(reinterpret_cast<uint8_t*>(&out[0]),out.size())==out.size();
  }
  bool write(const Text& path,const Text& data) {
    fs::File f=SD_MMC.open(path.c_str(),FILE_WRITE);
    if(!f) return false;
    size_t n=f.write(reinterpret_cast<const uint8_t*>(data.data()),data.size());
    f.flush(); f.close();
    return n==data.size();
  }
  bool list(std::vector<Text>& names) {
    fs::File dir=SD_MMC.open("/notes");
    if(!dir || !dir.isDirectory()) return false;
    while(fs::File file=dir.openNextFile()) {
      if(!file.isDirectory()) {
        Text name=file.name();
        size_t slash=name.find_last_of('/');
        if(slash!=Text::npos) name.erase(0,slash+1);
        if(name.size()==17 && noteId(name.substr(0,13)) &&
           (name.substr(13)==".txt" || name.substr(13)==".bak")) {
          names.push_back(std::move(name));
          if(names.size()>=noteCountLimit*2) break;
        }
      }
      file.close();
    }
    return true;
  }
};
}
