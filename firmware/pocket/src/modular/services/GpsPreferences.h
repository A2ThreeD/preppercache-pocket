// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once

namespace pocket {
// Existing installations retain their GPS configuration until explicitly changed.
template<class Store> bool gpsInstalledSetting(Store& store) {
  return store.getBool("gpsFitted",true);
}
// Enabling a newly fitted receiver starts with its radio switched off.
template<class Store> bool saveGpsInstalled(Store& store,bool installed) {
  if(installed && !store.putBool("gpsOn",false)) return false;
  return store.putBool("gpsFitted",installed)!=0;
}
}
