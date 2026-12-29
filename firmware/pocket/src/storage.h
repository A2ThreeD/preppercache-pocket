// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#pragma once
// Use a distinct name so Arduino library declarations remain untouched.
#include "config.h"
#ifdef BOARD_HOSYOND_S3
#include <SD_MMC.h>
#define WikiSD SD_MMC
#else
#include <SD.h>
#define WikiSD SD
#endif
