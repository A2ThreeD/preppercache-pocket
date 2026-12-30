// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../services/Library.h"
#include "../services/MeshState.h"
#include "../ui/Layout.h"
#include "KeyboardInput.h"

namespace pocket {
struct MeshEditor {
  Text draft,alias;
  bool naming=false,shift=false,symbols=false,waypoint=false;
  void begin(bool rename,const char* current) {
    naming=rename; waypoint=false;
    shift=symbols=false;
    if (rename) alias=current;
  }
  void beginWaypoint(const char* current) { begin(true,current); waypoint=true; }
  const Text& value() const { return naming?alias:draft; }
  size_t limit() const { return waypoint?15:naming?sizeof(Frame::name)-1:sizeof(Frame::text)-1; }
  const char* row(int i) const {
    static const char* const keys[][3]={
      {"qwertyuiop","asdfghjkl","zxcvbnm"},
      {"QWERTYUIOP","ASDFGHJKL","ZXCVBNM"},
      {"1234567890","-/:;()@&+","_.,?!'#"}
    };
    return keys[symbols?2:shift?1:0][i];
  }
  const char* control(int i) const {
    switch(i) {
      case 0: return symbols?"ABC":"123";
      case 1: return shift?"abc":"ABC";
      case 2: return "Space";
      default: return "Del";
    }
  }
  void key(char c) {
    Text& text=naming?alias:draft;
    if(c==keyBackspace) { if(!text.empty()) text.pop_back(); }
    else if(c>=32 && c<=126 && text.size()<limit()) text+=c;
  }
  void tap(const Layout& l,int x,int y) {
    if (x<0 || x>=l.width || y<l.keyboardTop() || y>=l.bottom()) return;
    int r=(y-l.keyboardTop())/l.keyHeight();
    char c=' ';
    if (r==3) {
      switch (x*4/l.width) {
        case 0: symbols=!symbols; shift=false; return;
        case 1: shift=!shift; symbols=false; return;
        case 3: key(keyBackspace); return;
      }
    } else {
      const char* keys=row(r);
      c=keys[x*strlen(keys)/l.width];
    }
    key(c);
  }
  Text trimmed() const {
    const Text& s=value();
    auto first=s.find_first_not_of(' ');
    return first==Text::npos?Text{}:s.substr(first,s.find_last_not_of(' ')-first+1);
  }
};
}
