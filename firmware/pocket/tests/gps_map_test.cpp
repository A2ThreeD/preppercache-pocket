// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/Nmea.h"
#include <cassert>
#include <string>

using namespace pocket;
static void sentence(Nmea& parser,const std::string& body,uint32_t now) {
  unsigned sum=0;
  for(char c:body) sum^=unsigned(c);
  char tail[8];
  snprintf(tail,sizeof(tail),"*%02X\r\n",sum);
  for(char c:std::string("$")+body+tail) parser.feed(c,now);
}
int main() {
  Nmea gps;
  assert(!gps.status().valid(1000));
  sentence(gps,"GNGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,",1000);
  auto f=gps.status();
  assert(f.valid(1000) && f.satellites==8 && f.hasAltitude && f.hasHdop);
  assert(fabs(f.position.lat-48.1173)<0.000001 && fabs(f.position.lon-11.5166667)<0.000001);
  assert(fabs(f.altitude-545.4)<1e-6 && !f.hasMotion);
  sentence(gps,"GPRMC,123520,A,4807.038,S,01131.000,W,5.0,123.4,281226,,,A",2000);
  f=gps.status();
  assert(f.valid(2000) && f.position.lat<0 && f.position.lon<0 && f.hasCourse);
  assert(fabs(f.speed-9.26)<1e-6 && fabs(f.course-123.4)<1e-6);
  assert(!f.valid(8000) && !f.talking(8000));
  for(char c:std::string("$GPGGA,1,2*00\r\n")) gps.feed(c,2100);
  assert(gps.status().sentences==2);
  sentence(gps,"GPRMC,123521,V,,,,,,,281226,,,N",3000);
  assert(!gps.status().valid(3000) && gps.status().talking(3000));
  sentence(gps,"GNGGA,123519,4867.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,",4000);
  assert(!gps.status().valid(4000));
  sentence(gps,"GNGGA,123519,0000.000,N,00000.000,E,1,08,0.9,5.4,M,0,M,,",5000);
  assert(gps.status().valid(5000) && gps.status().position.lat==0);
  gps.feed('$',5100);
  for(int i=0;i<300;i++) gps.feed('X',5100);
  gps.feed('\n',5100);
  assert(gps.status().sentences==5);
  gps.reset();
  assert(!gps.status().talking(5000));
  sentence(gps,"GPRMC,123520,A,4807.038,N,01131.000,E,0.1,123.4,281226,,,A",0xfffffff0);
  assert(gps.status().valid(1000) && !gps.status().hasCourse);
  assert(!gps.status().valid(6000));
  MapView v;
  assert(!v.load("nan 1 13 8 16"));
  assert(!v.load("0 0 31 0 31"));
  assert(!v.load("0 0 9 10 12"));
  assert(!v.load("0 0 9 8 12 extra"));
  assert(v.load("45.5 -122.6 13 8 16\n"));
  auto original=v.center;
  for(int z=0;z<=19;++z) {
    auto p=project(original,z);
    auto c=unproject(p,z);
    assert(fabs(c.lat-original.lat)<1e-8 && fabs(c.lon-original.lon)<1e-8);
  }
  v.pan(100,-100);
  assert(v.center.lon<original.lon && v.center.lat<original.lat);
  assert(v.scale(100) && v.zoom==16);
  assert(!v.scale(1) && v.zoom==16);
  assert(v.scale(-100) && v.zoom==8);
  assert(!v.scale(-1) && v.zoom==8);
  MapView unloaded; assert(!unloaded.scale(1) && unloaded.zoom==13);
  auto p=project(Coordinate(90,180),19);
  assert(p.x<worldSize(19) && p.y>=0);
  assert(fabs(distanceM({0,0},{0,1})-111194.9)<1);
  assert(fabs(bearingDeg({0,0},{0,1})-90)<1e-8);
  assert(fabs(bearingDeg({0,0},{1,0}))<1e-8);
  assert(distanceM({0,179.9},{0,-179.9})<23000);
}
