// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "VectorMap.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace pocket {
constexpr int vectorDefaultThickness=2;
constexpr int vectorLabelMinZoom=13;
inline int vectorThickness(int value) { return value>=1 && value<=3?value:vectorDefaultThickness; }
inline int nextVectorThickness(int value) { return vectorThickness(value)%3+1; }
inline int vectorStrokeWidth(int kind,int thickness) {
  return kind==VRoadMajor || kind==VRoad || kind==VTrail?vectorThickness(thickness):1;
}
// Priority is independent of the source feature ordering and chunk boundaries.
inline int vectorLabelPriority(int kind,int zoom) {
  if(kind==VRoadMajor && zoom>=vectorLabelMinZoom) return 5;
  if(kind==VRoad && zoom>=14) return 4;
  if(kind==VTrail && zoom>=15) return 3;
  if(kind==VPoi && zoom>=15) return 2;
  if(kind==VContour && zoom>=16) return 1;
  return 0;
}
inline std::string vectorStreetName(const char* name,size_t length) {
  struct Abbreviation { const char* full; const char* shortName; };
  static constexpr Abbreviation directions[]={
    {"north","N"},{"south","S"},{"east","E"},{"west","W"},
    {"northeast","NE"},{"northwest","NW"},{"southeast","SE"},{"southwest","SW"},
    {"north-east","NE"},{"north-west","NW"},{"south-east","SE"},{"south-west","SW"},
    {"n","N"},{"s","S"},{"e","E"},{"w","W"},{"ne","NE"},{"nw","NW"},{"se","SE"},{"sw","SW"}
  };
  static constexpr Abbreviation suffixes[]={
    {"street","St"},{"avenue","Ave"},{"road","Rd"},{"boulevard","Blvd"},
    {"drive","Dr"},{"lane","Ln"},{"court","Ct"},{"place","Pl"},
    {"highway","Hwy"},{"parkway","Pkwy"},{"terrace","Ter"},{"circle","Cir"},
    {"trail","Trl"},{"way","Way"}
  };
  auto lower=[](std::string s) {
    for(char& c:s) c=char(std::tolower(static_cast<unsigned char>(c)));
    return s;
  };
  std::string result;
  size_t pos=0;
  while(pos<length) {
    while(pos<length && std::isspace(static_cast<unsigned char>(name[pos]))) ++pos;
    if(pos==length) break;
    size_t start=pos;
    while(pos<length && !std::isspace(static_cast<unsigned char>(name[pos]))) ++pos;
    std::string token(name+start,pos-start), key=lower(token);
    if(!key.empty() && key.back()=='.') key.pop_back();
    // Also recognize two-token compass directions.
    if(key=="north" || key=="south") {
      size_t next=pos;
      while(next<length && std::isspace(static_cast<unsigned char>(name[next]))) ++next;
      size_t end=next;
      while(end<length && !std::isspace(static_cast<unsigned char>(name[end]))) ++end;
      auto second=lower(std::string(name+next,end-next));
      if(second=="east" || second=="west") {key+=second;pos=end;}
    }
    for(const auto& d:directions) if(key==d.full) {token=d.shortName;break;}
    for(const auto& s:suffixes) if(key==s.full) {token=s.shortName;break;}
    if(!result.empty()) result+=' ';
    result+=token;
  }
  return result;
}
}
