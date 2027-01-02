// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/Document.h"
#include "../src/modular/ui/Layout.h"
#include "../src/modular/core/Navigation.h"
#include "../src/modular/services/Triage.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace pocket;

static void checkPack(const Text& root) {
  Library library;
  auto load = [&](const Text& path, Library::Table table) {
    std::ifstream input(root+path);
    assert(input);
    Text row;
    while (std::getline(input,row)) assert(library.append(table,row));
  };
  load("/wiki/categories.tsv", Library::Categories);
  load("/wiki/catalog.tsv", Library::Articles);
  load("/library/catalog.tsv", Library::Books);
  int total = 0;
  auto check = [&](const Text& path, bool markdown) {
    std::ifstream input(root+path);
    assert(input);
    Text data((std::istreambuf_iterator<char>(input)), {});
    assert(data.size() <= 32768);
    for (int width : {220,300}) {
      Document doc;
      assert(doc.layout(data,markdown,width,[](char){ return 9; }));
      for (int i=0; i<doc.lines(); ++i) assert(doc.line(i).size()*9 <= unsigned(width));
    }
    ++total;
  };
  for (const auto& group : library.articles)
    for (const auto& article : group) check("/wiki/articles/"+article.id+".md",true);
  for (const auto& book : library.books)
    for (unsigned i=1; i<=book.count; ++i) {
      char name[16];
      snprintf(name,sizeof(name),"/%04u.txt",i);
      check("/library/"+book.id+name,false);
    }
  printf("%zu categories, %zu books, %d text files checked at both widths\n",
         library.categories.size(), library.books.size(), total);
}
int main(int argc, char** argv) {
  Navigation nav;
  assert(!nav.turn(-1,3) && nav.turn(1,3));
  nav.enter(Screen::Books);
  nav.enter(Screen::Parts);
  assert(nav.turn(1,2) && !nav.turn(1,2));
  nav.enter(Screen::Reader);
  nav.back();
  assert(nav.current().page==1);
  nav.back(); nav.back(); nav.back();
  assert(nav.current().screen==Screen::Home && nav.current().page==1);
  nav.enter(Screen::Triage);
  for (auto id:{"person","hurt","fall"}) nav.enter(Screen::Triage,questionIndex(id));
  nav.enter(Screen::Reader);
  assert(nav.turn(1,3));
  nav.enter(Screen::Picture);
  assert(nav.current().screen==Screen::Picture);
  nav.back();
  assert(nav.current().screen==Screen::Reader && nav.current().page==1);
  for (auto id:{"fall","hurt","person","root"}) {
    nav.back();
    assert(nav.current().screen==Screen::Triage && nav.current().question==questionIndex(id));
  }
  nav.home();
  assert(nav.current().screen==Screen::Home);
  nav.enter(Screen::Settings);
  nav.enter(Screen::About);
  nav.enter(Screen::WebsiteQR);
  nav.back();
  assert(nav.current().screen==Screen::About);
  nav.enter(Screen::Credits);
  nav.back();
  assert(nav.current().screen==Screen::About);
  nav.back();
  assert(nav.current().screen==Screen::Settings);
  nav.home();
  Idle idle;
  assert(!idle.update(120000,false,false) && idle.asleep());
  assert(!idle.update(120001,true,false) && !idle.asleep());
  assert(!idle.update(120002,true,false));
  assert(idle.update(120003,false,false));
  assert(idle.update(240003,false,true));
  for (Layout l : {Layout{240,320}, Layout{320,480}}) {
    assert(l.aboutStatHeight()>=18);
    assert(l.aboutStatsTop()+8*l.aboutStatHeight()<=l.reloadY());
    assert(l.reloadY()<l.bottom());
    int actionY=(l.reloadY()+l.bottom())/2;
    assert(l.aboutActionAt(l.width/4,actionY)==Layout::AboutWebsite);
    assert(l.aboutActionAt(3*l.width/4,actionY)==Layout::AboutReload);
    assert(l.aboutActionAt(l.width/2,actionY)==Layout::AboutNone);
    assert(l.aboutActionAt(l.width/4,l.reloadY()-1)==Layout::AboutNone);
    assert(l.aboutActionAt(l.width/4,l.bottom())==Layout::AboutNone);
    assert(l.qrSize(29,l.bottom()-l.top()-47)>=148);
    // A version 4 join code needs 33 modules plus four quiet modules on each side.
    int available=l.wifiDetailsTop()-l.wifiQrTop();
    int side=l.qrSize(33,available);
    assert(side%41==0 && side<=available && side>=123);
    assert(l.wifiQrAt(l.width/2,l.wifiQrTop()+available/2));
    assert(!l.wifiQrAt(0,l.wifiQrTop()));
    assert(!l.wifiQrAt(l.width/2,l.wifiDetailsTop()));
    int addressTop=l.wifiDetailsTop()+2*l.wifiRowHeight();
    assert(!l.wifiAddressAt(addressTop-1) && l.wifiAddressAt(addressTop));
    assert(l.wifiAddressAt(l.bottom()-l.wifiRowHeight()-1));
    assert(!l.wifiAddressAt(l.bottom()-l.wifiRowHeight()));
    for (int r=0; r<l.rows(); ++r)
      assert(l.rowAt(l.top()+r*l.rowHeight()+12)==r);
    assert(l.rowAt(l.bottom()-1)==-1 && l.rowAt(l.bottom())==-1);
    for (int size=0;size<3;++size) {
      assert(l.textRows(size)>0);
      assert(l.top()+l.textRows(size)*l.lineHeight(size)+8<=l.bottom());
      if (size) assert(l.textRows(size)<l.textRows(size-1));
    }
  }
  Library lib;
  assert(lib.append(Library::Categories,"\xef\xbb\xbf" "water\tWater\t#123456\r"));
  assert(lib.append(Library::Articles,"test\twater\tWater test"));
  assert(!lib.append(Library::Articles,"../test\twater\tBad"));
  assert(!lib.append(Library::Books,"bad\tTitle\t-1"));
  assert(lib.categories.front().count==1);
  Document doc;
  auto size=[](char){return 1;};
  assert(doc.layout("\xef\xbb\xbf---\r\ntitle: A\r\n---\r\n**Hello** world",true,6,size));
  assert(doc.lines()==2 && doc.line(0)=="Hello " && doc.line(1)=="world");
  assert(!doc.layout("---\nmissing header close",true,40,size));
  assert(doc.layout(Text(1800,'\n')+"end",false,30,size));
  assert(doc.line(1800)=="end");
  assert(imagePath("![Example](img/test_1.jpg)")=="/wiki/img/test_1.jpg");
  assert(imagePath("![X](img/../private.jpg)").empty());
  assert(imagePath("![X](https://example.org/x.jpg)").empty());
  for (int rows:{7,9,11,12,15,17}) {
    assert(doc.layout("![A](img/a.jpg)\n![B](img/b.jpg)\nAfter",true,16,size,rows));
    assert(doc.pictures.size()==2 && doc.line(0).empty());
    for (int i=0;i<2;++i) {
      auto& pic=doc.pictures[i];
      assert(pic.line==rows*i && doc.line(pic.line+pic.rows)==(i?"B":"A"));
    }
    assert(doc.line(doc.lines()-1)=="After");
  }
  assert(doc.layout("Book",false,16,size,7) && doc.pictures.empty());
  Box area{0,0,240,276};
  auto fit=area.fit(600,400);
  assert(fit.x==0 && fit.y==58 && fit.w==240 && fit.h==160);
  assert(fit.contains(0,58) && !fit.contains(240,58) && !fit.contains(0,218));
  if (argc==2) checkPack(argv[1]);
}
