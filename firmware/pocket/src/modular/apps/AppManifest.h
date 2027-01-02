// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../services/Library.h"

namespace pocket {
constexpr unsigned appApiVersion=1;
inline bool appId(const Text& id) {
  return !id.empty() && id.size()<=32 &&
    id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-")==Text::npos &&
    id.front()!='-' && id.back()!='-';
}
struct AppLaunch {
  Text id,name,engine,option,icon;
};
inline bool appPrintable(const Text& s,size_t limit) {
  if(s.empty() || s.size()>limit) return false;
  for(unsigned char c:s) if(c<32 || c>126) return false;
  return true;
}
inline bool parseAppManifest(const Text& id,const Text& data,AppLaunch& launch) {
  if(!appId(id) || data.empty() || data.size()>1024) return false;
  AppLaunch next; next.id=id;
  unsigned seen=0;
  for(size_t start=0;start<data.size();) {
    size_t end=data.find('\n',start);
    Text line=data.substr(start,end-start);
    if(!line.empty() && line.back()=='\r') line.pop_back();
    if(!line.empty() && line[0]!='#') {
      auto sep=line.find('=');
      if(sep==Text::npos) return false;
      Text key=line.substr(0,sep),value=line.substr(sep+1);
      unsigned bit=0;
      if(key=="api" && value=="1") bit=1;
      else if(key=="name" && appPrintable(value,36)) { bit=2; next.name=value; }
      else if(key=="engine" && appId(value)) { bit=4; next.engine=value; }
      else if(key=="option" && appPrintable(value,24)) { bit=8; next.option=value; }
      else if(key=="icon" && appId(value)) { bit=16; next.icon=value; }
      else return false;
      if(seen&bit) return false;
      seen|=bit;
    }
    if(end==Text::npos) break;
    start=end+1;
  }
  if((seen&7)!=7) return false;
  launch=std::move(next); return true;
}
}
