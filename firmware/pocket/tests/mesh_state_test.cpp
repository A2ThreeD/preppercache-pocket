// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/MeshState.h"
#include <cassert>
#include <initializer_list>
using namespace pocket;

int main() {
  MeshState sender,relay,receiver;
  uint8_t a[6]={1},b[6]={2};
  Frame hello=packet(1,7,"Pocket");
  assert(!receiver.receive(hello,a,0));
  assert(!receiver.receive(hello,a,15000));
  assert(!receiver.receive(hello,b,20000));
  assert(receiver.peers==2 && receiver.messages==0);
  receiver.expire(135000);
  assert(receiver.peers==1 && receiver.nearby[0].mac[0]==2);
  receiver.expire(140000);
  assert(receiver.peers==0);
  receiver.receive(hello,a,UINT32_MAX-1000);
  receiver.expire(2000);
  assert(receiver.peers==1);
  receiver.expire(120000);
  assert(receiver.peers==0);

  Frame chat=packet(0,0x12345678,"PC-010203","On my way");
  const uint8_t prefix[]={0x53,1,4,0,0x78,0x56,0x34,0x12};
  assert(!memcmp(&chat,prefix,sizeof(prefix)));
  assert(sender.remember(chat));
  sender.log(chat,true);
  assert(relay.receive(chat,a,100));
  assert(!relay.receive(chat,a,101));
  assert(prepareRelay(chat) && chat.hops==3);
  assert(!sender.receive(chat,b,120));
  assert(receiver.receive(chat,b,120));
  assert(receiver.messages==1 && receiver.unread && !receiver.peers);
  assert(!strcmp(receiver.history[0].frame.text,"On my way"));
  Frame ack=packet(2,chat.id,"PC-040506");
  assert(relay.receive(ack,b,150));
  assert(prepareRelay(ack));
  assert(sender.receive(ack,b,170));
  assert(!sender.receive(ack,b,171));
  assert(sender.messages==1 && !sender.unread);
  assert(!strcmp(sender.history[0].ack,"PC-040506"));
  chat.hops=1;
  assert(!prepareRelay(chat));
  assert(!prepareRelay(hello));
  for (auto hops:{0,5,255}) {
    chat.hops=hops;
    assert(!validFrame(chat) && !prepareRelay(chat));
  }
  assert(!validFrame(packet(1,42,"   ")));
  assert(!validFrame(packet(0,42,"pc","")));
  assert(!validFrame(packet(0,42,"pc","line\nbreak")));
  assert(!validFrame(packet(2,42,"pc","unexpected")));
  assert(!validFrame(packet(3,42,"pc")));
  memset(hello.name,'x',12);
  assert(!validFrame(hello));
  for (unsigned i=0;i<100;i++) {
    a[0]=i;
    receiver.receive(packet(1,i,"Pocket"),a,1000);
    assert(receiver.receive(packet(0,i,"Pocket","Testing"),a,1000));
  }
  assert(receiver.peers==12 && receiver.messages==16 && receiver.history[15].frame.id==84);
}
