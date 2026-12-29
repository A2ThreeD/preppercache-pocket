// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// Question data from Crisis Codex, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <cstring>
#include "../../triage.h"

namespace pocket {
inline int questionIndex(const char* id) {
  for (int i=0;i<N_TRIAGE;i++) if (!strcmp(TRIAGE[i].id,id)) return i;
  return -1;
}
inline const char* guideId(const char* target) {
  if (!strcmp(target,"x:lost")) return "staying-found";
  return !strncmp(target,"g:",2)?target+2:nullptr;
}
}
