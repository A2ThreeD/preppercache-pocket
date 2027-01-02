// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Markdown.h"
#include <stdint.h>

namespace pocket {
class Document {
  Text body;
  std::vector<size_t> starts;
  std::vector<markdown::Kind> styles;
  std::vector<uint8_t> headingLevels;
  static Text latin(const Text& row) {
    Text result;
    for(size_t i=0;i<row.size();++i) {
      unsigned char c=row[i];
      if(c<128) result+=c<32?' ':char(c);
      else {
        if(row.compare(i,2,"°")==0) result+=" deg ";
        else if(row.compare(i,3,"’")==0 || row.compare(i,3,"‘")==0) result+="'";
        else if(row.compare(i,3,"“")==0 || row.compare(i,3,"”")==0) result+='"';
        else if(row.compare(i,3,"–")==0 || row.compare(i,3,"—")==0) result+='-';
        else if(row.compare(i,3,"×")==0) result+='x';
        else result+='?';
        while(i+1<row.size() && (row[i+1]&0xc0)==0x80) ++i;
      }
    }
    return result;
  }
  template<class Measure>
  static std::vector<Text> wrap(const Text& text,int width,Measure measure) {
    std::vector<Text> lines;
    for(size_t i=0;i<text.size();) {
      size_t start=i,lastSpace=i;
      int pixels=0;
      while(i<text.size()) {
        pixels+=measure(text[i]);
        if(pixels>width && i>start) {if(lastSpace>start) i=lastSpace;break;}
        if(text[i++]==' ') lastSpace=i;
      }
      lines.push_back(text.substr(start,i-start));
    }
    if(lines.empty()) lines.emplace_back();
    return lines;
  }
  bool add(const Text& row,markdown::Kind kind,int headingLevel=0) {
    if(starts.size()>=2048) return false;
    starts.push_back(body.size()); styles.push_back(kind); headingLevels.push_back(uint8_t(headingLevel));
    body+=row+'\n'; return true;
  }
public:
  struct Picture { size_t offset; Text path; int line,rows; };
  struct GridLine { int line; std::vector<Text> cells; };
  std::vector<Picture> pictures;
  std::vector<GridLine> grid;
  // Heading typography shares the regular row grid for predictable paging and
  // image placement. Larger faces reserve two rows; smaller headings use one.
  static int headingSize(int readerSize,int level) {
    int size=readerSize+(level==1?2:level==2?1:0);
    return size>2?2:size;
  }
  static int headingRows(int readerSize,int level) {
    return headingSize(readerSize,level)>readerSize?2:1;
  }
  template<class Measure>
  bool layout(Text source,bool isMarkdown,int width,Measure measure,int pageRows=0,bool rich=true) {
    return layoutStyled(std::move(source),isMarkdown,width,measure,pageRows,rich,0,
                        [&](char c,int){return measure(c);});
  }
  template<class Measure,class HeadingMeasure>
  bool layoutStyled(Text source,bool isMarkdown,int width,Measure measure,int pageRows,bool rich,
                    int readerSize,HeadingMeasure measureHeading,const Text& documentPath={}) {
    using namespace markdown;
    stripBom(source);
    body.clear(); starts.clear(); styles.clear(); headingLevels.clear(); pictures.clear(); grid.clear();
    if(width<1 || source.size()>32768) return false;
    auto write=[&](Text row,Kind kind,int inset=0) {
      for(const auto& part:wrap(latin(row),width-inset,measure)) if(!add(part,kind)) return false;
      return true;
    };
    auto writeHeading=[&](const Text& row,int level) {
      int size=headingSize(readerSize,level), span=headingRows(readerSize,level);
      for(const auto& part:wrap(latin(row),width,[&](char c){return measureHeading(c,size);})) {
        // Keep each enlarged line intact when using the page-arrow controls.
        if(span==2 && pageRows>=2 && int(starts.size()%pageRows)==pageRows-1 &&
           !add("",Paragraph)) return false;
        if(!add(part,Heading,level)) return false;
        if(span==2 && !add("",Paragraph)) return false;
      }
      return true;
    };
    if(!isMarkdown) {
      size_t pos=0;
      while(pos<source.size()) if(!write(rowAt(source,pos),Paragraph)) return false;
      return !starts.empty();
    }
    std::vector<Text> headings;
    bool ok=parse(std::move(source),[&](const Block& b) {
      if(b.kind==Image) {
        Text caption=b.text.empty()?"Illustration":b.text;
        if(!rich || pageRows<3) return write("[Image: "+caption+"]",Paragraph);
        if(pictures.size()>=64) return write("[Image: "+caption+"]",Paragraph);
        int rows=pageRows/2+1, remaining=pageRows-int(starts.size()%pageRows);
        if(remaining<=rows) for(int i=0;i<remaining;++i) if(!add("",Paragraph)) return false;
        pictures.push_back({body.size(),b.path,lines(),rows});
        for(int i=0;i<rows;++i) if(!add("",Paragraph)) return false;
        return write(caption,Paragraph);
      }
      if(b.kind==TableHead || b.kind==TableRow) {
        if(b.kind==TableHead) headings=b.cells;
        int count=int(b.cells.size()), cellWidth=width/count;
        if(!rich || count>3 || cellWidth<measure('M')*6+8) {
          if(b.kind==TableHead) {
            Text labels;
            for(const auto& cell:b.cells) {if(!labels.empty()) labels+=" | ";labels+=readable(cell);}
            return rich?writeHeading(labels,3):write(labels,Paragraph);
          }
          for(int i=0;i<count;++i) {
            Text label=readable(headings[i]);
            if(!write(label+": "+readable(b.cells[i]),rich?Quote:Paragraph,rich?12:0)) return false;
          }
          return add("",Paragraph);
        }
        std::vector<std::vector<Text>> columns;
        size_t height=1;
        for(auto& cell:b.cells) {
          columns.push_back(wrap(latin(readable(cell)),cellWidth-8,measure));
          if(columns.back().size()>height) height=columns.back().size();
        }
        for(size_t y=0;y<height;++y) {
          GridLine line{lines(),{}};
          for(auto& column:columns) line.cells.push_back(y<column.size()?column[y]:Text{});
          if(!add("",b.kind)) return false;
          grid.push_back(std::move(line));
        }
        return true;
      }
      Kind style=rich?b.kind:Paragraph;
      Text row=b.kind==Code?b.text:readable(b.text);
      if(b.kind==Bullet) row="- "+row;
      if(b.kind==Quote && !rich) row="> "+row;
      if(b.kind==Rule) row=rich?"":"---";
      if(b.kind==FlowArrow) row="v";
      if(style==Heading) return writeHeading(row,b.level);
      int inset=rich && (style==Quote || style==Code || style==FlowNode)?16:0;
      return write(row,style,inset);
    },documentPath);
    return ok && !starts.empty();
  }
  int lines() const { return int(starts.size()); }
  markdown::Kind style(int number) const { return styles[number]; }
  int headingLevel(int number) const { return headingLevels[number]; }
  Text line(size_t number) const {
    size_t end=number+1<starts.size()?starts[number+1]:body.size();
    return body.substr(starts[number],end-starts[number]-1);
  }
};
}
