// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// Packet format compatible with Crisis Codex, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

namespace pocket {
// Both ESP32 targets use little-endian 32-bit IDs.
struct Frame {
  uint8_t magic, version, hops, kind;
  uint32_t id;
  char name[12], text[64];
};
static_assert(sizeof(Frame)==84,"Pocket wire format");
inline Frame packet(uint8_t kind,uint32_t id,const char* name,const char* text="") {
  Frame f{};
  f.magic=0x53;
  f.kind=kind;
  f.version=kind==2?2:1;
  f.hops=kind==1?1:4;
  f.id=id;
  snprintf(f.name,sizeof(f.name),"%s",name);
  snprintf(f.text,sizeof(f.text),"%s",text);
  return f;
}
inline bool printable(const char* s,size_t n) {
  bool visible=false;
  for (size_t i=0;i<n;i++) {
    if (!s[i]) return visible;
    if (s[i]<32 || s[i]>126) return false;
    if (s[i]!=' ') visible=true;
  }
  return false;
}
inline bool validFrame(const Frame& f) {
  if (f.magic!=0x53 || !f.hops || f.hops>4 || !printable(f.name,sizeof(f.name))) return false;
  if (f.version==2) return f.kind==2 && !f.text[0];
  if (f.version!=1) return false;
  if (f.kind==1) return f.hops==1; // Ignore optional location data.
  return f.kind==0 && printable(f.text,sizeof(f.text));
}
inline bool prepareRelay(Frame& f) {
  if (!validFrame(f) || f.hops<=1 || f.kind==1) return false;
  --f.hops;
  return true;
}
struct MeshState {
  struct Peer { uint8_t mac[6]; char name[12]; uint32_t heard; };
  struct Message { Frame frame; bool mine,failed; char ack[12]; };
  struct Key { uint32_t id; uint8_t kind; char name[12]; };
  Peer nearby[12]{};
  Message history[16]{};
  Key seen[64]{};
  int peers=0, messages=0, cursor=0;
  bool unread=false;
  uint32_t revision=0;

  void expire(uint32_t now) {
    for (int i=peers-1;i>=0;i--)
      if (now-nearby[i].heard>=120000u) nearby[i]=nearby[--peers];
  }
  bool remember(const Frame& f) {
    for (auto& k:seen)
      if (k.id==f.id && k.kind==f.kind && !strcmp(k.name,f.name)) return false;
    Key& k=seen[cursor++%64];
    cursor%=64;
    k.id=f.id;
    k.kind=f.kind;
    memcpy(k.name,f.name,sizeof(k.name));
    return true;
  }
  void log(const Frame& f,bool mine) {
    if (messages<16) ++messages;
    memmove(history+1,history,sizeof(Message)*(messages-1));
    history[0]={f,mine,false,{}};
    ++revision;
    if (!mine) unread=true;
  }
  // Only new messages and receipts are eligible for forwarding.
  bool receive(const Frame& f,const uint8_t* mac,uint32_t now) {
    if (!validFrame(f)) return false;
    if (f.kind==1) {
      expire(now);
      int i=0;
      while (i<peers && memcmp(nearby[i].mac,mac,6)) ++i;
      if (i==peers) {
        if (peers==12) return false;
        ++peers;
      }
      memcpy(nearby[i].mac,mac,6);
      memcpy(nearby[i].name,f.name,12);
      nearby[i].heard=now;
      return false;
    }
    if (!remember(f)) return false;
    if (!f.kind) log(f,false);
    else for (int i=0;i<messages;i++) {
      auto& m=history[i];
      if (m.mine && m.frame.id==f.id && !m.ack[0]) {
        ++revision;
        memcpy(m.ack,f.name,sizeof(m.ack));
        break;
      }
    }
    return true;
  }
};
}
