// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "VectorMap.h"
#include <limits>

namespace pocket {
// PVA1: one seekable archive per source zoom, rectangular direct lookup.
// All offsets are absolute u32, and every geometry chunk remains bounded PCV1.
inline uint32_t archiveU32(const uint8_t* p) {
  return uint32_t(vectorU16(p)) | uint32_t(vectorU16(p+2))<<16;
}
struct ArchiveCell { uint32_t offset=0,size=0,count=0; };
enum class ArchiveResult { Missing, Invalid, Ready };
template<class Read>
ArchiveResult archiveCell(Read&& read,uint64_t fileSize,int z,int x,int y,ArchiveCell& cell) {
  cell={};
  if(z<0 || z>16 || x<0 || y<0 || x>=(1<<z) || y>=(1<<z)) return ArchiveResult::Invalid;
  uint8_t header[20];
  if(fileSize>UINT32_MAX || fileSize<sizeof(header) || !read(0,header,sizeof(header)) ||
     memcmp(header,"PVA1",4)) return ArchiveResult::Invalid;
  uint32_t x0=archiveU32(header+4),y0=archiveU32(header+8),w=archiveU32(header+12),h=archiveU32(header+16);
  uint32_t n=1u<<z;
  uint64_t dataStart=20ull+8ull*w*h;
  if(!w || !h || x0>=n || y0>=n || w>n-x0 || h>n-y0 || dataStart>fileSize) return ArchiveResult::Invalid;
  if(uint32_t(x)<x0 || uint32_t(y)<y0 || uint32_t(x)-x0>=w || uint32_t(y)-y0>=h) return ArchiveResult::Missing;
  uint8_t entry[8];
  uint64_t index=20ull+8ull*((uint64_t(x)-x0)*h+uint32_t(y)-y0);
  if(!read(uint32_t(index),entry,sizeof(entry))) return ArchiveResult::Invalid;
  uint32_t offset=archiveU32(entry),size=archiveU32(entry+4);
  if(!offset && !size) return ArchiveResult::Missing;
  if(offset<dataStart || size<16 || uint64_t(offset)+size>fileSize) return ArchiveResult::Invalid;
  uint8_t countBytes[4];
  if(!read(offset,countBytes,4)) return ArchiveResult::Invalid;
  uint32_t count=archiveU32(countBytes);
  if(!count || count>vectorMaxChunks || 4ull+8ull*count+4ull*count>size) return ArchiveResult::Invalid;
  cell.offset=offset;cell.size=size;cell.count=count;
  return ArchiveResult::Ready;
}
template<class Read>
bool archiveChunk(Read&& read,const ArchiveCell& cell,unsigned part,uint32_t& offset,uint32_t& length) {
  if(part>=cell.count || !cell.count || cell.count>vectorMaxChunks) return false;
  uint8_t entry[8];
  if(!read(cell.offset+4+8*part,entry,8)) return false;
  uint32_t relative=archiveU32(entry),size=archiveU32(entry+4);
  if(relative<4+8*cell.count || size<4 || size>vectorTileLimit ||
     uint64_t(relative)+size>cell.size || uint64_t(cell.offset)+relative+size>UINT32_MAX) return false;
  offset=cell.offset+relative;length=size;return true;
}
inline std::string vectorArchivePath(int z) {
  return z>=0 && z<=16?"/maps/vector/z"+std::to_string(z)+".pva":std::string{};
}
}
