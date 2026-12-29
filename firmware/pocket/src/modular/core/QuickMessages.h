// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>

namespace pocket {
// Printable ASCII is used for compatibility with existing mesh peers and fonts.
constexpr const char* quickMessages[] = {
  "I'm OK.",
  "Are you OK?",
  "Need help.",
  "Where are you?",
  "On my way.",
  "Message received.",
  "Injured - need medical help.",
  "Safe at current location.",
  "Meet at our planned location.",
  "Stay where you are.",
  "Heading home.",
  "Need water.",
  "Need food.",
  "Need shelter.",
  "Danger nearby - stay away.",
  "All clear."
};
constexpr size_t quickMessageCount=sizeof(quickMessages)/sizeof(quickMessages[0]);
}
