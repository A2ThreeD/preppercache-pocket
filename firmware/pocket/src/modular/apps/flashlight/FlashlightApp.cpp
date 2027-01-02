// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../PocketApp.h"
#include "Flashlight.h"

namespace pocket {
class FlashlightApp final : public PocketApp {
  Flashlight light;
  void field(AppContext& c) {
    uint16_t color=light.mode()==Flashlight::Red?0xf800:light.lit()?TFT_WHITE:TFT_BLACK;
    c.board.canvas().fillRect(0,0,c.ui.layout.width,c.ui.layout.bottom(),color);
  }
public:
  void begin(AppContext& c,const AppLaunch&) override { light.enter(c.board,c.now); }
  void end(AppContext& c) override { light.exit(c.board,c.brightness,c.inverted); }
  bool keepAwake() const override { return true; }
  AppAction tick(AppContext& c) override {
    if(!light.update(c.now)) return AppAction::None;
    field(c);
    c.board.present(0,c.ui.layout.bottom());
    return AppAction::None;
  }
  void draw(AppContext& c) override {
    field(c);
    auto& gfx=c.board.canvas();
    auto& l=c.ui.layout;
    int y=l.bottom(),h=l.height-y,cell=l.width/4;
    gfx.fillRect(0,y,l.width,h,0x2188);
    const Glyph icons[]={I_WHITE,I_RED,I_SOS,I_HOME};
    for(int i=0;i<4;++i) {
      int cx=i*cell+cell/2;
      drawGlyph(gfx,icons[i],cx,y+(h-dockSize)/2-1);
      if(i==light.mode()) gfx.fillRoundRect(cx-9,y+h-5,18,3,1,0x67f3);
    }
  }
  AppAction tap(AppContext& c,int x,int y) override {
    if(y<c.ui.layout.bottom()) return AppAction::None;
    int mode=x*4/c.ui.layout.width;
    if(mode==3) return AppAction::Home;
    light.select(static_cast<Flashlight::Mode>(mode),c.now);
    return AppAction::Redraw;
  }
  AppAction key(AppContext&,char k) override { return k==keyEscape?AppAction::Back:AppAction::None; }
};
static FlashlightApp app;
static RegisterApp registration({"flashlight","Flashlight",0xf4c95d,20,&app,"flashlight"});
}
