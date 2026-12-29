// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
#include <stddef.h>
#include <stdint.h>

// Packet identity is independent of its display name being unique across
// devices. Distinguish an acknowledgement from the message it acknowledges,
// even when both nodes have the same display name.
inline uint32_t meshPacketKey(uint32_t id, uint8_t version, const char *name, size_t capacity) {
  uint32_t h = id * 31u + version;
  for (size_t i = 0; i < capacity && name[i]; ++i) h = h * 31u + uint8_t(name[i]);
  return h ? h : 1u;  // zero is reserved for an unused duplicate-filter slot
}
