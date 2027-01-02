// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "../ui/Display.h"
#include "AppManifest.h"

namespace pocket {
enum class AppAction { None, Redraw, Back, Home };
// All callbacks run on the main UI loop. The host retains radio, sleep,
// touch-wake and display presentation ownership.
struct AppContext {
  Display& ui;
  Board& board;
  uint8_t brightness;
  bool inverted;
  int battery;
  bool showBattery;
  uint32_t now;
};
class PocketApp {
public:
  virtual ~PocketApp()=default;
  virtual void begin(AppContext&,const AppLaunch&)=0;
  virtual void draw(AppContext&)=0;
  virtual AppAction tap(AppContext&,int,int)=0;
  virtual AppAction key(AppContext&,char) { return AppAction::None; }
  virtual AppAction tick(AppContext&) { return AppAction::None; }
  virtual void visibility(AppContext&,bool) {}
  virtual void end(AppContext&) {}
  virtual bool keepAwake() const { return false; }
  virtual bool preventDeepSleep() const { return false; }
  // SD packages are data; engines explicitly validate their own options.
  virtual bool accepts(const AppLaunch&) const { return false; }
};
struct AppProvider {
  const char* id;
  const char* name;
  unsigned color;
  unsigned order;
  PocketApp* app;
  const char* icon; // Optional named launcher glyph; nullptr uses the title initial.
};
class AppRegistry {
  std::vector<AppProvider> providers;
public:
  static AppRegistry& instance() { static AppRegistry registry; return registry; }
  bool add(AppProvider provider) {
    if(!provider.app || !appId(provider.id) || !appPrintable(provider.name,36) ||
       !strcmp(provider.id,"notes") || providers.size()>=24 || find(provider.id)) return false;
    providers.push_back(provider); return true;
  }
  const AppProvider* find(const Text& id) const {
    for(auto& p:providers) if(id==p.id) return &p;
    return nullptr;
  }
  const std::vector<AppProvider>& all() const { return providers; }
};
struct RegisterApp {
  explicit RegisterApp(AppProvider provider) { AppRegistry::instance().add(provider); }
};
}
