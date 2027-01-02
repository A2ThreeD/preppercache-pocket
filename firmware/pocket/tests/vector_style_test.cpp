// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/VectorStyle.h"
#include <cassert>
#include <cstring>
using namespace pocket;
int main() {
  auto name=[](const char* value){return vectorStreetName(value,strlen(value));};
  assert(name("Northeast 156th Avenue")=="NE 156th Ave");
  assert(name("South West Main Street")=="SW Main St");
  assert(name("North-East 99th Street")=="NE 99th St");
  assert(name("E Mill Plain Boulevard")=="E Mill Plain Blvd");
  assert(name("Mill Plain Boulevard NW")=="Mill Plain Blvd NW");
  assert(name("north  road")=="N Rd");
  assert(name("Westwood Drive")=="Westwood Dr");
  assert(name("Northampton Court")=="Northampton Ct");
  assert(name("W.  Main St")=="W Main St");
  assert(name("Café Road")=="Café Rd");
  assert(vectorThickness(0)==2 && vectorThickness(4)==2);
  assert(nextVectorThickness(1)==2 && nextVectorThickness(2)==3 && nextVectorThickness(3)==1);
  for(int w=1;w<=3;++w) {
    assert(vectorStrokeWidth(VRoadMajor,w)==w && vectorStrokeWidth(VRoad,w)==w && vectorStrokeWidth(VTrail,w)==w);
    assert(vectorStrokeWidth(VContour,w)==1 && vectorStrokeWidth(VBuilding,w)==1 && vectorStrokeWidth(VWater,w)==1);
  }
  assert(vectorLabelPriority(VRoadMajor,12)==0 && vectorLabelPriority(VRoadMajor,13)>0);
  assert(vectorLabelPriority(VRoad,13)==0 && vectorLabelPriority(VRoad,14)>0);
  assert(vectorLabelPriority(VRoadMajor,16)>vectorLabelPriority(VRoad,16));
  assert(vectorLabelPriority(VRoad,16)>vectorLabelPriority(VPoi,16));
  assert(vectorLabelPriority(VRoad,16)>vectorLabelPriority(VContour,16));
}
