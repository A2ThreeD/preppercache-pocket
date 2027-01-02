// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../services/Library.h"
#include <stdint.h>

namespace pocket {
enum class AppIcon { Initial, Notes, Flashlight, MineFinder, Snake };

inline AppIcon appIcon(const Text& id) {
  if(id=="notes") return AppIcon::Notes;
  if(id=="flashlight") return AppIcon::Flashlight;
  if(id=="mine-finder") return AppIcon::MineFinder;
  if(id=="snake") return AppIcon::Snake;
  return AppIcon::Initial;
}

inline char appInitial(const Text& name) {
  for(char c:name) {
    if(c>='a' && c<='z') return char(c-'a'+'A');
    if(c>='A' && c<='Z') return c;
  }
  for(char c:name) if(c>='0' && c<='9') return c;
  return '?';
}

// Preserve each app's accent while maintaining a readable foreground.
inline uint16_t appIconInk(unsigned rgb) {
  unsigned luminance=(299*((rgb>>16)&255)+587*((rgb>>8)&255)+114*(rgb&255))/1000;
  return luminance>=145?0x10e4:0xffff;
}
}
