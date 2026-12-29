// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Library.h"
#include <SD_MMC.h>

namespace pocket {
inline bool readFile(const Text& path, Text& result) {
  fs::File file = SD_MMC.open(path.c_str(), FILE_READ);
  if (!file || file.isDirectory()) return false;
  const size_t byteCount = file.size();
  if (!byteCount || byteCount > 32768) return false;
  result.resize(byteCount);
  return file.read(reinterpret_cast<uint8_t*>(&result[0]), byteCount) == byteCount;
}

inline bool readTable(Library& library, Library::Table table, const char* path) {
  Text data;
  if (!readFile(path, data)) return false;
  size_t start = 0;
  while (start < data.size()) {
    auto end = data.find('\n', start);
    if (!library.append(table, data.substr(start, end-start))) return false;
    if (end == Text::npos) break;
    start = end+1;
  }
  return true;
}
}
