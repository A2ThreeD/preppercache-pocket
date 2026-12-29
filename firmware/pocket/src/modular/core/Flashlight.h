// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

namespace pocket {
class Flashlight {
public:
  enum Mode { White, Red, SOS };
  static constexpr uint32_t unitMs=220;

  template<class Board>
  void enter(Board& board,uint32_t now) {
    board.invert(false);
    board.brightness(255);
    select(White,now);
  }
  template<class Board>
  void exit(Board& board,uint8_t level,bool inverted) {
    board.brightness(level);
    board.invert(inverted);
  }
  Mode mode() const { return selected; }
  bool lit() const { return illuminated; }

  void select(Mode mode,uint32_t now) {
    selected=mode;
    start=now;
    illuminated=true;
  }
  // Only repaint transitions. Keep the display backlight at full power throughout.
  bool update(uint32_t now) {
    if (selected!=SOS) return false;
    // Three dots, three dashes, three dots. Gaps are 1, 3 and 7 units.
    static constexpr char pattern[]="10101" "000" "11101110111" "000" "10101" "0000000";
    constexpr uint32_t period=(sizeof(pattern)-1)*unitMs;
    uint32_t elapsed=now-start;
    if (elapsed>=period) {
      start+=elapsed-elapsed%period;
      elapsed%=period;
    }
    bool next=pattern[elapsed/unitMs]=='1';
    if (illuminated==next) return false;
    illuminated=next;
    return true;
  }
private:
  Mode selected=White;
  bool illuminated=true;
  uint32_t start=0;
};
}
