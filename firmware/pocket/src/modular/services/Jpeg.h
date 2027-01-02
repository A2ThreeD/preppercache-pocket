// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Illustration.h"
#include <tjpgd.h>

namespace pocket {
// Stream MCU blocks directly into the display sprite. No full-size image buffer.
template<class File,class Canvas>
class Jpeg {
  File& file;
  Canvas& gfx;
  Box dest{};
  int width=0,height=0;
  static size_t input(JDEC* jd,uint8_t* out,size_t n) {
    auto& src=static_cast<Jpeg*>(jd->device)->file;
    if (out) return src.read(out,n);
    return src.seek(src.position()+n)?n:0;
  }
  static int output(JDEC* jd,void* pixels,JRECT* r) {
    auto& self=*static_cast<Jpeg*>(jd->device);
    const auto& dst=self.dest;
    const auto* block=static_cast<const uint16_t*>(pixels);
    // Native-size map tiles need no per-pixel coordinate division.
    if(dst.w==self.width && dst.h==self.height) {
      for(int y=r->top;y<=r->bottom;++y)
        for(int x=r->left;x<=r->right;++x)
          self.gfx.drawPixel(dst.x+x,dst.y+y,*block++);
      return 1;
    }
    // Round block boundaries up so adjacent blocks cover each pixel exactly once.
    int x0=(r->left*dst.w+self.width-1)/self.width;
    int y0=(r->top*dst.h+self.height-1)/self.height;
    int x1=((r->right+1)*dst.w+self.width-1)/self.width;
    int y1=((r->bottom+1)*dst.h+self.height-1)/self.height;
    for (int y=y0;y<y1;++y) {
      int row=(y*self.height/dst.h-r->top)*(r->right-r->left+1);
      for (int x=x0;x<x1;++x)
        self.gfx.drawPixel(dst.x+x,dst.y+y,block[row+x*self.width/dst.w-r->left]);
    }
    return 1;
  }
public:
  Jpeg(File& source,Canvas& canvas):file(source),gfx(canvas) {}
  bool render(Box area) {
    // The application loop owns the only decoder session.
    alignas(8) static uint8_t workspace[TJPGD_WORKSPACE_SIZE];
    JDEC jd{};
    if (jd_prepare(&jd,input,workspace,sizeof(workspace),this)!=JDR_OK ||
        !jd.width || !jd.height || jd.width>4096 || jd.height>4096) return false;
    dest=area.fit(jd.width,jd.height);
    if (!dest.w || !dest.h) return false;
    width=jd.width;
    height=jd.height;
    int scale=0;
    while (scale<3 && width/2>=dest.w && height/2>=dest.h) {
      width/=2;
      height/=2;
      ++scale;
    }
    return jd_decomp(&jd,output,scale)==JDR_OK;
  }
};
}
