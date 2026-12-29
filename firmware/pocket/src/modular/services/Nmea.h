// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Geo.h"
#include <cstdlib>
#include <cstring>

namespace pocket {
struct GpsStatus {
  Coordinate position;
  double altitude=0,speed=0,course=0,hdop=0;
  unsigned satellites=0,sentences=0;
  uint32_t fixTime=0,received=0,ggaTime=0,motionTime=0;
  bool fixed=false,hasGga=false,hasMotion=false,hasAltitude=false,hasCourse=false,hasHdop=false;
  bool talking(uint32_t now) const { return sentences && now-received<=5000; }
  bool valid(uint32_t now) const { return fixed && talking(now) && now-fixTime<=5000; }
  bool ggaFresh(uint32_t now) const { return hasGga && now-ggaTime<=5000; }
  bool motionFresh(uint32_t now) const { return hasMotion && now-motionTime<=5000; }
};
class Nmea {
  char line[128]{};
  unsigned len=0;
  bool collecting=false;
  GpsStatus fix{};
  static int hex(char c) {
    if(c>='0' && c<='9') return c-'0';
    if(c>='A' && c<='F') return c-'A'+10;
    if(c>='a' && c<='f') return c-'a'+10;
    return -1;
  }
  static bool number(const char* s,double& n) {
    if(!*s) return false;
    char* end=nullptr;
    n=strtod(s,&end);
    return !*end && std::isfinite(n);
  }
  static bool parseDegrees(const char* s,const char* h,bool lat,double& d) {
    double raw;
    if(!number(s,raw) || raw<0 || raw>(lat?9000:18000) || strlen(h)!=1) return false;
    int whole=int(raw/100);
    double minutes=raw-whole*100;
    if(minutes>=60 || (lat ? (*h!='N' && *h!='S') : (*h!='E' && *h!='W'))) return false;
    d=(whole+minutes/60)*((*h=='S' || *h=='W')?-1:1);
    return fabs(d)<=(lat?90:180);
  }
  void parse(uint32_t now) {
    line[len]=0;
    char* star=strchr(line,'*');
    if(!star || strlen(star)!=3 || hex(star[1])<0 || hex(star[2])<0) return;
    unsigned checksum=0;
    for(char* p=line;p<star;++p) checksum^=uint8_t(*p);
    if(checksum!=unsigned(hex(star[1])*16+hex(star[2]))) return;
    *star=0;
    ++fix.sentences; fix.received=now;
    char* fields[24]={line};
    unsigned n=1;
    for(char* p=line;*p && n<24;++p) if(*p==',') { *p=0; fields[n++]=p+1; }
    // Splitting replaces commas in place; the loop advances past each comma.
    if(strlen(fields[0])!=5) return;
    Coordinate c;
    if(!strcmp(fields[0]+2,"GGA") && n>=10) {
      double quality=0,sats=0;
      fix.hasGga=true; fix.ggaTime=now;
      fix.satellites=number(fields[7],sats)?unsigned(bound(sats,0,99)):0;
      fix.hasHdop=number(fields[8],fix.hdop) && fix.hdop>=0;
      fix.hasAltitude=number(fields[9],fix.altitude);
      fix.fixed=number(fields[6],quality) && quality>=1 &&
        parseDegrees(fields[2],fields[3],true,c.lat) && parseDegrees(fields[4],fields[5],false,c.lon);
      if(fix.fixed) { fix.position=c; fix.fixTime=now; }
    } else if(!strcmp(fields[0]+2,"RMC") && n>=9) {
      fix.fixed=!strcmp(fields[2],"A") && parseDegrees(fields[3],fields[4],true,c.lat) &&
        parseDegrees(fields[5],fields[6],false,c.lon);
      double knots=0;
      fix.hasMotion=fix.fixed && number(fields[7],knots) && knots>=0;
      fix.speed=knots*1.852; fix.motionTime=now;
      fix.hasCourse=fix.hasMotion && fix.speed>=2 && number(fields[8],fix.course) && fix.course>=0 && fix.course<360;
      if(fix.fixed) { fix.position=c; fix.fixTime=now; }
    }
  }
public:
  const GpsStatus& status() const { return fix; }
  void reset() { *this=Nmea{}; }
  void feed(char c,uint32_t now) {
    if(c=='$') { len=0; collecting=true; return; }
    if(!collecting) return;
    if(c=='\r' || c=='\n') { collecting=false; if(len) parse(now); return; }
    if(len>=sizeof(line)-1 || c<32 || c>126) { collecting=false; return; }
    line[len++]=c;
  }
};
}
