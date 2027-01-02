// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
namespace pocket {
struct Layout {
  int width, height;
  int top() const { return width == 240 ? 44 : 56; }
  int bottom() const { return height - (width == 240 ? 44 : 54); }
  int rows() const { return width == 240 ? 5 : 7; }
  int lineHeight(int size) const { return size==2?30:size==1?23:19; }
  int textRows(int size=0) const { return (bottom()-top()-8)/lineHeight(size); }
  int answersTop() const { return top()+(width==240?60:82); }
  int answerHeight() const { return (bottom()-answersTop())/5; }
  int answerAt(int y) const { return y<answersTop()?-1:(y-answersTop())/answerHeight(); }
  int wifiQrTop() const { return top()+(width==240?26:36); }
  int wifiRowHeight() const { return width==240?20:30; }
  int wifiDetailsTop() const { return bottom()-4*wifiRowHeight(); }
  int qrSize(int modules,int available) const {
    int cells=modules+8;
    return ((available<width?available:width)/cells)*cells;
  }
  bool wifiQrAt(int x,int y) const {
    int side=wifiDetailsTop()-wifiQrTop();
    return y>=wifiQrTop() && y<wifiDetailsTop() && x>=(width-side)/2 && x<(width+side)/2;
  }
  bool wifiAddressAt(int y) const {
    return y>=wifiDetailsTop()+2*wifiRowHeight() && y<wifiDetailsTop()+3*wifiRowHeight();
  }
  int keyHeight() const { return width==240?36:52; }
  int keyboardTop() const { return bottom()-4*keyHeight(); }
  int noteTop() const { return top()+28; }
  int noteBottom(bool touch) const { return touch?keyboardTop():bottom(); }
  int noteCell(int size=0) const { return 12+6*size; }
  int noteLine(int size=0) const { return 18+8*size; }
  int noteRows(bool touch,int size=0) const { return (noteBottom(touch)-noteTop()-4)/noteLine(size); }
  int noteColumns(int size=0) const { return (width-24)/noteCell(size); }
  int noteToolbarAt(int x,int y) const { return y>=top() && y<noteTop()?x*3/width:-1; }
  int chatRows() const { return width==240?3:5; }
  int chatHeight() const { return (bottom()-top()-30)/chatRows(); }
  int chatAt(int y) const {
    if (y<top() || y>=bottom()-30) return -1;
    int slot=(y-top())/chatHeight();
    return slot<chatRows()?slot:-1;
  }
  int rowHeight() const { return (bottom()-top()-28) / rows(); }
  int rowAt(int y) const {
    if (y < top() || y >= bottom()) return -1;
    int row = (y-top()) / rowHeight();
    return row < rows() ? row : -1;
  }
  enum Action { Back, Previous, Next, Home };
  Action footerAt(int x) const { return Action(x*4/width); }
  int settingHeight() const { return (bottom()-top())/8; }
  int settingAt(int y) const {
    if (y<top() || y>=bottom()) return -1;
    int unit=(y-top())/settingHeight();
    return unit<2 ? 0 : unit<8 ? unit-1 : -1;
  }
  int sliderX(int level) const { return 20+((level-30)*(width-40)+112)/225; }
  int sliderLevel(int x) const {
    if (x<=20) return 30;
    if (x>=width-20) return 255;
    return 30+((x-20)*225+(width-40)/2)/(width-40);
  }
  int reloadY() const { return bottom()-rowHeight(); }
  int aboutStatsTop() const { return top()+40; }
  int aboutStatHeight() const { return (reloadY()-aboutStatsTop())/8; }
  enum AboutAction { AboutNone, AboutWebsite, AboutReload };
  AboutAction aboutActionAt(int x,int y) const {
    if (y<reloadY()+3 || y>=bottom()-3) return AboutNone;
    if (x>=7 && x<width/2-3) return AboutWebsite;
    if (x>=width/2+3 && x<width-7) return AboutReload;
    return AboutNone;
  }
};
}
