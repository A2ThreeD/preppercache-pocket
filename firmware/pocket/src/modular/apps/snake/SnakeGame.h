// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

namespace pocket {
class SnakeGame {
public:
  enum Direction { Up, Right, Down, Left };
  enum State { Ready, Playing, Paused, Lost, Won };
  static constexpr int side=12,total=side*side;
  int body[total]{},length=3,food=-1,score=0;
  Direction direction=Right,pending=Right;
  State state=Ready;
  bool turning=false;
  template<class Random> void reset(Random random) {
    length=3; score=0; direction=pending=Right; turning=false; state=Ready;
    body[0]=6*side+5; body[1]=6*side+4; body[2]=6*side+3;
    placeFood(random);
  }
  bool contains(int cell,int count) const {
    for(int i=0;i<count;++i) if(body[i]==cell) return true;
    return false;
  }
  bool steer(Direction d) {
    if(state!=Playing || turning || (int(d)+2)%4==int(direction) || d==direction) return false;
    pending=d; turning=true; return true;
  }
  template<class Random> void step(Random random) {
    if(state!=Playing) return;
    direction=pending; turning=false;
    int x=body[0]%side,y=body[0]/side;
    switch(direction) {case Up: --y; break; case Right: ++x; break; case Down: ++y; break; case Left: --x; break;}
    if(x<0 || x>=side || y<0 || y>=side) {state=Lost; return;}
    int next=y*side+x; bool grow=next==food;
    if(contains(next,length-(grow?0:1))) {state=Lost; return;}
    int tail=grow?length:length-1;
    for(int i=tail;i>0;--i) body[i]=body[i-1];
    body[0]=next;
    if(grow) {
      ++length; ++score;
      if(length==total) {state=Won; food=-1;}
      else placeFood(random);
    }
  }
private:
  template<class Random> void placeFood(Random random) {
    unsigned chosen=random(uint32_t(total-length))%uint32_t(total-length);
    for(int i=0;i<total;++i) if(!contains(i,length)) {
      if(!chosen--) {food=i; return;}
    }
  }
};
}
