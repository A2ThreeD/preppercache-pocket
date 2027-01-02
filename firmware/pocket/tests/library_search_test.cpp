// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/LibrarySearch.h"
#include "../src/modular/services/CatalogV1.h"
#include "../src/modular/core/Navigation.h"
#include "../src/modular/core/MeshEditor.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace pocket;

static Text read(const Text& path) {
  std::ifstream file(path,std::ios::binary);
  assert(file);
  return Text(std::istreambuf_iterator<char>(file),{});
}
int main(int argc,char** argv) {
  Library lib;
  assert(lib.append(Library::Categories,"water\tWater\t#1F6FB2"));
  assert(lib.append(Library::Categories,"health\tHealth\t#AA1234"));
  assert(lib.append(Library::Articles,"filter\twater\tWater filters"));
  assert(lib.append(Library::Articles,"heat\thealth\tHeat illness"));
  assert(lib.append(Library::Articles,"source\twater\tFinding water"));
  lib.articles[1][0].tags="water filter hydration";
  auto hits=searchLibrary(lib,"  WATER   filter  ");
  assert(hits.size()==2 && hits[0].category==0 && hits[0].document==0 && hits[0].score==8);
  assert(hits[1].category==1 && hits[1].score==2);
  assert(searchLibrary(lib,"water water").size()==3);
  assert(searchLibrary(lib," WATER ").size()==3);
  assert(searchLibrary(lib,"hydration")[0].category==1);
  assert(searchLibrary(lib,"water absent").empty());
  assert(searchLibrary(lib," \t   ").empty());
  lib.v1=true;
  lib.articles[0][0].format="md";
  lib.articles[0][1].format="txt";
  lib.articles[1][0].format="epub";
  hits=searchLibrary(lib,"water");
  assert(hits.size()==2 && hits[0].document==0 && hits[1].document==1);

  // Search uses a separate draft and the existing touch/BLE keyboard.
  MeshEditor mesh,search;
  mesh.draft="Unsent mesh message";
  search.begin(false,"");
  for(char c:Text("water")) search.key(c);
  search.tap(Layout{240,320},130,Layout{240,320}.keyboardTop()+3*36+18);
  assert(search.value()=="water ");
  search.key(keyBackspace);
  assert(search.value()=="water" && mesh.draft=="Unsent mesh message");

  // Opening a reader and returning retains the result page and the input.
  Navigation nav;
  nav.enter(Screen::Search); nav.enter(Screen::SearchResults);
  assert(nav.turn(1,3));
  nav.enter(Screen::Reader);
  nav.back();
  assert(nav.current().screen==Screen::SearchResults && nav.current().page==1);
  nav.back();
  assert(nav.current().screen==Screen::Search && search.value()=="water");
  nav.back();assert(nav.current().screen==Screen::Home);

  if(argc==2) {
    Text root=argv[1],error;
    assert(loadCatalogV1(read(root+"/PrepperCache/pack.csv"),
        read(root+"/PrepperCache/categories.csv"),read(root+"/PrepperCache/documents.csv"),lib,error));
    hits=searchLibrary(lib,"water");
    assert(!hits.empty());
    for(const auto& hit:hits) {
      const auto& e=lib.articles[hit.category][hit.document];
      assert(!read(root+lib.documentPath(e)).empty());
    }
    auto books=searchLibrary(lib,"army survival manual");
    assert(books.size()==62);
    printf("Full migrated pack: %zu water matches, %zu manual sections via tags\n",hits.size(),books.size());
  }
  puts("Library search tests passed");
}
