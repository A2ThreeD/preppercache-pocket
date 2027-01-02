// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Illustration.h"
#include <utility>

namespace pocket {
namespace markdown {
enum Kind { Paragraph, Heading, Bullet, Numbered, Quote, Code, Rule, Image, TableHead, TableRow, FlowNode, FlowArrow };
struct Block {
  Kind kind;
  Text text, path;
  std::vector<Text> cells;
  int level=0;
  Block(Kind k,Text t={}) : kind(k),text(std::move(t)) {}
};
inline Text trim(const Text& s) {
  auto a=s.find_first_not_of(" \t\r"), b=s.find_last_not_of(" \t\r");
  return a==Text::npos?Text{}:s.substr(a,b-a+1);
}
inline Text rowAt(const Text& source,size_t& pos) {
  auto end=source.find('\n',pos);
  Text row=source.substr(pos,end-pos);
  pos=end==Text::npos?source.size():end+1;
  if (!row.empty() && row.back()=='\r') row.pop_back();
  return row;
}
// Small inline grammar: only paired delimiters; unmatched punctuation stays visible.
// A callback allows the portal to preserve emphasis and the LCD to use readable text.
template<class Emit>
void inlineText(const Text& s,Emit emit) {
  size_t start=0;
  for(size_t i=0;i<s.size();) {
    const char* marker=nullptr;
    int n=0;
    if(s.compare(i,2,"**")==0 || s.compare(i,2,"__")==0) { n=2; marker="strong"; }
    else if(s[i]=='`') { n=1; marker="code"; }
    else if(s[i]=='*' && (i==0 || s[i-1]==' ' || s[i-1]=='(')) { n=1; marker="em"; }
    if(n) {
      auto end=s.find(s.substr(i,n),i+n);
      if(end!=Text::npos && end>i+n && s[i+n]!=' ') {
        if(i>start) emit(s.substr(start,i-start),nullptr);
        emit(s.substr(i+n,end-i-n),marker);
        i=start=end+n; continue;
      }
    }
    ++i;
  }
  if(start<s.size()) emit(s.substr(start),nullptr);
}
inline Text readable(const Text& s) {
  Text result;
  inlineText(s,[&](const Text& part,const char*){result+=part;});
  return result;
}
inline std::vector<Text> cells(const Text& row) {
  Text s=trim(row);
  if(s.find('|')==Text::npos) return {};
  if(s.front()=='|') s.erase(0,1);
  if(!s.empty() && s.back()=='|' && (s.size()<2 || s[s.size()-2]!='\\')) s.pop_back();
  std::vector<Text> out;
  Text cell;
  for(size_t i=0;i<s.size();++i) {
    if(s[i]=='\\' && i+1<s.size() && s[i+1]=='|') {cell+='|'; ++i;}
    else if(s[i]=='|') {
      if(out.size()>=15) return {}; // Wider tables remain readable source.
      out.push_back(trim(cell)); cell.clear();
    }
    else cell+=s[i];
  }
  out.push_back(trim(cell));
  return out;
}
inline bool separator(const std::vector<Text>& row,size_t count) {
  if(count<2 || row.size()!=count) return false;
  for(Text s:row) {
    if(!s.empty() && s.front()==':') s.erase(0,1);
    if(!s.empty() && s.back()==':') s.pop_back();
    if(s.size()<3 || s.find_first_not_of('-')!=Text::npos) return false;
  }
  return true;
}
// Original, bounded Mermaid subset: a single directed chain, optionally split
// into adjacent edges on multiple lines. Reject branches, styles and other syntax.
inline bool flow(const Text& source,std::vector<Text>& labels) {
  size_t pos=0;
  Text declaration=trim(rowAt(source,pos));
  if(declaration!="flowchart TD" && declaration!="flowchart TB" &&
     declaration!="flowchart LR" && declaration!="graph TD" &&
     declaration!="graph TB" && declaration!="graph LR") return false;
  std::vector<Text> ids;
  while(pos<source.size()) {
    Text row=trim(rowAt(source,pos));
    if(row.empty()) continue;
    size_t i=0;
    bool first=true;
    for(;;) {
      while(i<row.size() && row[i]==' ') ++i;
      size_t begin=i;
      while(i<row.size() && ((row[i]>='a' && row[i]<='z') || (row[i]>='A' && row[i]<='Z') ||
            (row[i]>='0' && row[i]<='9') || row[i]=='_')) ++i;
      if(begin==i) return false;
      Text id=row.substr(begin,i-begin), label=id;
      bool explicitLabel=false;
      if(i<row.size() && row[i]=='[') {
        auto end=row.find(']',i+1);
        if(end==Text::npos) return false;
        label=row.substr(i+1,end-i-1); i=end+1; explicitLabel=true;
        if(label.size()>=2 && label.front()=='"' && label.back()=='"') label=label.substr(1,label.size()-2);
        if(label.empty() || label.find_first_of("[]<>")!=Text::npos) return false;
      }
      if(first && !ids.empty()) {
        if(id!=ids.back() || (explicitLabel && label!=labels.back())) return false;
      } else {
        for(const auto& previous:ids) if(previous==id) return false;
        if(ids.size()>=24) return false;
        ids.push_back(id); labels.push_back(label);
      }
      while(i<row.size() && row[i]==' ') ++i;
      if(i==row.size()) { if(first) return false; break; }
      if(row.compare(i,3,"-->")!=0) return false;
      i+=3; first=false;
    }
  }
  return labels.size()>=2;
}
// Walk one block at a time; no retained parse tree or external parser dependency.
template<class Emit>
bool parse(Text source,Emit emit,const Text& document={}) {
  stripBom(source);
  size_t pos=0;
  if(source.compare(0,4,"---\n")==0 || source.compare(0,5,"---\r\n")==0) {
    rowAt(source,pos);
    bool closed=false;
    while(pos<source.size()) if(rowAt(source,pos)=="---") {closed=true;break;}
    if(!closed) return false;
  }
  size_t columns=0;
  while(pos<source.size()) {
    Text row=rowAt(source,pos), s=trim(row);
    if(s.compare(0,3,"```")==0) {
      columns=0;
      Text lang=trim(s.substr(3)), code;
      bool closed=false;
      while(pos<source.size()) {
        Text line=rowAt(source,pos);
        if(trim(line)=="```") {closed=true; break;}
        code+=line+"\n";
      }
      std::vector<Text> labels;
      if(closed && lang=="mermaid" && flow(code,labels)) {
        for(size_t i=0;i<labels.size();++i) {
          if(i && !emit(Block(FlowArrow,"v"))) return false;
          if(!emit(Block(FlowNode,labels[i]))) return false;
        }
      } else {
        if(lang=="mermaid" && !emit(Block(Quote,"Diagram source (unsupported flowchart)"))) return false;
        size_t off=0;
        while(off<code.size()) if(!emit(Block(Code,rowAt(code,off)))) return false;
      }
      continue;
    }
    auto values=cells(row);
    if(columns && values.size()==columns) {
      Block b(TableRow); b.cells=std::move(values); if(!emit(b)) return false; continue;
    }
    columns=0;
    if(values.size()>=2 && pos<source.size()) {
      size_t next=pos;
      if(separator(cells(rowAt(source,next)),values.size())) {
        columns=values.size(); pos=next;
        Block b(TableHead); b.cells=std::move(values); if(!emit(b)) return false; continue;
      }
    }
    Text path=imagePath(s,document);
    if(!path.empty()) {
      Block b(Image,s.substr(2,s.find("](")-2)); b.path=path;
      if(!emit(b)) return false;
      continue;
    }
    size_t n=s.find_first_not_of('#');
    if(n>=1 && n<=6 && n<s.size() && s[n]==' ') {
      Block b(Heading,trim(s.substr(n+1))); b.level=int(n);
      if(!emit(b)) return false;
    } else if(s=="---" || s=="***" || s=="___") {if(!emit(Block(Rule))) return false;}
    else if(s.compare(0,2,"> ")==0) {if(!emit(Block(Quote,s.substr(2)))) return false;}
    else if(s.compare(0,2,"- ")==0 || s.compare(0,2,"* ")==0 || s.compare(0,2,"+ ")==0) {
      if(!emit(Block(Bullet,s.substr(2)))) return false;
    } else {
      auto dot=s.find(". ");
      if(dot!=Text::npos && dot>0 && s.substr(0,dot).find_first_not_of("0123456789")==Text::npos) {
        if(!emit(Block(Numbered,s))) return false;
      } else if(!emit(Block(Paragraph,row))) return false;
    }
  }
  return true;
}
}
}
