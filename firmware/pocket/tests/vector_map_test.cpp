// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/VectorMap.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace pocket;
int main(int argc,char** argv) {
  VectorManifest manifest;
  assert(manifest.load("PCV1 45.6 -122.5 15 9 15\n"));
  assert(manifest.version==1);
  assert(manifest.view.maxZoom==20 && manifest.sourceZoom(20)==15);
  assert(manifest.view.scale(5) && manifest.view.zoom==20);
  assert(!manifest.view.scale(1));
  assert(!manifest.load("PCV1 90 0 15 9 15"));
  assert(!manifest.load("PCV1 45 0 15 9 30"));
  assert(!manifest.load("PCV1 45 0 15 9 15 trailing"));
  assert(manifest.load("PCV2 45.6 -122.5 15 9 15"));
  assert(manifest.version==2);
  assert(std::string(vectorPackStatusText(VectorPackStatus::Ready2))=="Vector: PCV2 ready");
  const uint8_t index[]={'P','C','V','2',6,0,0,0};
  assert(vectorChunkCount(index,sizeof(index))==6);
  assert(!vectorChunkCount(index,sizeof(index)-1));
  const uint8_t badIndex[]={'P','C','V','2',1,0,0,0};
  assert(!vectorChunkCount(badIndex,sizeof(badIndex)));
  const uint8_t hugeIndex[]={'P','C','V','2',1,4,0,0};
  assert(!vectorChunkCount(hugeIndex,sizeof(hugeIndex)));
  bool part=false;
  assert(vectorPortalPath("/map/tile/15/1/2/3",&part)=="/maps/vector/15/1/2.3.pcv" && part);
  assert(vectorPortalPath("/map/tile/15/1/2")=="/maps/vector/15/1/2.pcv");
  for(auto bad:{"/map/tile/15/../2","/map/tile/15/1/2/1024","/map/tile/15/1/2/01","/map/tile/15/1/2/3/4","/map/tile/15/32768/0","/map/tile/15/1/2?x",
                "/map/tile/30/0/0","/map/tile/15/9999999999999999999/2","/map/tile/15/01/2","/map/../private"})
    assert(vectorPortalPath(bad).empty());
  const uint8_t tile[]={'P','C','V','1',VTrail,1,2,0,0,0,0,0,0,16,0,16,'A'};
  int records=0;
  assert(vectorFeatures(tile,sizeof(tile),[&](const VectorFeature& f){
    assert(f.kind==VTrail && f.count==2 && f.x(1)==4096 && f.y(1)==4096 && f.name[0]=='A');++records;
  }));
  assert(records==1);
  assert(!vectorFeatures(tile,sizeof(tile)-1,[](const auto&){}));
  assert(!vectorVisible(VStreet,VContour,17) && vectorVisible(VTopo,VContour,17));
  if(argc>1) {
    std::ifstream file(argv[1],std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(file)),{});
    assert(vectorFeatures(reinterpret_cast<const uint8_t*>(bytes.data()),bytes.size(),[](const auto&){}));
  }
  puts("Vector map format and routing tests passed");
}
