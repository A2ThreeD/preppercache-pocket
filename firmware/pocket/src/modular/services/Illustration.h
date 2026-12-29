// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Library.h"

namespace pocket {
// Only standalone local JPEG references from the wiki image directory.
inline Text imagePath(const Text& row) {
  auto link=row.find("](img/");
  if (row.compare(0,2,"![") || link==Text::npos || row.back()!=')') return {};
  Text file=row.substr(link+6,row.size()-link-7);
  auto dot=file.find('.');
  if (dot==Text::npos || !validId(file.substr(0,dot))) return {};
  Text ext=file.substr(dot);
  if (ext!=".jpg" && ext!=".jpeg") return {};
  return "/wiki/img/"+file;
}

struct Box {
  int x,y,w,h;
  bool contains(int px,int py) const {
    return px>=x && px<x+w && py>=y && py<y+h;
  }
  Box fit(int width,int height) const {
    int dw=w,dh=h;
    if (width*h>height*w) dh=(height*w+width/2)/width;
    else dw=(width*h+height/2)/height;
    return {x+(w-dw)/2,y+(h-dh)/2,dw,dh};
  }
};
}
