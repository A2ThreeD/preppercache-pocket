// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include "Scroll.h"

namespace pocket {
enum class Screen { Home, Triage, Picture, Articles, Books, Parts, Reader, Settings, Reboot, Profiles, Touch, Keyboard, KeyboardPair, Power, About, Credits, WebsiteQR, Wifi, JoinQR, ReadQR, Light, Error, Radio, Nearby, Quick, QuickConfirm, LocationConfirm, EditorDiscard, RadioStatus, GpsHardware, TouchSleepConfirm, Map, GpsInfo, MapSettings, MapOptions, Waypoints, Waypoint, WaypointNames, WaypointRename, Inbox, Message, Compose, Rename, Apps, Notes, Note, NoteEdit, NoteRename, NoteDelete, NoteDiscard, App, Search, SearchResults };
struct View {
  Screen screen;
  int page;
  int question;
  int offset;
};
class Navigation {
  View history[8] = {{Screen::Home, 0, 0, 0}};
  unsigned depth = 0;
public:
  View current() const { return history[depth]; }
  void home() { depth = 0; firstPage(); }
  void enter(Screen screen,int question=0) {
    if (depth + 1 < 8) history[++depth] = {screen, 0, question, 0};
  }
  void clamp(int pages) { if (current().page>=pages) { history[depth].page=pages-1; history[depth].offset=0; } }
  void firstPage() { history[depth].page=history[depth].offset=0; }
  int pixels(ScrollRange range) const {
    return range.clamp(current().page*range.span()+current().offset);
  }
  bool scroll(int delta,ScrollRange range) {
    int old=pixels(range), next=range.clamp(old+delta);
    if (next==old) return false;
    auto& view=history[depth];
    view.page=range.pageAt(next);
    view.offset=next-view.page*range.span();
    return true;
  }
  void back() { if (depth) --depth; }
  bool turn(int delta, int pages) {
    int target = current().page + delta;
    if (target < 0 || target >= pages || !delta) return false;
    history[depth].offset=0;
    history[depth].page = target;
    return true;
  }
};

// Consume the whole waking gesture, even if the finger moves before release.
class Idle {
  uint32_t last = 0, blankSince = 0;
  bool blank = false, suppress = false;
public:
  bool asleep() const { return blank; }
  uint32_t elapsed(uint32_t now) const { return now-last; }
  uint32_t blankMs(uint32_t now) const { return blank ? now-blankSince : 0; }
  void reset(uint32_t now) { last=now; blank=false; suppress=false; }
  void wake(uint32_t now) { reset(now); suppress=true; }
  bool update(uint32_t now, bool touching, bool keepOn, uint32_t timeout=120000u) {
    if (touching || keepOn) {
      last = now;
      if (blank) suppress = true;
      blank = false;
    } else if (!blank && timeout && now - last >= timeout) {
      blank = true; blankSince=now;
    }
    if (!touching) suppress = false;
    return !blank && !suppress;
  }
};
}
