// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "VectorArchive.h"
#include "Card.h"

namespace pocket {
class VectorArchiveFile {
  fs::File file;
  int zoom=-1;
public:
  bool open(int z) {
    if(file && zoom==z) return true;
    close();
    auto path=vectorArchivePath(z);
    if(path.empty()) return false;
    file=SD_MMC.open(path.c_str(),FILE_READ);
    if(!file || file.isDirectory()) {close();return false;}
    zoom=z;return true;
  }
  void close() { if(file) file.close();zoom=-1; }
  bool read(uint32_t at,uint8_t* out,size_t size) {
    return file && uint64_t(at)+size<=file.size() && file.seek(at) && file.read(out,size)==size;
  }
  ArchiveResult find(int z,int x,int y,ArchiveCell& cell) {
    if(!open(z)) return ArchiveResult::Invalid;
    return archiveCell([&](uint32_t at,uint8_t* out,size_t n){return read(at,out,n);},file.size(),z,x,y,cell);
  }
  bool chunk(const ArchiveCell& cell,unsigned part,uint32_t& offset,uint32_t& length) {
    return archiveChunk([&](uint32_t at,uint8_t* out,size_t n){return read(at,out,n);},cell,part,offset,length);
  }
};
// Browser continues using the canonical tile API, with synthesized PCV2 roots
// for dense cells. Never accept arbitrary archive offsets from HTTP callers.
inline bool readPortalFile(const Text& path,Text& body) {
  if(path.compare(0,13,"/maps/vector/")!=0 || path.size()<4 ||
     path.compare(path.size()-4,4,".pcv")!=0) return readFile(path,body);
  Text manifest;
  if(!readFile("/maps/vector/manifest.txt",manifest)) return false;
  VectorManifest m;
  if(!m.load(manifest.c_str())) return false;
  if(m.version!=3) return readFile(path,body);
  int z,x,y,part=-1;
  char extra;
  int count=sscanf(path.c_str(),"/maps/vector/%2d/%6d/%6d.%4d.pcv%c",&z,&x,&y,&part,&extra);
  if(count!=4 || vectorTilePartPath(z,x,y,part)!=path) {
    part=-1;
    if(sscanf(path.c_str(),"/maps/vector/%2d/%6d/%6d.pcv%c",&z,&x,&y,&extra)!=3 || vectorTilePath(z,x,y)!=path) return false;
  }
  if(z<m.view.minZoom || z>m.sourceMax) return false;
  VectorArchiveFile archive;
  ArchiveCell cell;
  auto status=archive.find(z,x,y,cell);
  if(status==ArchiveResult::Missing) return false;
  // A deliberately invalid payload maps archive corruption to the portal's
  // existing 503 validation response (rather than a missing-coverage 404).
  if(status==ArchiveResult::Invalid) {body.clear();return true;}
  if(part<0 && cell.count>1) {
    body.assign("PCV2",4);
    for(int i=0;i<4;++i) body.push_back(char(cell.count>>(8*i)));
    return true;
  }
  if(part>=0 && cell.count==1) return false;
  uint32_t offset,length;
  if(part>=int(cell.count)) return false;
  if(!archive.chunk(cell,part<0?0:part,offset,length)) {body.clear();return true;}
  body.resize(length);
  if(!archive.read(offset,reinterpret_cast<uint8_t*>(&body[0]),length)) body.clear();
  return true;
}
}
