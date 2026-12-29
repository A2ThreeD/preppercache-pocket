// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/core/Navigation.h"
#include "../src/modular/ui/Layout.h"
#include <cassert>
#include <initializer_list>

using namespace pocket;
int main() {
  ScrollGesture g;
  g.begin(80,120,0);
  assert(!g.move(86,114,5) && g.tap());
  assert(!g.move(100,100,10) && !g.tap());
  assert(!g.release(20,true,240) && !g.moving());
  g.begin(100,100,20);
  assert(g.move(98,80,40)==20 && g.move(10,91,60)==-11);
  assert(g.move(100,100,70)==-9 && !g.tap());
  assert(!g.release(160,true,240) && !g.moving());
  g.begin(100,100,180);
  g.move(100,60,200);
  g.release(201,false,240);
  assert(!g.moving());
  for (Layout l:{Layout{240,320},Layout{320,480}}) {
    for (int dir : {-1,1}) {
      g.begin(120,150,0);
      assert(!g.move(120-dir*80,149,50));
      assert(!g.move(120-dir*80,60,80));
      assert(g.release(90,true,l.width)==dir && !g.moving() && !g.tap());
      g.begin(120,150,100);
      g.move(120,150-dir*40,120);
      assert(!g.release(125,true,l.width));
      int total=0;
      for (int t=141;t<1200;t+=16) {
        int delta=g.coast(t);
        assert(delta*dir>=0);
        total+=delta*dir;
      }
      assert(total>0 && total<500 && !g.moving());
    }
    g.begin(30,160,100);
    g.move(30,100,140);
    g.release(150,true,l.width);
    assert(g.moving());
    g.begin(30,160,175);
    assert(!g.moving() && !g.tap());
    for (ScrollRange r: {ScrollRange{16,l.rows(),l.rowHeight()},
                         ScrollRange{16,l.chatRows(),l.chatHeight()},
                         ScrollRange{2048,l.textRows(2),l.lineHeight(2)}}) {
      Navigation nav;
      assert(!nav.scroll(-1,r));
      assert(nav.scroll(15,r));
      nav.enter(Screen::Touch);
      nav.back();
      assert(nav.pixels(r)==15 && r.indexAt(15,r.step-15)==1);
      assert(r.indexAt(15,r.span()-1)==r.rows && r.indexAt(15,r.span())==-1);
      int pages=(r.count+r.rows-1)/r.rows;
      assert(nav.turn(1,pages) && nav.pixels(r)==r.span());
      assert(nav.scroll(100000,r) && nav.pixels(r)==r.limit());
      assert(nav.current().page==pages-1 && !nav.scroll(1,r));
      assert(nav.scroll(-1,r) && nav.pixels(r)==r.limit()-1);
      nav.home();
      assert(nav.pixels(r)==0);
    }
    ScrollRange shortList{l.rows()+1,l.rows(),l.rowHeight()};
    Navigation nav;
    assert(nav.turn(1,2) && nav.pixels(shortList)==l.rowHeight());
    assert(nav.scroll(-1,shortList) && nav.current().page==0);
  }
}
