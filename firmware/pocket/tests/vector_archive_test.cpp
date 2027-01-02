// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/VectorArchive.h"
#include <cassert>
#include <vector>
using namespace pocket;
static void put(std::vector<uint8_t>& b,size_t at,uint32_t n) {
  for(int i=0;i<4;++i) b[at+i]=uint8_t(n>>(i*8));
}
int main() {
  VectorManifest m;assert(m.load("PCV3 45 -122 15 8 15") && m.version==3);
  // 2 x 1 indexed rectangle; first cell dense, second absent.
  std::vector<uint8_t> b(64,0);
  memcpy(b.data(),"PVA1",4);put(b,4,1);put(b,8,1);put(b,12,2);put(b,16,1);
  put(b,20,36);put(b,24,28);put(b,36,2);
  put(b,40,20);put(b,44,4);put(b,48,24);put(b,52,4);
  memcpy(b.data()+56,"PCV1PCV1",8);
  auto read=[&](uint32_t at,uint8_t* out,size_t n){
    if(uint64_t(at)+n>b.size()) return false;
    memcpy(out,b.data()+at,n);return true;};
  ArchiveCell cell;uint32_t at,len;
  assert(archiveCell(read,b.size(),2,1,1,cell)==ArchiveResult::Ready && cell.count==2);
  assert(archiveChunk(read,cell,0,at,len) && at==56 && len==4);
  assert(archiveChunk(read,cell,1,at,len) && at==60 && len==4);
  assert(!archiveChunk(read,cell,2,at,len));
  put(b,48,0);assert(!archiveChunk(read,cell,1,at,len));put(b,48,24);
  put(b,52,32769);assert(!archiveChunk(read,cell,1,at,len));put(b,52,4);
  assert(archiveCell(read,b.size(),2,2,1,cell)==ArchiveResult::Missing);
  assert(archiveCell(read,b.size(),2,0,1,cell)==ArchiveResult::Missing);
  assert(archiveCell(read,b.size()-1,2,1,1,cell)==ArchiveResult::Invalid);
  put(b,20,4);assert(archiveCell(read,b.size(),2,1,1,cell)==ArchiveResult::Invalid);put(b,20,36);
  put(b,36,1025);assert(archiveCell(read,b.size(),2,1,1,cell)==ArchiveResult::Invalid);put(b,36,2);
  put(b,12,0xffffffff);assert(archiveCell(read,b.size(),2,1,1,cell)==ArchiveResult::Invalid);
  puts("Indexed vector archive checks passed");
}
