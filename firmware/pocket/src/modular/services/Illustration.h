// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Library.h"

namespace pocket {
// Resolve standalone local JPEGs, using either the legacy image directory
// or the selected v1 document's adjacent image folder. Never allow traversal.
inline Text imagePath(const Text& row,const Text& document={}) {
  auto link=row.find("](");
  if(row.compare(0,2,"![") || link==Text::npos || row.back()!=')') return {};
  Text file=row.substr(link+2,row.size()-link-3);
  if(!safeRelative(file)) return {};
  auto dot=file.find_last_of('.');
  if(dot==Text::npos || (file.substr(dot)!=".jpg" && file.substr(dot)!=".jpeg")) return {};
  if(document.empty()) {
    if(file.compare(0,4,"img/") || !validId(file.substr(4,dot-4))) return {};
    return "/wiki/"+file;
  }
  if(document.compare(0,22,"/PrepperCache/content/") || !safeRelative(document.substr(14)) ||
     (file.compare(0,7,"images/") && file.compare(0,4,"img/"))) return {};
  return document.substr(0,document.find_last_of('/')+1)+file;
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
