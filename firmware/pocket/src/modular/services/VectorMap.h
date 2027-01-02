// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Geo.h"
#include <string>
#include <cstring>

namespace pocket {
// PCV1 is an experimental display-only interchange, not a routing database.
// Each tile uses little-endian coordinates in a 4096-unit Web Mercator cell.
constexpr size_t vectorTileLimit=32768;
constexpr int vectorMaxChunks=1024;
constexpr int vectorExtent=4096,vectorDisplayMax=20;
enum VectorKind : uint8_t { VLand=1,VBuilding,VWater,VRoadMajor,VRoad,VTrail,VContour,VPoi };
enum VectorMode : uint8_t { VStreet=0,VTopo=1,VOutdoor=2 };
inline const char* vectorModeName(int mode) {
  return mode==VStreet?"Street":mode==VOutdoor?"Outdoor":"Topographic";
}
inline bool vectorVisible(int mode,int kind,int zoom) {
  if(kind==VContour) return mode!=VStreet && zoom>=12;
  if(kind==VBuilding) return mode!=VOutdoor && zoom>=15;
  if(kind==VTrail) return zoom>=12;
  if(kind==VPoi) return zoom>=13;
  return kind>=VLand && kind<=VPoi;
}
enum class VectorPackStatus : uint8_t { Missing, Misplaced, Unreadable, Invalid, Ready1, Ready2, Ready3, NoCard };
inline const char* vectorPackStatusText(VectorPackStatus status) {
  switch(status) {
    case VectorPackStatus::Ready1: return "Vector: PCV1 ready";
    case VectorPackStatus::Ready3: return "Vector: PCV3 indexed";
    case VectorPackStatus::Ready2: return "Vector: PCV2 ready";
    case VectorPackStatus::Misplaced: return "Vector: wrong folder";
    case VectorPackStatus::Unreadable: return "Vector: cannot read manifest";
    case VectorPackStatus::Invalid: return "Vector: invalid manifest";
    case VectorPackStatus::NoCard: return "Vector: no SD card";
    default: return "Vector: manifest missing";
  }
}
struct VectorManifest {
  MapView view;
  int sourceMax=0,version=0;
  bool load(const char* text) {
    char extra,magic[5];
    double lat,lon; int start,low,high;
    view={};sourceMax=0;version=0;
    if(sscanf(text,"%4s %lf %lf %d %d %d %c",magic,&lat,&lon,&start,&low,&high,&extra)!=6 ||
       (strcmp(magic,"PCV1") && strcmp(magic,"PCV2") && strcmp(magic,"PCV3")) ||
       low<0 || high>16 || low>high || start<low || start>vectorDisplayMax ||
       !Coordinate(lat,lon).valid() || fabs(lat)>85.05112878) return false;
    view.center={lat,lon};view.zoom=start;view.minZoom=low;view.maxZoom=vectorDisplayMax;
    view.ready=true;sourceMax=high;version=magic[3]-'0';return true;
  }
  int sourceZoom(int display) const { return display<sourceMax?display:sourceMax; }
};
inline uint16_t vectorU16(const uint8_t* p) { return uint16_t(p[0]) | uint16_t(p[1])<<8; }
// PCV2 root index; each referenced file is an independently bounded PCV1 chunk.
inline int vectorChunkCount(const uint8_t* bytes,size_t size) {
  if(!bytes || size!=8 || memcmp(bytes,"PCV2",4)) return 0;
  uint32_t count=uint32_t(vectorU16(bytes+4)) | uint32_t(vectorU16(bytes+6))<<16;
  return count>=2 && count<=vectorMaxChunks?int(count):0;
}
struct VectorFeature {
  uint8_t kind;
  uint16_t count;
  const uint8_t* coords;
  const char* name;
  uint8_t nameLength;
  int x(int i) const { return vectorU16(coords+i*4); }
  int y(int i) const { return vectorU16(coords+i*4+2); }
};
// Coordinate validation may be skipped only for immutable, previously validated cache entries.
template<bool ValidateCoordinates=true,class Fn>
bool vectorFeatures(const uint8_t* bytes,size_t size,Fn&& fn) {
  if(!bytes || size<4 || size>vectorTileLimit || memcmp(bytes,"PCV1",4)) return false;
  size_t at=4;
  while(at<size) {
    if(size-at<4) return false;
    uint8_t kind=bytes[at], nameLength=bytes[at+1];
    uint16_t count=vectorU16(bytes+at+2);
    at+=4;
    if(kind<VLand || kind>VPoi || nameLength>80 || count<(kind==VPoi?1:2) ||
       (kind==VPoi && count!=1) || size-at<size_t(count)*4+nameLength) return false;
    VectorFeature f{kind,count,bytes+at,reinterpret_cast<const char*>(bytes+at+size_t(count)*4),nameLength};
    if(ValidateCoordinates) for(int i=0;i<count;++i) if(f.x(i)>vectorExtent || f.y(i)>vectorExtent) return false;
    fn(f);
    at+=size_t(count)*4+nameLength;
  }
  return true;
}
inline std::string vectorTilePath(int z,int x,int y) {
  if(z<0 || z>16 || x<0 || y<0 || x>=(1<<z) || y>=(1<<z)) return {};
  return "/maps/vector/"+std::to_string(z)+"/"+std::to_string(x)+"/"+std::to_string(y)+".pcv";
}
inline std::string vectorTilePartPath(int z,int x,int y,int part) {
  auto path=vectorTilePath(z,x,y);
  if(path.empty() || part<0 || part>=vectorMaxChunks) return {};
  return path.substr(0,path.size()-4)+"."+std::to_string(part)+".pcv";
}
// Only canonical tile coordinates, never arbitrary caller-supplied SD paths.
inline std::string vectorPortalPath(const std::string& route,bool* chunk=nullptr) {
  if(chunk) *chunk=false;
  if(route=="/map/manifest") return "/maps/vector/manifest.txt";
  if(route=="/map/attribution") return "/maps/vector/attribution.txt";
  if(route.compare(0,10,"/map/tile/")!=0) return {};
  int z,x,y,part;char extra;
  if(sscanf(route.c_str()+10,"%2d/%6d/%6d/%4d%c",&z,&x,&y,&part,&extra)==4) {
    if(route!="/map/tile/"+std::to_string(z)+"/"+std::to_string(x)+"/"+std::to_string(y)+"/"+std::to_string(part)) return {};
    if(chunk) *chunk=true;
    return vectorTilePartPath(z,x,y,part);
  }
  if(sscanf(route.c_str()+10,"%2d/%6d/%6d%c",&z,&x,&y,&extra)!=3) return {};
  if(route!="/map/tile/"+std::to_string(z)+"/"+std::to_string(x)+"/"+std::to_string(y)) return {};
  return vectorTilePath(z,x,y);
}
}
