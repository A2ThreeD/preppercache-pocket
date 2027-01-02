// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/Document.h"
#include "../src/modular/services/MarkdownHtml.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace pocket;

int main(int argc,char** argv) {
  const Text sample=
    "\xef\xbb\xbf---\r\ntitle: Sample\r\n---\r\n"
    "# Heading\n**Strong** and *emphasis* and `code`\n"
    "> Important note\n- Item\n1. First\n---\n"
    "| Item | Detail |\n| --- | :---: |\n| Battery | A long value to wrap across lines |\n"
    "![Caption](img/sample.jpeg)\n"
    "```mermaid\nflowchart TD\nA[Start] --> B[Inspect]\nB --> C[Finish]\n```\n"
    "```mermaid\nflowchart TD\nA --> B\nA --> C\n```\n"
    "```text\n![Not an image](img/no.jpg)\n**literal**\n```\n"
    "<script>alert(1)</script>\n";
  Text html,plain;
  assert(markdown::html(sample,"sample",true,html));
  assert(html.find("<h2>Heading</h2>")!=Text::npos);
  assert(html.find("<strong>Strong</strong>")!=Text::npos);
  assert(html.find("<em>emphasis</em>")!=Text::npos);
  assert(html.find("<code>code</code>")!=Text::npos);
  assert(html.find("<table><thead>")!=Text::npos);
  assert(html.find("<th>Item</th>")!=Text::npos);
  assert(html.find("<td>Battery</td>")!=Text::npos);
  assert(html.find("src=\"/image/sample/0\"")!=Text::npos);
  assert(html.find("/image/sample/1")==Text::npos);
  assert(html.find("<div class=\"flow-node\">Inspect</div>")!=Text::npos);
  assert(html.find("Diagram source (unsupported flowchart)")!=Text::npos);
  assert(html.find("**literal**")!=Text::npos);
  assert(html.find("<script>")==Text::npos);
  assert(html.find("&lt;script&gt;")!=Text::npos);
  assert(markdown::html(sample,"sample",false,plain));
  assert(plain.find("<table>")==Text::npos && plain.find("<img")==Text::npos);
  assert(plain.find("Item | Detail")!=Text::npos && plain.find("[Image: Caption]")!=Text::npos);
  assert(markdown::readable("literal ** marker")=="literal ** marker");
  assert(markdown::cells("| a\\|b | c |")[0]=="a|b");
  assert(!markdown::html(sample,"../sample",true,html));
  assert(!markdown::html("---\nmissing","sample",true,html));

  for(int width:{220,300}) for(int advance:{8,12,16}) {
    auto measure=[=](char){return advance;};
    Document doc;
    assert(doc.layout(sample,true,width,measure,9,true));
    assert(doc.pictures.size()==1);
    assert(!doc.grid.empty());
    bool node=false,arrow=false,heading=false,code=false;
    for(int i=0;i<doc.lines();++i) {
      node|=doc.style(i)==markdown::FlowNode;
      arrow|=doc.style(i)==markdown::FlowArrow;
      heading|=doc.style(i)==markdown::Heading;
      code|=doc.style(i)==markdown::Code;
    }
    assert(node&&arrow&&heading&&code);
    for(const auto& line:doc.grid)
      for(const auto& cell:line.cells)
        assert(cell.size()*advance<=unsigned(width/line.cells.size()-8));
    assert(doc.layout(sample,true,width,measure,9,false));
    assert(doc.grid.empty() && doc.pictures.empty());
    for(int i=0;i<doc.lines();++i) assert(doc.style(i)==markdown::Paragraph);
    assert(doc.layout("| A | B | C | D |\n| --- | --- | --- | --- |\n| 1 | 2 | 3 | 4 |",true,width,measure,9,true));
    assert(doc.grid.empty());
    Text all;
    for(int i=0;i<doc.lines();++i) all+=doc.line(i);
    assert(all.find("D: 4")!=Text::npos);
  }
  // The renderer must receive the precise heading level and wrap using the
  // enlarged bold face, not the narrower body measure.
  for(int readerSize=0;readerSize<3;++readerSize) {
    for(int width:{220,300}) {
      Document doc;
      auto bodyMeasure=[](char){return 8;};
      auto boldMeasure=[](char,int size){return 10+size*5;};
      Text text="one\ntwo\nthree\nfour\n# Title with a very long line of words to wrap\n## Section\n### Topic\n#### Detail\nText";
      assert(doc.layoutStyled(text,true,width,bodyMeasure,5,true,readerSize,boldMeasure));
      bool found[5]={};
      for(int i=0;i<doc.lines();++i) {
        int level=doc.headingLevel(i);
        if(doc.style(i)!=markdown::Heading) {assert(level==0);continue;}
        assert(level>=1&&level<=4);
        found[level]=true;
        int size=Document::headingSize(readerSize,level);
        assert(size>=readerSize&&size<=2);
        assert(doc.line(i).size()*boldMeasure('M',size)<=unsigned(width));
        if(Document::headingRows(readerSize,level)==2) {
          assert(i%5!=4);
          assert(i+1<doc.lines()&&doc.style(i+1)==markdown::Paragraph&&doc.line(i+1).empty());
        }
      }
      for(int i=1;i<=4;++i) assert(found[i]);
      assert(doc.layoutStyled(text,true,width,bodyMeasure,5,false,readerSize,boldMeasure));
      for(int i=0;i<doc.lines();++i) assert(doc.style(i)==markdown::Paragraph&&doc.headingLevel(i)==0);
    }
  }
  if(argc==2) {
    std::ifstream input(argv[1]);
    Text source((std::istreambuf_iterator<char>(input)),{});
    assert(!source.empty() && markdown::html(source,"demo",true,html));
  }
}
