// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace pocket {
// Standard 8-byte HID keyboard input report (modifier, reserved, six keys).
// Text fields use printable US ASCII, just like the touchscreen editor.
constexpr char keyEnter='\r', keyBackspace='\b', keyEscape=27;
constexpr char keyLeft=1, keyRight=2, keyUp=3, keyDown=4, keyHome=5, keyEnd=6, keyDelete=7, keyPageUp=11, keyPageDown=12;
class KeyboardInput {
  uint8_t previous[6]{};
  bool caps=false;
  char translate(uint8_t key,bool shift) const {
    if (key>=4 && key<=29) return char((shift!=caps?'A':'a')+key-4);
    if (key>=30 && key<=39) return (shift?"!@#$%^&*()":"1234567890")[key-30];
    if (key==40 || key==88) return keyEnter;
    if (key==41) return keyEscape;
    if (key==42) return keyBackspace;
    if (key>=74 && key<=82) {
      static constexpr char navigation[]={keyHome,keyPageUp,keyDelete,keyEnd,keyPageDown,keyRight,keyLeft,keyDown,keyUp};
      return navigation[key-74];
    }
    if (key==44) return ' ';
    if (key>=45 && key<=56 && key!=50)
      return (shift?"_+{}|~:\"~<>?":"-=[]\\#;'\x60,./")[key-45];
    if (key>=89 && key<=97) return char('1'+key-89);
    if (key==98) return '0';
    if (key==99) return '.';
    return 0;
  }
public:
  void reset() { memset(previous,0,sizeof(previous)); caps=false; }
  template<class Emit> void report(const uint8_t* data,size_t length,Emit emit) {
    if (!data || length!=8) return;
    for (size_t i=2;i<8;++i) if (data[i]>=1 && data[i]<=3) return; // rollover/error
    bool shift=data[0]&0x22, shortcut=data[0]&0xdd;
    for (size_t i=2;i<8;++i) {
      uint8_t key=data[i];
      if (!key || memchr(previous,key,sizeof(previous)) || memchr(data+2,key,i-2)) continue;
      if (shortcut) continue; // do not interpret Ctrl/Alt/GUI combinations as text
      if (key==57) caps=!caps;
      else if (char c=translate(key,shift)) emit(c);
    }
    memcpy(previous,data+2,sizeof(previous));
  }
};
}
