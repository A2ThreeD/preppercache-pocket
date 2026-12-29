// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/core/MeshEditor.h"
#include "../src/modular/core/QuickMessages.h"
#include "../src/modular/services/MeshPreferences.h"
#include <cassert>

using namespace pocket;

struct Store {
  Text name;
  bool enabled=false,writable=true;
  size_t getString(const char* key,char* out,size_t len) {
    assert(!strcmp(key,"meshName"));
    if (name.size()>=len) return 0;
    memcpy(out,name.c_str(),name.size()+1);
    return name.size()+1;
  }
  size_t putString(const char* key,const char* value) {
    assert(!strcmp(key,"meshName"));
    if (!writable) return 0;
    name=value;
    return name.size();
  }
  bool getBool(const char* key,bool fallback) {
    assert(!strcmp(key,"meshOn") && !fallback);
    return enabled;
  }
  bool putBool(const char* key,bool value) {
    assert(!strcmp(key,"meshOn"));
    if (writable) enabled=value;
    return writable;
  }
};
struct Radio {
  Text name="PC-010203";
  bool active=false,sharing=false,working=true;
  bool on() const { return active; }
  void rename(const char* value) { name=value; }
  bool start(bool hotspot) {
    sharing=hotspot;
    active=working;
    return active;
  }
  void stop(bool hotspot) { sharing=hotspot; active=false; }
};

int main() {
  const char* expected[]={"I'm OK.","Are you OK?","Need help.","Where are you?","On my way.","Message received."};
  assert(quickMessageCount==16);
  for (size_t i=0;i<quickMessageCount;i++) {
    assert(strlen(quickMessages[i])<sizeof(Frame::text));
    assert(validFrame(packet(0,unsigned(i+1),"Pocket",quickMessages[i])));
    if (i<6) assert(!strcmp(quickMessages[i],expected[i]));
  }
  Store store;
  Radio first;
  assert(restoreMesh(store,first) && !first.on() && first.name=="PC-010203");
  assert(!saveMeshName(store,first,"   "));
  assert(!saveMeshName(store,first,"TooLongName1"));
  assert(saveMeshName(store,first,"Pocket West"));
  assert(!toggleMesh(store,first,true) && first.sharing && first.on());
  Radio second;
  assert(restoreMesh(store,second) && second.on() && second.name=="Pocket West");
  assert(saveMeshName(store,second,"Camp") && second.on());
  assert(!toggleMesh(store,second,true) && !second.on() && second.sharing);
  Radio third;
  assert(restoreMesh(store,third) && !third.on() && third.name=="Camp");
  third.working=false;
  assert(toggleMesh(store,third,false) && !store.enabled);
  third.working=true;
  store.writable=false;
  assert(toggleMesh(store,third,true) && !third.on() && third.sharing);
  assert(!saveMeshName(store,third,"Other") && third.name=="Camp");
  for (Layout l:{Layout{240,320},Layout{320,480}}) {
    for (int i=0;i<l.chatRows();i++) assert(l.chatAt(l.top()+i*l.chatHeight()+5)==i);
    assert(l.chatAt(l.bottom()-15)==-1);
    MeshEditor e;
    auto key=[&](int row,int column) {
      int n=row==3?4:strlen(e.row(row));
      e.tap(l,l.width*(2*column+1)/(2*n),l.keyboardTop()+l.keyHeight()*row+10);
    };
    e.begin(false,"");
    key(3,1); key(0,0); key(3,1); key(1,0); key(3,2); key(3,0); key(0,9);
    assert(e.value()=="Qa 0");
    key(3,3);
    assert(e.trimmed()=="Qa");
    e.begin(true,"Camp");
    key(3,3);
    assert(e.value()=="Cam");
    for(int i=0;i<20;++i) key(0,2);
    assert(e.value().size()==11);
    e.begin(false,"");
    assert(e.value()=="Qa ");
    for(int i=0;i<80;++i) key(0,0);
    assert(e.value().size()==63);
    assert(validFrame(packet(0,1,"Pocket",e.value().c_str())));
    e.tap(l,10,l.bottom());
    assert(e.value().size()==63);
  }
}
