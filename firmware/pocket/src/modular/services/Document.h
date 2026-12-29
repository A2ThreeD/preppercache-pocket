// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Illustration.h"

namespace pocket {
// Offsets into the text keep the layout independent of total pixel height.
class Document {
  Text body;
  std::vector<size_t> starts;
public:
  struct Picture { size_t offset; Text path; int line,rows; };
  std::vector<Picture> pictures;
  template<class Measure>
  bool layout(Text source, bool markdown, int width, Measure measure, int pageRows=0) {
    stripBom(source);
    body.clear();
    starts.clear();
    pictures.clear();
    bool metadata = markdown && (source.find("---\n") == 0 || source.find("---\r\n") == 0);
    size_t pos = 0;
    while (pos < source.size()) {
      auto end = source.find('\n', pos);
      Text row = source.substr(pos, end-pos);
      bool first = pos == 0;
      pos = end == Text::npos ? source.size() : end+1;
      if (!row.empty() && row.back() == '\r') row.pop_back();
      if (metadata) {
        if (!first && row == "---") metadata = false;
        continue;
      }
      if (markdown) {
        Text path=imagePath(row);
        if (!path.empty() && pageRows>=3) {
          if (pictures.size()>=64) return false;
          pictures.push_back({body.size(),path,0,pageRows/2+1});
          row=row.substr(2,row.find("](")-2);
          if (row.empty()) row="Illustration";
        } else if (row.find("![")==0 && row.find("](")!=Text::npos)
          row="[Image: "+row.substr(2,row.find("](")-2)+"]";
        for (auto i = row.find("**"); i != Text::npos; i = row.find("**", i)) row.erase(i,2);
      }
      // Built-in Latin font. Preserve common punctuation and units.
      for (size_t i=0; i<row.size(); ++i) {
        unsigned char c = row[i];
        if (c < 128) body += c < 32 ? ' ' : char(c);
        else {
          if (row.compare(i,2,"°")==0) body += " deg ";
          else if (row.compare(i,3,"’")==0) body += "'";
          else if (row.compare(i,3,"–")==0 || row.compare(i,3,"—")==0) body += '-';
          else body += '?';
          while (i+1 < row.size() && (row[i+1] & 0xc0) == 0x80) ++i;
        }
      }
      body += '\n';
    }
    if (metadata || body.empty()) return false;
    size_t next=0;
    for (size_t i=0; i<body.size();) {
      if (next<pictures.size() && pictures[next].offset==i) {
        auto& pic=pictures[next++];
        int remaining=pageRows-int(starts.size()%pageRows);
        // Repeated offsets reserve whole screen rows without inserting text.
        if (remaining<=pic.rows) starts.insert(starts.end(),remaining,i);
        pic.line=int(starts.size());
        starts.insert(starts.end(),pic.rows,i);
      }
      if (starts.size() >= 2048) return false;
      starts.push_back(i);
      size_t lastSpace = i;
      int pixels = 0;
      while (i<body.size() && body[i]!='\n') {
        pixels += measure(body[i]);
        if (pixels > width && i > starts.back()) {
          if (lastSpace > starts.back()) i = lastSpace;
          break;
        }
        if (body[i++] == ' ') lastSpace = i;
      }
      if (i<body.size() && body[i]=='\n') ++i;
    }
    return true;
  }
  int lines() const { return int(starts.size()); }
  Text line(size_t number) const {
    size_t end = number+1 < starts.size() ? starts[number+1] : body.size();
    if (end==starts[number]) return {};
    if (body[end-1]=='\n') --end;
    return body.substr(starts[number], end-starts[number]);
  }
};
}
