// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Library.h"
#include <algorithm>

namespace pocket {
struct SearchHit { size_t category, document; unsigned score; };

inline Text searchLower(Text s) {
  for(char& c:s) if(c>='A' && c<='Z') c=char(c+'a'-'A');
  return s;
}

// The handheld keyboards use printable ASCII. Match all query terms against
// title and tags, with title matches ranked ahead of tag-only matches.
inline std::vector<SearchHit> searchLibrary(const Library& lib,const Text& query) {
  std::vector<Text> terms;
  Text lower=searchLower(query.substr(0,63));
  size_t pos=0;
  while((pos=lower.find_first_not_of(" \t\r\n",pos))!=Text::npos) {
    size_t end=lower.find_first_of(" \t\r\n",pos);
    Text term=lower.substr(pos,end-pos);
    if(std::find(terms.begin(),terms.end(),term)==terms.end()) terms.push_back(term);
    if(end==Text::npos) break;
    pos=end;
  }
  std::vector<SearchHit> hits;
  if(terms.empty()) return hits;
  for(size_t c=0;c<lib.articles.size() && c<lib.categories.size();++c)
    for(size_t d=0;d<lib.articles[c].size();++d) {
      const auto& entry=lib.articles[c][d];
      if(lib.v1 && entry.format!="md" && entry.format!="txt") continue;
      Text title=searchLower(entry.title),tags=searchLower(entry.tags);
      unsigned score=0;
      for(const auto& term:terms) {
        unsigned weight=title.find(term)!=Text::npos?4:tags.find(term)!=Text::npos?1:0;
        if(!weight) {score=0;break;}
        score+=weight;
      }
      if(score) hits.push_back({c,d,score});
    }
  std::stable_sort(hits.begin(),hits.end(),[](const SearchHit& a,const SearchHit& b){return a.score>b.score;});
  return hits;
}
}
