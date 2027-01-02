// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "Markdown.h"

namespace pocket {
namespace markdown {
inline Text escapeHtml(const Text& source) {
  Text out;
  for(char c:source) {
    switch(c) {
      case '&': out+="&amp;"; break;
      case '<': out+="&lt;"; break;
      case '>': out+="&gt;"; break;
      case '"': out+="&quot;"; break;
      case '\'': out+="&#39;"; break;
      default: out+=c;
    }
  }
  return out;
}
inline Text inlineHtml(const Text& source) {
  Text html;
  inlineText(source,[&](const Text& text,const char* tag) {
    if(tag) html+="<"+Text(tag)+">";
    html+=escapeHtml(text);
    if(tag) html+="</"+Text(tag)+">";
  });
  return html;
}
inline bool html(Text source,const Text& id,bool rich,Text& out,const Text& documentPath={}) {
  out.clear();
  if(!validId(id) || source.size()>32768) return false;
  bool table=false;
  unsigned ordinal=0;
  auto closeTable=[&](){if(table){out+="</tbody></table></div>";table=false;}};
  bool ok=parse(std::move(source),[&](const Block& b) {
    if(b.kind!=TableRow) closeTable();
    if(!rich) {
      Text line=b.kind==Code?b.text:readable(b.text);
      if(b.kind==Image) line="[Image: "+line+"]";
      else if(b.kind==Bullet) line="- "+line;
      else if(b.kind==Quote) line="> "+line;
      else if(b.kind==Rule) line="---";
      else if(b.kind==TableHead || b.kind==TableRow) {
        for(size_t i=0;i<b.cells.size();++i) {if(i) line+=" | ";line+=readable(b.cells[i]);}
      }
      out+=escapeHtml(line)+"\n";
      return out.size()<=131072;
    }
    Text content=b.kind==Code?escapeHtml(b.text):inlineHtml(b.text);
    switch(b.kind) {
      case Heading: {
        int level=b.level<6?b.level+1:6;
        Text tag="h"+std::to_string(level);
        out+="<"+tag+">"+content+"</"+tag+">"; break;
      }
      case Paragraph: if(!content.empty()) out+="<p>"+content+"</p>"; break;
      case Quote: out+="<blockquote>"+content+"</blockquote>"; break;
      case Bullet: out+="<div class=\"md-list\"><span>•</span><div>"+content+"</div></div>"; break;
      case Numbered: out+="<p class=\"md-number\">"+content+"</p>"; break;
      case Code: out+="<pre class=\"md-code\">"+content+"</pre>"; break;
      case Rule: out+="<hr>"; break;
      case FlowNode: out+="<div class=\"flow-node\">"+content+"</div>"; break;
      case FlowArrow: out+="<div class=\"flow-arrow\" aria-label=\"then\">↓</div>"; break;
      case Image: {
        Text alt=escapeHtml(b.text.empty()?"Illustration":b.text);
        if(ordinal<100) out+="<figure><button type=\"button\"><img loading=\"lazy\" alt=\""+alt+
          "\" src=\"/image/"+id+"/"+std::to_string(ordinal)+"\"></button><figcaption>"+alt+"</figcaption></figure>";
        else out+="<p>[Image: "+alt+"]</p>";
        ++ordinal; break;
      }
      case TableHead:
      case TableRow: {
        bool head=b.kind==TableHead;
        if(head) {out+="<div class=\"table-scroll\"><table><thead>"; table=true;}
        out+="<tr>";
        Text tag=head?"th":"td";
        for(const auto& cell:b.cells) out+="<"+tag+">"+inlineHtml(cell)+"</"+tag+">";
        out+="</tr>";
        if(head) out+="</thead><tbody>";
        break;
      }
    }
    return out.size()<=131072;
  },documentPath);
  closeTable();
  if(!ok || out.size()>131072) {out.clear();return false;}
  return true;
}
}
}
