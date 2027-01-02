// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../PocketApp.h"
#include "SnakeGame.h"

namespace pocket {
class SnakeApp final : public PocketApp {
  SnakeGame game;
  AppLaunch launch;
  uint32_t stepped=0;
  static uint32_t random(uint32_t bound) { return esp_random()%bound; }
  uint32_t interval() const {
    int base=launch.option=="slow"?400:launch.option=="fast"?190:280;
    return std::max(85,base-game.score*8);
  }
  void toggle(uint32_t now) {
    if(game.state==SnakeGame::Playing) game.state=SnakeGame::Paused;
    else {
      if(game.state==SnakeGame::Lost || game.state==SnakeGame::Won) game.reset(random);
      game.state=SnakeGame::Playing; stepped=now;
    }
  }
  void pause() { if(game.state==SnakeGame::Playing) game.state=SnakeGame::Paused; }
public:
  bool accepts(const AppLaunch& e) const override {
    return e.option.empty() || e.option=="slow" || e.option=="normal" || e.option=="fast";
  }
  void begin(AppContext&,const AppLaunch& e) override {
    if(launch.id!=e.id || launch.option!=e.option) game.reset(random);
    launch=e;
  }
  void end(AppContext&) override { pause(); }
  void visibility(AppContext&,bool visible) override { if(!visible) pause(); }
  bool keepAwake() const override { return game.state==SnakeGame::Playing; }
  bool preventDeepSleep() const override { return game.state==SnakeGame::Playing || game.state==SnakeGame::Paused; }
  AppAction tick(AppContext& c) override {
    if(game.state!=SnakeGame::Playing || c.now-stepped<interval()) return AppAction::None;
    stepped=c.now; game.step(random); return AppAction::Redraw;
  }
  void draw(AppContext& c) override {
    auto& ui=c.ui; auto& l=ui.layout; auto& gfx=c.board.canvas();
    constexpr uint16_t sky=0x3dbf, light=0xf7df, green=0x6e67, muted=0xb63a;
    ui.header(launch.name,c.battery,c.showBattery);
    ui.font(0);
    char score[20]; snprintf(score,sizeof(score),"Score %d",game.score);
    ui.label(score,8,l.top()+13,l.width/2-8,light);
    const char* state=game.state==SnakeGame::Playing?"Running":game.state==SnakeGame::Paused?"Paused":
      game.state==SnakeGame::Lost?"Trail ended":game.state==SnakeGame::Won?"Board cleared":"Ready";
    ui.label(state,l.width*3/4,l.top()+13,l.width/2-10,game.state==SnakeGame::Lost?0xfb49:muted,true);
    int top=l.top()+28,bottom=l.bottom()-44;
    int cell=std::min((l.width-12)/SnakeGame::side,(bottom-top)/SnakeGame::side);
    int size=SnakeGame::side*cell,x=(l.width-size)/2,y=top+(bottom-top-size)/2;
    gfx.fillRoundRect(x-2,y-2,size+4,size+4,5,0x39c7);
    gfx.fillRect(x,y,size,size,0x10e4);
    for(int i=0;i<SnakeGame::total;++i) {
      int px=x+i%SnakeGame::side*cell,py=y+i/SnakeGame::side*cell;
      if((i%SnakeGame::side+i/SnakeGame::side)%2==1) gfx.fillRect(px,py,cell,cell,0x1905);
    }
    if(game.food>=0) gfx.fillCircle(x+game.food%SnakeGame::side*cell+cell/2,y+game.food/SnakeGame::side*cell+cell/2,std::max(2,cell/3),0xfcc4);
    for(int i=game.length-1;i>=0;--i) {
      int px=x+game.body[i]%SnakeGame::side*cell,py=y+game.body[i]/SnakeGame::side*cell;
      gfx.fillRoundRect(px+1,py+1,cell-2,cell-2,3,i?green:sky);
    }
    // Four large touch buttons, sized independently of the board cells.
    const char* directions[]={"Left","Up","Down","Right"};
    for(int i=0;i<4;++i) {
      int left=i*l.width/4,w=(i+1)*l.width/4-left;
      gfx.fillRoundRect(left+3,l.bottom()-37,w-6,33,5,0x2146);
      ui.label(directions[i],left+w/2,l.bottom()-20,w-8,light,true);
    }
    ui.footer(game.state==SnakeGame::Playing?"Pause":game.state==SnakeGame::Paused?"Resume":"Start","New");
  }
  AppAction tap(AppContext& c,int x,int y) override {
    auto& l=c.ui.layout;
    if(y<l.top()) return AppAction::Back;
    if(y>=l.bottom()) {
      switch(l.footerAt(x)) {
        case Layout::Back: return AppAction::Back;
        case Layout::Home: return AppAction::Home;
        case Layout::Previous: toggle(c.now); break;
        case Layout::Next: game.reset(random); break;
      }
      return AppAction::Redraw;
    }
    if(y>=l.bottom()-40) {
      const SnakeGame::Direction d[]={SnakeGame::Left,SnakeGame::Up,SnakeGame::Down,SnakeGame::Right};
      game.steer(d[x*4/l.width]); return AppAction::Redraw;
    }
    return AppAction::None;
  }
  AppAction key(AppContext& c,char k) override {
    if(k==keyEscape) return AppAction::Back;
    if(k==keyEnter || k==' ') toggle(c.now);
    else if(k=='n'||k=='N') game.reset(random);
    else if(k==keyUp || k=='w' || k=='W') game.steer(SnakeGame::Up);
    else if(k==keyDown || k=='s' || k=='S') game.steer(SnakeGame::Down);
    else if(k==keyLeft || k=='a' || k=='A') game.steer(SnakeGame::Left);
    else if(k==keyRight || k=='d' || k=='D') game.steer(SnakeGame::Right);
    else return AppAction::None;
    return AppAction::Redraw;
  }
};
static SnakeApp app;
static RegisterApp registration({"snake","Snake",0x66cc77,40,&app,"snake"});
}
