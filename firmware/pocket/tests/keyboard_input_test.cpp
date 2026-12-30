// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/core/MeshEditor.h"
#include <cassert>
using namespace pocket;
int main() {
  KeyboardInput keys;
  MeshEditor edit;
  edit.begin(false,"");
  Text emitted;
  auto emit=[&](char c) { emitted+=c; edit.key(c); };
  auto report=[&](uint8_t mod,uint8_t k,uint8_t k2=0) {
    uint8_t r[8]={mod,0,k,k2};
    keys.report(r,sizeof(r),emit);
  };
  auto press=[&](uint8_t mod,uint8_t k) { report(mod,k); report(0,0); };
  report(2,4); report(2,4); report(0,0); // held A only once
  press(0,5); press(2,30); press(0,44); press(0,49);
  press(2,52); press(2,53); press(0,42);
  assert(edit.value()=="Ab! \\\"");
  press(0,57); press(0,6); press(2,7);
  assert(edit.value()=="Ab! \\\"Cd");
  press(1,4); // Ctrl+A is not literal input
  report(0,8,8); report(0,0); // duplicate usage is emitted once
  assert(edit.value()=="Ab! \\\"CdE");
  press(0,40); press(0,41);
  assert(emitted[emitted.size()-2]==keyEnter && emitted.back()==keyEscape);
  keys.reset();
  press(0,9); assert(edit.value().back()=='f');
  edit.begin(true,"");
  for(int i=0;i<30;++i) press(0,4);
  assert(edit.value().size()==11);
  edit.beginWaypoint("CMP-");
  for(int i=0;i<30;++i) press(0,5);
  assert(edit.value().size()==15);
  edit.begin(false,"");
  edit.draft.clear();
  for(int i=0;i<100;++i) press(0,6);
  assert(edit.value().size()==63);
  uint8_t invalid[7]={0,0,4};
  keys.report(invalid,sizeof(invalid),emit);
  assert(edit.value().size()==63);
  edit.key(keyBackspace); assert(edit.value().size()==62);
  uint8_t rollover[8]={0,0,1,5};
  keys.report(rollover,sizeof(rollover),emit);
  assert(edit.value().size()==62);
}
