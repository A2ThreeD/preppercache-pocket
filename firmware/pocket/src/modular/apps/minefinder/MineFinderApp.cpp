// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../PocketApp.h"
#include "Minefield.h"

namespace pocket {
class MineFinderApp final : public PocketApp {
  Minefield game;
  AppLaunch launch;
  int difficulty=0, cursor=0;
  bool marking=false, visible=false, running=false, keyboardCursor=false;
  uint32_t started=0, elapsed=0, shownSeconds=0;
  static int option(const Text& s) { return s=="hard"?2:s=="normal"?1:0; }
  static uint32_t random(uint32_t bound) { return esp_random()%bound; }
  uint32_t seconds(uint32_t now) const { return (elapsed+(running?now-started:0))/1000; }
  void pause(uint32_t now) { if(running) elapsed+=now-started; running=false; }
  void resume(uint32_t now) {
    if(game.state==Minefield::Playing && visible && !running) { started=now; running=true; }
  }
  void reset() {
    static const int sizes[]={8,9,10},counts[]={8,14,22};
    game.reset(sizes[difficulty],counts[difficulty]);
    cursor=0; marking=keyboardCursor=running=false; elapsed=shownSeconds=0;
  }
  struct Grid { int x,y,cell; };
  Grid grid(const Layout& l) const {
    int top=l.top()+30, bottom=l.bottom()-27;
    int cell=std::min((l.width-12)/game.side,(bottom-top)/game.side);
    return {(l.width-cell*game.side)/2,top+(bottom-top-cell*game.side)/2,cell};
  }
  void act(AppContext& ctx,int index,bool mark) {
    if(mark) game.flag(index);
    else {
      game.reveal(index,random);
      if(game.state==Minefield::Playing) resume(ctx.now);
      else pause(ctx.now);
    }
  }
public:
  bool accepts(const AppLaunch& entry) const override {
    return entry.option.empty() || entry.option=="easy" || entry.option=="normal" || entry.option=="hard";
  }
  void begin(AppContext& c,const AppLaunch& entry) override {
    if(launch.id!=entry.id || launch.option!=entry.option) { difficulty=option(entry.option); reset(); }
    launch=entry; visible=true; resume(c.now);
  }
  void end(AppContext& c) override { pause(c.now); visible=false; }
  void visibility(AppContext& c,bool value) override {
    visible=value; if(value) resume(c.now); else pause(c.now);
  }
  bool preventDeepSleep() const override { return game.state==Minefield::Playing; }
  AppAction tick(AppContext& c) override {
    uint32_t current=seconds(c.now);
    if(current!=shownSeconds) { shownSeconds=current; return AppAction::Redraw; }
    return AppAction::None;
  }
  void draw(AppContext& c) override {
    auto& ui=c.ui; auto& l=ui.layout; auto& gfx=c.board.canvas();
    constexpr uint16_t sky=0x3dbf, light=0xf7df, muted=0xb63a, copper=0xfcc4;
    ui.header(launch.name,c.battery,c.showBattery);
    ui.font(0);
    char text[24];
    snprintf(text,sizeof(text),"Mines %d",game.mines-game.flags);
    ui.label(text,8,l.top()+14,l.width/3-8,light);
    snprintf(text,sizeof(text),"%lus",(unsigned long)seconds(c.now));
    ui.label(text,l.width/2,l.top()+14,l.width/3-6,light,true);
    const char* names[]={"Easy","Normal","Hard"};
    gfx.fillRoundRect(l.width*2/3,l.top()+3,l.width/3-7,23,4,0x2146);
    ui.label(names[difficulty],l.width*5/6-3,l.top()+14,l.width/3-10,sky,true);
    auto g=grid(l);
    static const uint16_t digits[]={0,0x3dbf,0x6e67,0xfcc4,0xc51f,0xfb49,0x5eeb,0xf7df,0xb63a};
    for(int i=0;i<game.total();++i) {
      int x=g.x+(i%game.side)*g.cell,y=g.y+(i/game.side)*g.cell, s=g.cell;
      uint8_t cell=game.cells[i]; bool open=cell&Minefield::Open;
      bool showMine=(game.state==Minefield::Lost || game.state==Minefield::Won) && (cell&Minefield::Mine);
      uint16_t color=open?0x1905:0x3a4a;
      if(i==game.exploded) color=0xa247;
      gfx.fillRoundRect(x+1,y+1,s-2,s-2,3,color);
      if(!open && !showMine) gfx.drawFastHLine(x+3,y+3,s-6,0x628d);
      int cx=x+s/2,cy=y+s/2;
      if(showMine) {
        // Original hazard marker: diamond with a small center dot.
        int r=std::max(3,s/3-1);
        gfx.fillTriangle(cx,cy-r,cx-r,cy,cx+r,cy,i==game.exploded?0xfb49:copper);
        gfx.fillTriangle(cx,cy+r,cx-r,cy,cx+r,cy,i==game.exploded?0xfb49:copper);
        gfx.fillCircle(cx,cy,2,0x1905);
      } else if(cell&Minefield::Flag) {
        gfx.drawFastVLine(cx-3,cy-5,11,light);
        gfx.fillTriangle(cx-2,cy-5,cx+5,cy-2,cx-2,cy+1,sky);
        if(game.state==Minefield::Lost && !(cell&Minefield::Mine)) {
          gfx.drawLine(x+3,y+3,x+s-4,y+s-4,0xfb49);
          gfx.drawLine(x+s-4,y+3,x+3,y+s-4,0xfb49);
        }
      } else if(open) {
        int n=game.adjacent(i);
        if(n) ui.label(Text(1,char('0'+n)),cx,cy,s-2,digits[n],true);
      }
      if(keyboardCursor && i==cursor) gfx.drawRoundRect(x,y,s,s,3,sky);
    }
    const char* status=game.state==Minefield::Won?"Field cleared!":game.state==Minefield::Lost?"Hazard hit - New to retry":marking?"Tap to mark / unmark":"Tap to reveal";
    ui.label(status,l.width/2,l.bottom()-13,l.width-12,game.state==Minefield::Won?0x6e67:game.state==Minefield::Lost?0xfb49:muted,true);
    ui.footer(marking?"Mark":"Reveal","New");
  }
  AppAction tap(AppContext& c,int x,int y) override {
    auto& l=c.ui.layout;
    if(y<l.top()) return AppAction::Back;
    if(y>=l.bottom()) {
      switch(l.footerAt(x)) {
        case Layout::Back: return AppAction::Back;
        case Layout::Home: return AppAction::Home;
        case Layout::Previous: marking=!marking; break;
        case Layout::Next: reset(); break;
      }
      return AppAction::Redraw;
    }
    if(y<l.top()+30 && x>=l.width*2/3) {difficulty=(difficulty+1)%3; reset(); return AppAction::Redraw;}
    auto g=grid(l);
    if(x<g.x || y<g.y || x>=g.x+g.cell*game.side || y>=g.y+g.cell*game.side) return AppAction::None;
    cursor=(y-g.y)/g.cell*game.side+(x-g.x)/g.cell; keyboardCursor=false;
    act(c,cursor,marking); return AppAction::Redraw;
  }
  AppAction key(AppContext& c,char k) override {
    if(k==keyEscape) return AppAction::Back;
    if(k=='n'||k=='N') reset();
    else if(k=='d'||k=='D') {difficulty=(difficulty+1)%3; reset();}
    else if(k=='f'||k=='F') {keyboardCursor=true; act(c,cursor,true);}
    else if(k==keyEnter || k==' ') {keyboardCursor=true; act(c,cursor,false);}
    else if(k==keyLeft || k==keyRight || k==keyUp || k==keyDown) {
      int x=cursor%game.side,y=cursor/game.side;
      if(k==keyLeft && x) --x; if(k==keyRight && x+1<game.side) ++x;
      if(k==keyUp && y) --y; if(k==keyDown && y+1<game.side) ++y;
      cursor=y*game.side+x; keyboardCursor=true;
    } else return AppAction::None;
    return AppAction::Redraw;
  }
};
static MineFinderApp app;
static RegisterApp registration({"mine-finder","Mine Finder",0xf4a958,30,&app,"mine-finder"});
}
