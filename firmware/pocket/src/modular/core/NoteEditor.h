// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../services/Library.h"
#include "KeyboardInput.h"
#include "MeshEditor.h"
#include <algorithm>

namespace pocket {
constexpr size_t noteTitleLimit=48, noteBodyLimit=8192, noteCountLimit=128;
struct NoteLine { uint16_t start,end; NoteLine(size_t a,size_t b):start(a),end(b) {} };
class NoteEditor {
public:
  Text text;
  size_t cursor=0, first=0, limit=noteBodyLimit;
  bool multiline=true;
  MeshEditor keys; // reuse the existing touchscreen key labels and modes
  std::vector<NoteLine> lines;
  void begin(const Text& value,bool body) {
    text=value; cursor=text.size(); first=0;
    multiline=body; limit=body?noteBodyLimit:noteTitleLimit;
    keys.shift=keys.symbols=false;
    lines.clear();
  }
  void key(char c) {
    if(c==keyLeft) { if(cursor) --cursor; }
    else if(c==keyRight) { if(cursor<text.size()) ++cursor; }
    else if(c==keyHome) cursor=0;
    else if(c==keyEnd) cursor=text.size();
    else if(c==keyUp || c==keyDown) {
      if(lines.empty()) return;
      size_t row=lineAt(cursor);
      size_t col=cursor-lines[row].start;
      if(c==keyUp && row) --row;
      else if(c==keyDown && row+1<lines.size()) ++row;
      else return;
      cursor=std::min(lines[row].start+col,size_t(lines[row].end));
    } else if(c==keyBackspace) {
      if(cursor) text.erase(--cursor,1);
    } else if(c==keyDelete) {
      if(cursor<text.size()) text.erase(cursor,1);
    } else if(c==keyEnter && multiline && text.size()<limit) {
      text.insert(cursor++,1,'\n');
    } else if(c>=32 && c<=126 && text.size()<limit) text.insert(cursor++,1,c);
  }
  // Fixed-width visual lines preserve explicit newlines and all whitespace.
  void wrap(size_t columns) {
    if(!columns) columns=1;
    lines.clear();
    size_t start=0;
    for(size_t i=0;i<text.size();++i) {
      if(text[i]=='\n') { lines.push_back({start,i}); start=i+1; }
      else if(i-start==columns) { lines.push_back({start,i}); start=i; }
    }
    lines.push_back({start,text.size()});
  }
  size_t lineAt(size_t pos) const {
    size_t row=0;
    while(row+1<lines.size() && lines[row+1].start<=pos) ++row;
    return row;
  }
  void clamp(size_t rows,bool follow) {
    if(!rows || lines.empty()) return;
    if(follow) {
      size_t row=lineAt(cursor);
      if(row<first) first=row;
      if(row>=first+rows) first=row-rows+1;
    }
    first=std::min(first,lines.size()>rows?lines.size()-rows:0);
  }
  void page(int direction,size_t rows) {
    if(direction<0) first=first>rows?first-rows:0;
    else first+=rows;
    clamp(rows,false);
  }
  void place(size_t row,size_t column) {
    if(row>=lines.size()) { cursor=text.size(); return; }
    cursor=std::min(lines[row].start+column,size_t(lines[row].end));
    // A soft-wrap boundary belongs to the following row. Avoid moving
    // a tapped cursor into the next row unless the user taps that row.
    if(row+1<lines.size() && cursor==lines[row+1].start && cursor>lines[row].start) --cursor;
  }
  const char* control(int i) const {
    switch(i) {
      case 0: return keys.symbols?"ABC":"123";
      case 1: return keys.shift?"abc":"ABC";
      case 2: return "Space";
      case 3: return multiline?"Enter":"Done";
      default: return "Del";
    }
  }
  char tapKey(int row,int x,int width) {
    if(row<0 || row>3 || x<0 || x>=width) return 0;
    if(row<3) {
      const char* k=keys.row(row); return k[x*strlen(k)/width];
    }
    switch(x*5/width) {
      case 0: keys.symbols=!keys.symbols; keys.shift=false; return 0;
      case 1: keys.shift=!keys.shift; keys.symbols=false; return 0;
      case 2: return ' ';
      case 3: return keyEnter;
      default: return keyBackspace;
    }
  }
};
}
