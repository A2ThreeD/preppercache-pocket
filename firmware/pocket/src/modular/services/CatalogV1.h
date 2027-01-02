// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Library.h"
#include <algorithm>
#include <utility>

namespace pocket {
// CSV dialect: UTF-8, comma separated, RFC-style doubled quotes. Physical
// newlines inside quoted fields are rejected to keep SD metadata/UI bounded.
template<class Emit>
bool csvRows(Text source,Emit emit) {
  if(source.empty() || source.size()>32768) return false;
  stripBom(source);
  std::vector<Text> fields;
  Text current;
  bool quoted=false,closed=false;
  unsigned row=1;
  auto field=[&](){fields.push_back(std::move(current));current.clear();closed=false;};
  for(size_t i=0;i<=source.size();++i) {
    bool eof=i==source.size();
    char c=eof?'\n':source[i];
    if(c=='\r') {
      if(i+1>=source.size() || source[i+1]!='\n') return false;
      continue;
    }
    if(quoted) {
      if(c=='\n' || c=='\r' || eof || static_cast<unsigned char>(c)<32) return false;
      if(c=='"') {
        if(i+1<source.size() && source[i+1]=='"') { current+='"'; ++i; }
        else {quoted=false;closed=true;}
      } else current+=c;
    } else if(c==',' || c=='\n') {
      if(eof && current.empty() && fields.empty() && !closed) break;
      field();
      if(fields.size()>12) return false;
      if(c=='\n') {
        if(!(fields.size()==1 && fields[0].empty()) && !emit(fields,row)) return false;
        fields.clear();++row;
      }
    } else {
      if(closed || static_cast<unsigned char>(c)<32 || c==127) return false;
      if(c=='"') {if(!current.empty()) return false;quoted=true;}
      else current+=c;
    }
    if(current.size()>512) return false;
  }
  return !quoted;
}
inline bool csvNumber(const Text& s,unsigned& n) {
  if(s.empty() || s.size()>5 || s.find_first_not_of("0123456789")!=Text::npos) return false;
  n=unsigned(strtoul(s.c_str(),nullptr,10)); return n<=65535;
}
inline bool csvColor(const Text& s,unsigned& color) {
  if(s.empty()){color=0x38b6ff;return true;}
  if(s.size()!=7 || s[0]!='#' || s.find_first_not_of("0123456789abcdefABCDEF",1)!=Text::npos) return false;
  color=unsigned(strtoul(s.c_str()+1,nullptr,16));return true;
}
inline bool catalogText(const Text& s,size_t max,bool optional=false) {
  if(s.empty()) return optional;
  if(s.size()>max || s.find_first_not_of(" ")==Text::npos) return false;
  for(unsigned char c:s) if(c<32 || c==127) return false;
  return true;
}
inline bool endsWith(const Text& path,const Text& ext) {
  return path.size()>=ext.size() && path.compare(path.size()-ext.size(),ext.size(),ext)==0;
}
template<class Emit>
inline bool catalogTable(const char* name,Text data,const std::vector<Text>& header,Text& error,Emit emit) {
  bool first=true;
  bool ok=csvRows(std::move(data),[&](const std::vector<Text>& row,unsigned number) {
    if(first) {first=false;if(row==header) return true;}
    else if(row.size()==header.size() && emit(row)) return true;
    error=Text(name)+" row "+std::to_string(number);return false;
  });
  if(!ok || first) {if(error.empty()) error=Text("Invalid ")+name;return false;}
  return true;
}
inline bool loadCatalogV1(Text pack,Text categories,Text documents,Library& out,Text& error) {
  Library next;
  error.clear();
  if(!catalogTable("pack.csv",std::move(pack),{"schema_version","pack_id","pack_version","title","region","language"},error,[&](const std::vector<Text>& r){
    if(!next.packId.empty() || r[0]!="1" || !validId(r[1]) || !catalogText(r[2],40) ||
       !catalogText(r[3],100) || !catalogText(r[4],80,true) || !catalogText(r[5],20,true)) return false;
    next.packId=r[1];next.packVersion=r[2];next.packTitle=r[3];next.region=r[4];next.language=r[5];return true;
  }) || next.packId.empty()) {if(error.empty()) error="Missing pack metadata";return false;}
  if(!catalogTable("categories.csv",std::move(categories),{"id","parent_id","title","sort_order","icon","color"},error,[&](const std::vector<Text>& r){
    Entry e{};
    if(next.categories.size()>=64 || !validId(r[0]) || next.categoryIndex(r[0])>=0 ||
       (!r[1].empty() && !validId(r[1])) || !catalogText(r[2],100) ||
       !csvNumber(r[3],e.order) || (!r[4].empty() && !validId(r[4])) || !csvColor(r[5],e.color)) return false;
    e.id=r[0];e.parent=r[1];e.title=r[2];e.icon=r[4];
    // Older locally migrated packs keep their category ID and links.
    if(next.packId=="legacy-local" && e.id=="goodboy") {e.title="Pets";e.icon="pets";}
    next.categories.push_back(std::move(e));return true;
  }) || next.categories.empty()) {if(error.empty()) error="No categories";return false;}
  // Validate parent chains before exposing the tree. Five category levels
  // leave space for Reader and Picture in the existing eight-entry history.
  for(const auto& c:next.categories) {
    Text parent=c.parent;
    unsigned depth=1;
    while(!parent.empty()) {
      int p=next.categoryIndex(parent);
      if(p<0 || ++depth>5) {error="Bad category tree: "+c.id;return false;}
      parent=next.categories[p].parent;
    }
  }
  auto order=[](const Entry& a,const Entry& b){return a.order==b.order?a.id<b.id:a.order<b.order;};
  std::sort(next.categories.begin(),next.categories.end(),order);
  next.articles.resize(next.categories.size());
  next.children.resize(next.categories.size());
  for(size_t i=0;i<next.categories.size();++i) {
    auto& c=next.categories[i];
    if(c.parent.empty()) next.roots.push_back(i);
    else next.children[next.categoryIndex(c.parent)].push_back(i);
  }
  unsigned total=0;
  if(!catalogTable("documents.csv",std::move(documents),{"id","category_id","title","path","format","sort_order","tags","source_id","review_status"},error,[&](const std::vector<Text>& r){
    Entry e{};
    int category=next.categoryIndex(r[1]);
    if(total>=256 || !validId(r[0]) || next.document(r[0]) || category<0 ||
       !catalogText(r[2],120) || !safeRelative(r[3]) || r[3].compare(0,8,"content/")!=0 ||
       (r[4]!="md" && r[4]!="txt" && r[4]!="epub") || !endsWith(r[3],"."+r[4]) ||
       !csvNumber(r[5],e.order) || !catalogText(r[6],200,true) ||
       (!r[7].empty() && !validId(r[7])) || !catalogText(r[8],40,true)) return false;
    e.id=r[0];e.title=r[2];e.path=r[3];e.format=r[4];e.tags=r[6];e.source=r[7];e.review=r[8];
    next.articles[category].push_back(std::move(e));++next.categories[category].count;++total;return true;
  })) return false;
  for(auto& group:next.articles) std::sort(group.begin(),group.end(),order);
  next.v1=true;out=std::move(next);return true;
}
}
