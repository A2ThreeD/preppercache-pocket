// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "MeshState.h"

namespace pocket {
// Only the display name is editable. Discovery continues to use the station MAC.
template<class Store,class Radio>
bool restoreMesh(Store& store,Radio& radio) {
  char saved[sizeof(Frame::name)]{};
  if (store.getString("meshName",saved,sizeof(saved)) && printable(saved,sizeof(saved)))
    radio.rename(saved);
  return !store.getBool("meshOn",false) || radio.start(false);
}

template<class Store,class Radio>
const char* toggleMesh(Store& store,Radio& radio,bool sharing) {
  if (radio.on()) {
    radio.stop(sharing);
    if (!store.putBool("meshOn",false)) return "Off. State not saved";
  } else {
    if (!radio.start(sharing)) return "Mesh start failed";
    if (!store.putBool("meshOn",true)) {
      radio.stop(sharing);
      return "Mesh state not saved";
    }
  }
  return nullptr;
}

template<class Store,class Radio>
bool saveMeshName(Store& store,Radio& radio,const char* name) {
  if (!printable(name,sizeof(Frame::name)) || store.putString("meshName",name)!=strlen(name))
    return false;
  radio.rename(name);
  return true;
}
}
