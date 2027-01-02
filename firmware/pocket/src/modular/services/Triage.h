// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// Question data from Crisis Codex, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
#pragma once
#include "Library.h"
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

// Legacy packs keep their existing behavior. The v1 migration preserves the
// original article IDs; do not attach this fixed decision tree to other packs
// or incomplete migrations, where a guide could be absent or unrelated.
inline bool triageAvailable(const Library& lib) {
  if (!lib.v1) return true;
  if (lib.packId!="legacy-local") return false;
  for (const auto& node:TRIAGE) for (int i=0;i<node.n;++i) {
    const char* target=node.o[i].to;
    if (const char* id=guideId(target)) {
      const auto* entry=lib.document(id);
      if (!entry || !lib.markdown(*entry)) return false;
    } else if (questionIndex(target)<0) return false;
  }
  return true;
}
}
