// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <string>
#include <vector>
#include <cstdlib>

namespace pocket {
using Text = std::string;
struct Entry {
  Text id, title;
  unsigned count;
  unsigned color;
};

inline bool validId(const Text& id) {
  return !id.empty() && id.size() <= 80 &&
    id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") == Text::npos;
}

inline void stripBom(Text& text) {
  if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);
}

struct Library {
  std::vector<Entry> categories, books;
  std::vector<std::vector<Entry>> articles;
  enum Table { Categories, Articles, Books };

  bool append(Table table, Text row) {
    stripBom(row);
    if (!row.empty() && row.back() == '\r') row.pop_back();
    if (row.empty() || row.front() == '#') return true;
    auto a = row.find('\t'), b = row.find('\t', a + 1);
    if (a == Text::npos || b == Text::npos || a + 1 == b) return false;
    Text id = row.substr(0, a), second = row.substr(a+1, b-a-1);
    Text third = row.substr(b+1, row.find('\t', b+1)-b-1);
    if (!validId(id) || third.empty()) return false;
    if (table == Categories) {
      if (categories.size() >= 64 || third.size() != 7 || third[0] != '#' ||
          third.find_first_not_of("0123456789abcdefABCDEF",1) != Text::npos) return false;
      for (const auto& category : categories) if (category.id == id) return false;
      categories.push_back({id, second, 0, unsigned(strtoul(third.c_str()+1,nullptr,16))});
      articles.emplace_back();
      return true;
    }
    if (table == Books) {
      if (third.size() > 4 || third.find_first_not_of("0123456789") != Text::npos) return false;
      unsigned parts = atoi(third.c_str());
      if (!parts || books.size() >= 64) return false;
      books.push_back({id, second, parts, 0});
      return true;
    }
    for (size_t i = 0; i < categories.size(); ++i) {
      if (categories[i].id != second) continue;
      articles[i].push_back({id, third, 0, 0});
      ++categories[i].count;
      return true;
    }
    return false;
  }
};
}
