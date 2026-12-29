// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#include <cassert>
#include "../src/mesh_packet_key.h"

int main() {
  constexpr uint32_t id = 0x12345678;
  // An incoming relay of our own packet has exactly the same key.
  const uint32_t sent = meshPacketKey(id, 1, "Pocket", 12);
  assert(sent != 0 && sent == meshPacketKey(id, 1, "Pocket", 12));
  // A different device sharing a display name has a different message ID.
  assert(sent != meshPacketKey(id + 1, 1, "Pocket", 12));
  // An acknowledgement of our packet from a same-named device is distinct.
  assert(sent != meshPacketKey(id, 2, "Pocket", 12));
  assert(meshPacketKey(id, 2, "Pocket", 12) != meshPacketKey(id, 2, "Other", 12));
}
