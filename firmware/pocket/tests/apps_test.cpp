// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/apps/AppManifest.h"
#include "../src/modular/apps/AppIcon.h"
#include "../src/modular/apps/minefinder/Minefield.h"
#include "../src/modular/apps/snake/SnakeGame.h"
#include <cassert>

using namespace pocket;

static uint32_t zero(uint32_t bound) { assert(bound>0); return 0; }
static void manifestTests() {
  AppLaunch app;
  assert(parseAppManifest("mines-hard","# sample\r\napi=1\r\nname=Mine Finder Expert\r\nengine=mine-finder\r\noption=hard\r\n",app));
  assert(app.id=="mines-hard" && app.engine=="mine-finder" && app.option=="hard");
  assert(parseAppManifest("snake-slow","name=Slow Snake\nengine=snake\napi=1",app));
  assert(app.option.empty());
  assert(app.icon.empty() && appIcon(app.icon)==AppIcon::Initial && appInitial(app.name)=='S');
  assert(parseAppManifest("mines-custom","api=1\nname=Custom Mines\nengine=mine-finder\nicon=mine-finder\n",app));
  assert(appIcon(app.icon)==AppIcon::MineFinder);
  assert(parseAppManifest("icon-fallback","api=1\nname=Custom Snake\nengine=snake\nicon=unrecognized\n",app));
  assert(appIcon(app.icon)==AppIcon::Initial && appInitial(app.name)=='C');
  assert(!parseAppManifest("bad","api=1\nname=Bad\nengine=snake\nicon=../file\n",app));
  assert(!parseAppManifest("bad","api=1\nname=Bad\nengine=snake\nicon=snake\nicon=notes\n",app));
  assert(appIcon("notes")==AppIcon::Notes && appIcon("flashlight")==AppIcon::Flashlight && appIcon("snake")==AppIcon::Snake);
  assert(appInitial("  flash tools")=='F' && appInitial("123")=='1' && appInitial("...")=='?');
  assert(appIconInk(0xffffff)==0x10e4 && appIconInk(0x101010)==0xffff);

  assert(!parseAppManifest("../notes","api=1\nname=Notes\nengine=snake\n",app));
  assert(!parseAppManifest("bad","api=2\nname=Bad\nengine=snake",app));
  assert(!parseAppManifest("bad","api=1\nname=Bad\nengine=snake\nengine=mine-finder",app));
  assert(!parseAppManifest("bad","api=1\nname=Bad",app));
  assert(!parseAppManifest("bad","api=1\nname=Bad\nengine=../snake",app));
  assert(!parseAppManifest("bad","api=1\nname=Bad\nengine=snake\nexec=payload.bin",app));
  assert(!parseAppManifest("bad",Text(1025,'x'),app));
  assert(!appId("Upper") && !appId("-bad") && !appId("bad-") && !appId("a/b"));
}

static void mineTests() {
  Minefield game;
  for(int side=8;side<=10;++side) {
    int count=side==8?8:side==9?14:22;
    for(int first=0;first<side*side;++first) {
      game.reset(side,count);
      assert(game.flag(first) && game.flags==1 && !game.reveal(first,zero) && game.state==Minefield::Ready);
      assert(game.flag(first) && game.flags==0);
      uint32_t seed=uint32_t(first+1);
      auto rng=[&](uint32_t bound) { seed=seed*1664525u+1013904223u; return seed%bound; };
      assert(game.reveal(first,rng));
      assert((game.cells[first]&Minefield::Open) && !(game.cells[first]&Minefield::Mine));
      assert(game.adjacent(first)==0);
      int mines=0, opened=0;
      for(int i=0;i<game.total();++i) {
        if(game.cells[i]&Minefield::Mine) ++mines;
        if(game.cells[i]&Minefield::Open) { ++opened; assert(!(game.cells[i]&Minefield::Mine)); }
      }
      assert(mines==count && opened==game.opened && opened>0);
      if(game.state==Minefield::Playing) {
        for(int i=0;i<game.total();++i)
          if(!(game.cells[i]&(Minefield::Mine|Minefield::Open))) game.reveal(i,rng);
        assert(game.state==Minefield::Won && game.opened==game.total()-game.mines);
      }
      assert(!game.flag(first) && !game.reveal(first,rng));
    }
  }
  game.reset(8,1); game.state=Minefield::Playing; game.cells[0]=Minefield::Mine;
  assert(game.state==Minefield::Playing);
  for(int i=0;i<game.total();++i) if(game.cells[i]&Minefield::Mine) {
    assert(game.reveal(i,zero) && game.state==Minefield::Lost && game.exploded==i);
    break;
  }
  // Number chording: a correctly marked mine opens its unmarked neighbors.
  game.reset(4,1); game.state=Minefield::Playing;
  game.cells[0]=Minefield::Mine|Minefield::Flag; game.flags=1;
  game.cells[5]=Minefield::Open; game.opened=1;
  assert(game.adjacent(5)==1 && game.nearbyFlags(5)==1);
  assert(game.reveal(5,zero) && game.state==Minefield::Won);
  // A wrong flag with the right count should expose the unmarked mine.
  game.reset(4,1); game.state=Minefield::Playing;
  game.cells[0]=Minefield::Mine; game.cells[1]=Minefield::Flag; game.flags=1;
  game.cells[5]=Minefield::Open; game.opened=1;
  assert(game.reveal(5,zero) && game.state==Minefield::Lost && game.exploded==0);
}

static void snakeTests() {
  SnakeGame game;
  game.reset(zero);
  assert(game.state==SnakeGame::Ready && game.length==3 && game.score==0 && !game.contains(game.food,game.length));
  int initial=game.body[0];
  game.step(zero); assert(game.body[0]==initial);
  game.state=SnakeGame::Playing;
  game.food=initial+1;
  game.step(zero);
  assert(game.body[0]==initial+1 && game.length==4 && game.score==1 && !game.contains(game.food,game.length));
  assert(!game.steer(SnakeGame::Left));
  assert(game.steer(SnakeGame::Up) && !game.steer(SnakeGame::Left));
  int previous=game.body[0]; game.step(zero);
  assert(game.body[0]==previous-SnakeGame::side && game.direction==SnakeGame::Up);
  game.state=SnakeGame::Paused; previous=game.body[0]; game.step(zero); assert(game.body[0]==previous);
  game.state=SnakeGame::Playing;
  for(int i=0;i<SnakeGame::side && game.state==SnakeGame::Playing;++i) game.step(zero);
  assert(game.state==SnakeGame::Lost);
  // Entering a moving tail cell is legal; striking another body segment is not.
  game.reset(zero); game.state=SnakeGame::Playing; game.length=4;
  game.body[0]=13; game.body[1]=14; game.body[2]=26; game.body[3]=25;
  game.direction=game.pending=SnakeGame::Down; game.food=0;
  game.step(zero); assert(game.state==SnakeGame::Playing && game.body[0]==25);
  game.reset(zero); game.state=SnakeGame::Playing; game.length=4;
  game.body[0]=13; game.body[1]=14; game.body[2]=26; game.body[3]=25;
  game.direction=game.pending=SnakeGame::Right; game.food=0;
  game.step(zero); assert(game.state==SnakeGame::Lost);
  // Last free cell produces a win rather than trying to select food from an empty pool.
  game.reset(zero); game.state=SnakeGame::Playing; game.length=SnakeGame::total-1;
  game.body[0]=0; int n=1;
  for(int i=2;i<SnakeGame::total;++i) game.body[n++]=i;
  game.direction=game.pending=SnakeGame::Right; game.food=1;
  game.step(zero); assert(game.state==SnakeGame::Won && game.length==SnakeGame::total && game.food==-1);
}
int main() { manifestTests(); mineTests(); snakeTests(); }
