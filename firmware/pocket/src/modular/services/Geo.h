// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdint>

namespace pocket {
constexpr double geoPi=3.14159265358979323846;
struct Coordinate {
  double lat,lon;
  Coordinate(double latitude=0,double longitude=0):lat(latitude),lon(longitude) {}
  bool valid() const { return std::isfinite(lat) && std::isfinite(lon) && fabs(lat)<=90 && fabs(lon)<=180; }
};
struct WorldPoint { double x,y; };
inline double bound(double v,double low,double high) { return v<low?low:v>high?high:v; }
inline double worldSize(int z) { return 256.0*(1u<<z); }
inline WorldPoint project(Coordinate c,int z) {
  double r=bound(c.lat,-85.05112878,85.05112878)*geoPi/180;
  double n=worldSize(z);
  return {bound((c.lon+180)/360*n,0,n-1),bound((1-std::asinh(std::tan(r))/geoPi)*n/2,0,n-1)};
}
inline Coordinate unproject(WorldPoint p,int z) {
  double n=worldSize(z);
  return {std::atan(std::sinh(geoPi*(1-2*bound(p.y,0,n-1)/n)))*180/geoPi,
          bound(p.x,0,n-1)/n*360-180};
}
struct MapView {
  Coordinate center;
  int zoom=13,minZoom=0,maxZoom=18;
  bool ready=false;
  bool load(const char* line) {
    char extra;
    if (sscanf(line,"%lf %lf %d %d %d %c",&center.lat,&center.lon,&zoom,&minZoom,&maxZoom,&extra)!=5 ||
        !center.valid() || fabs(center.lat)>85.05112878 || minZoom<0 || maxZoom>19 ||
        minZoom>maxZoom || zoom<minZoom || zoom>maxZoom) return ready=false;
    return ready=true;
  }
  void pan(int dx,int dy) {
    auto p=project(center,zoom);
    center=unproject({p.x-dx,p.y-dy},zoom);
  }
  // Preserve the world position underneath a pixel offset from the map center.
  bool scaleAt(int delta,int offsetX,int offsetY) {
    if(!ready) return false;
    const int before=zoom;
    auto p=project(center,before);
    if(!scale(delta)) return false;
    double factor=worldSize(zoom)/worldSize(before);
    center=unproject({(p.x+offsetX)*factor-offsetX,(p.y+offsetY)*factor-offsetY},zoom);
    return true;
  }
  bool scale(int delta) {
    if(!ready) return false;
    int next=int(bound(double(zoom)+delta,minZoom,maxZoom));
    if(next==zoom) return false;
    zoom=next; return true;
  }
};
inline double distanceM(Coordinate a,Coordinate b) {
  double p=a.lat*geoPi/180,q=b.lat*geoPi/180,d=(b.lon-a.lon)*geoPi/180;
  double s=std::sin((q-p)/2),t=std::sin(d/2);
  return 6371000*2*std::asin(std::sqrt(bound(s*s+std::cos(p)*std::cos(q)*t*t,0,1)));
}
inline double bearingDeg(Coordinate a,Coordinate b) {
  double p=a.lat*geoPi/180,q=b.lat*geoPi/180,d=(b.lon-a.lon)*geoPi/180;
  return std::fmod(std::atan2(std::sin(d)*std::cos(q),std::cos(p)*std::sin(q)-std::sin(p)*std::cos(q)*std::cos(d))*180/geoPi+360,360);
}
}
