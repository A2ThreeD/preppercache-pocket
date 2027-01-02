// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Geo.h"
#include "VectorMap.h"
#include "VectorStorage.h"
#include "VectorStyle.h"
#include <Preferences.h>

namespace pocket {
class MapData {
public:
  MapView view;
  Text root;
  bool topo=false,follow=false,metric=true,vector=false,preferVector=true;
  bool showZoom=true,showCoordinates=true,showGps=true,showBattery=true,showScale=true;
  bool immersive=true,landscape=false;
  int vectorMode=VTopo,vectorWidth=vectorDefaultThickness;
  VectorManifest vectorManifest;
  VectorPackStatus vectorStatus=VectorPackStatus::NoCard;
  // Probe even when raster is selected, so the setup screen explains why a
  // vector source is unavailable instead of silently skipping it.
  bool probeVector() {
    vectorManifest={};
    constexpr const char* path="/maps/vector/manifest.txt";
    if(!SD_MMC.exists(path)) {
      vectorStatus=(SD_MMC.exists("/maps/maps/vector/manifest.txt") ||
                    SD_MMC.exists("/PrepperCache/maps/vector/manifest.txt") ||
                    SD_MMC.exists("/vector/manifest.txt") ||
                    SD_MMC.exists("/PrepperCache-Vector/maps/vector/manifest.txt"))
        ?VectorPackStatus::Misplaced:VectorPackStatus::Missing;
      return false;
    }
    Text manifest;
    if(!readFile(path,manifest)) {vectorStatus=VectorPackStatus::Unreadable;return false;}
    if(!vectorManifest.load(manifest.c_str())) {vectorStatus=VectorPackStatus::Invalid;return false;}
    if(vectorManifest.version==3) {
      for(int z=vectorManifest.view.minZoom;z<=vectorManifest.sourceMax;++z) {
        VectorArchiveFile archive;
        ArchiveCell cell;
        if(archive.find(z,0,0,cell)==ArchiveResult::Invalid) {vectorStatus=VectorPackStatus::Invalid;return false;}
      }
    }
    vectorStatus=vectorManifest.version==3?VectorPackStatus::Ready3:
      vectorManifest.version==2?VectorPackStatus::Ready2:VectorPackStatus::Ready1;
    return true;
  }
  int tileZoom() const { return vector?vectorManifest.sourceZoom(view.zoom):view.zoom; }
  struct SavedWaypoint { Coordinate point; uint32_t used=0; };
  SavedWaypoint waypoints[8]{};
  char names[8][16]{};
  int target=-1;
  const char* name(int index) const { return names[index][0]?names[index]:""; }
  bool load(bool terrain,Preferences& prefs,bool writable) {
    topo=terrain;
    vector=false;
    const bool vectorAvailable=probeVector();
    if(preferVector && vectorAvailable) {
      vector=true;root="/maps/vector";view=vectorManifest.view;
      if(writable) {
        vectorMode=int(bound(prefs.getUChar("vectorMode",VTopo),VStreet,VOutdoor));
        Coordinate saved{prefs.getDouble("vectorLat",view.center.lat),prefs.getDouble("vectorLon",view.center.lon)};
        if(saved.valid() && fabs(saved.lat)<=85.05112878) view.center=saved;
        view.zoom=int(bound(prefs.getUChar("vectorZoom",view.zoom),view.minZoom,view.maxZoom));
      }
      return true;
    }
    root=topo?"/maps/topo":"/maps/street";
    Text metadata;
    view=MapView{};
    if (!readFile(root+"/center.txt",metadata) && !topo) {
      root="/maps";
      readFile(root+"/center.txt",metadata);
    }
    if (!view.load(metadata.c_str())) return false;
    if (writable) {
      double lat=prefs.getDouble(topo?"topoLat":"streetLat",view.center.lat);
      double lon=prefs.getDouble(topo?"topoLon":"streetLon",view.center.lon);
      Coordinate saved{lat,lon};
      if (saved.valid() && fabs(saved.lat)<=85.05112878) view.center=saved;
      view.zoom=int(bound(prefs.getUChar(topo?"topoZoom":"streetZoom",view.zoom),view.minZoom,view.maxZoom));
    }
    return true;
  }
  void saveView(Preferences& prefs,bool writable) {
    if (!writable || !view.ready) return;
    if(vector) {
      prefs.putDouble("vectorLat",view.center.lat);
      prefs.putDouble("vectorLon",view.center.lon);
      prefs.putUChar("vectorZoom",view.zoom);
      return;
    }
    prefs.putDouble(topo?"topoLat":"streetLat",view.center.lat);
    prefs.putDouble(topo?"topoLon":"streetLon",view.center.lon);
    prefs.putUChar(topo?"topoZoom":"streetZoom",view.zoom);
  }
  void restoreWaypoints(Preferences& prefs) {
    if(prefs.getBytesLength("wpNames")==sizeof(names)) prefs.getBytes("wpNames",names,sizeof(names));
    for(auto& name:names) name[sizeof(name)-1]=0;
    if(prefs.getBytesLength("waypoints")==sizeof(waypoints)) {
      if(prefs.getBytes("waypoints",waypoints,sizeof(waypoints))!=sizeof(waypoints)) {
        for(auto& wp:waypoints) wp={};
      }
      for(auto& wp:waypoints) if(wp.used!=1 || !wp.point.valid()) wp={};
    }
  }
  bool mark(Coordinate c,Preferences& prefs,bool writable) {
    if(!writable || !c.valid()) return false;
    for(int i=0;i<8;++i) if(!waypoints[i].used) {
      auto& wp=waypoints[i];
      names[i][0]=0;
      if(prefs.putBytes("wpNames",names,sizeof(names))!=sizeof(names)) return false;
      wp.point=c; wp.used=1;
      if(prefs.putBytes("waypoints",waypoints,sizeof(waypoints))==sizeof(waypoints)) return true;
      wp={}; return false;
    }
    return false;
  }
  bool rename(int index,const char* value,Preferences& prefs,bool writable) {
    if(!writable || index<0 || index>=8 || !waypoints[index].used || !value || !*value) return false;
    char old[sizeof(names[index])]; memcpy(old,names[index],sizeof(old));
    snprintf(names[index],sizeof(names[index]),"%s",value);
    if(prefs.putBytes("wpNames",names,sizeof(names))==sizeof(names)) return true;
    memcpy(names[index],old,sizeof(old)); return false;
  }
  bool remove(int index,Preferences& prefs,bool writable) {
    if(!writable || index<0 || index>=8 || !waypoints[index].used) return false;
    auto old=waypoints[index];
    waypoints[index]={};
    if(prefs.putBytes("waypoints",waypoints,sizeof(waypoints))!=sizeof(waypoints)) {
      waypoints[index]=old; return false;
    }
    names[index][0]=0;
    prefs.putBytes("wpNames",names,sizeof(names));
    if(target==index) target=-1;
    return true;
  }
};
}
