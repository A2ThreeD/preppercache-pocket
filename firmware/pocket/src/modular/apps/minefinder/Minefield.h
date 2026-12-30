// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <string.h>

namespace pocket {
class Minefield {
public:
  enum State { Ready, Playing, Won, Lost };
  enum Cell : uint8_t { Mine=1, Open=2, Flag=4 };
  static constexpr int maximum=100;
  int side=8,mines=8,flags=0,opened=0,exploded=-1;
  State state=Ready;
  uint8_t cells[maximum]{};
  void reset(int size,int count) {
    side=size<4?4:size>10?10:size;
    mines=count<1?1:count>side*side-9?side*side-9:count;
    flags=opened=0; exploded=-1; state=Ready; memset(cells,0,sizeof(cells));
  }
  int total() const { return side*side; }
  template<class Visit> void neighbors(int index,Visit visit) const {
    int x=index%side,y=index/side;
    for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx) {
      int nx=x+dx,ny=y+dy;
      if((dx||dy) && nx>=0 && nx<side && ny>=0 && ny<side) visit(ny*side+nx);
    }
  }
  int adjacent(int index) const {
    int n=0; neighbors(index,[&](int i){if(cells[i]&Mine) ++n;}); return n;
  }
  int nearbyFlags(int index) const {
    int n=0; neighbors(index,[&](int i){if(cells[i]&Flag) ++n;}); return n;
  }
  bool flag(int index) {
    if(index<0 || index>=total() || state==Won || state==Lost || cells[index]&Open) return false;
    if(cells[index]&Flag) { cells[index]&=~Flag; --flags; }
    else { cells[index]|=Flag; ++flags; }
    return true;
  }
  template<class Random> bool reveal(int index,Random random) {
    if(index<0 || index>=total() || state==Won || state==Lost || cells[index]&Flag) return false;
    if(state==Ready) {
      // Exclude first cell and its neighbors, then shuffle the remaining pool.
      bool safe[maximum]{}; safe[index]=true;
      neighbors(index,[&](int i){safe[i]=true;});
      int pool[maximum], n=0;
      for(int i=0;i<total();++i) if(!safe[i]) pool[n++]=i;
      for(int i=0;i<mines;++i) {
        int pick=i+random(uint32_t(n-i))%uint32_t(n-i);
        int item=pool[pick]; pool[pick]=pool[i]; pool[i]=item; cells[item]|=Mine;
      }
      state=Playing;
    }
    if(cells[index]&Open) {
      int n=adjacent(index);
      if(!n || nearbyFlags(index)!=n) return false;
      neighbors(index,[&](int i){if(state==Playing && !(cells[i]&(Open|Flag))) expand(i);});
    } else expand(index);
    if(state==Playing && opened==total()-mines) state=Won;
    return true;
  }
private:
  void expand(int start) {
    if(cells[start]&Mine) { exploded=start; state=Lost; return; }
    // Iterative flood fill; mark when queued, so capacity never exceeds total.
    uint8_t queue[maximum]; int head=0,tail=0;
    auto add=[&](int i) {
      if(cells[i]&(Mine|Flag|Open)) return;
      cells[i]|=Open; ++opened; queue[tail++]=uint8_t(i);
    };
    add(start);
    while(head<tail) {
      int i=queue[head++];
      if(!adjacent(i)) neighbors(i,add);
    }
  }
};
}
