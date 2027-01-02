// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "PocketApp.h"
#include <SD_MMC.h>

namespace pocket {
struct AppEntry {
  AppLaunch launch;
  unsigned color;
  PocketApp* app; // nullptr is the built-in Notes navigation shortcut.
};
class AppCatalog {
public:
  std::vector<AppEntry> entries;
  void refresh(bool cardMounted) {
    entries.clear();
    entries.push_back({{"notes","Notes","notes","","notes"},0x38b6ff,nullptr});
    auto providers=AppRegistry::instance().all();
    std::sort(providers.begin(),providers.end(),[](const AppProvider& a,const AppProvider& b){
      return a.order==b.order?strcmp(a.id,b.id)<0:a.order<b.order;
    });
    for(auto& p:providers) entries.push_back({{p.id,p.name,p.id,"",p.icon?p.icon:""},p.color,p.app});
    if(!cardMounted) return;
    fs::File dir=SD_MMC.open("/apps");
    if(!dir || !dir.isDirectory()) return;
    std::vector<AppEntry> packages;
    unsigned inspected=0;
    while(fs::File folder=dir.openNextFile()) {
      if(++inspected>128 || packages.size()>=24) break;
      if(!folder.isDirectory()) continue;
      Text id=folder.name();
      size_t slash=id.find_last_of('/');
      if(slash!=Text::npos) id.erase(0,slash+1);
      if(!appId(id)) continue;
      bool duplicate=false;
      for(auto& e:entries) if(e.launch.id==id) duplicate=true;
      for(auto& e:packages) if(e.launch.id==id) duplicate=true;
      if(duplicate) continue;
      fs::File f=SD_MMC.open(("/apps/"+id+"/manifest.ini").c_str(),FILE_READ);
      if(!f || f.isDirectory() || !f.size() || f.size()>1024) continue;
      Text data; data.resize(f.size());
      if(f.read(reinterpret_cast<uint8_t*>(&data[0]),data.size())!=data.size()) continue;
      AppLaunch launch;
      if(!parseAppManifest(id,data,launch)) continue;
      const auto* p=AppRegistry::instance().find(launch.engine);
      if(!p || !p->app->accepts(launch)) continue;
      packages.push_back({std::move(launch),p->color,p->app});
    }
    std::sort(packages.begin(),packages.end(),[](const AppEntry& a,const AppEntry& b){return a.launch.name==b.launch.name?a.launch.id<b.launch.id:a.launch.name<b.launch.name;});
    entries.insert(entries.end(),packages.begin(),packages.end());
  }
};
}
