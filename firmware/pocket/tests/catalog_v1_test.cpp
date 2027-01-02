// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/CatalogV1.h"
#include "../src/modular/services/Portal.h"
#include "../src/modular/services/Document.h"
#include "../src/modular/core/Navigation.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>

using namespace pocket;
static Text base;
static bool read(const Text& file,Text& data) {
  std::ifstream input(base+file,std::ios::binary);
  if(!input) return false;
  data.assign(std::istreambuf_iterator<char>(input),{});
  return !data.empty()&&data.size()<=32768;
}
static Text readRequired(const Text& path) {Text t;assert(read(path,t));return t;}
int main(int argc,char** argv) {
  assert(argc==2);
  base=argv[1];
  Text p=readRequired("/PrepperCache/pack.csv"), c=readRequired("/PrepperCache/categories.csv"),
       d=readRequired("/PrepperCache/documents.csv"),error;
  Library lib;
  assert(loadCatalogV1(p,c,d,lib,error) && lib.v1 && error.empty());
  assert(lib.categories.size()==4&&lib.roots.size()==2);
  int field=lib.categoryIndex("field"),notes=lib.categoryIndex("notes"),prepare=lib.categoryIndex("prepare");
  assert(lib.roots[0]==size_t(prepare) && lib.roots[1]==size_t(field));
  assert(lib.children[field].size()==2&&lib.children[field][0]==size_t(notes));
  const auto* kit=lib.document("kit"),*note=lib.document("note-template");
  assert(kit && note && kit->title=="Equipment checklist, personal");
  assert(lib.markdown(*kit)&&!lib.markdown(*note));
  assert(lib.documentPath(*kit)=="/PrepperCache/content/prepare/kit.md");
  assert(lib.sourcePath(*kit)=="/PrepperCache/sources/demo.md");
  assert(sharedPath(lib,"/article/kit")==lib.documentPath(*kit));
  assert(sharedPath(lib,"/source/kit")==lib.sourcePath(*kit));
  assert(sharedPath(lib,"/source/../demo").empty());
  assert(sharedPath(lib,"/article/../kit").empty());
  assert(!triageAvailable(lib));
  assert(sharedCatalog(lib).find("triage\troot")==Text::npos);
  // A migrated pack must have all guide IDs, not just the legacy pack ID.
  Library migrated=lib;
  migrated.packId="legacy-local";
  assert(!triageAvailable(migrated));
  for(const auto& node:TRIAGE) for(int i=0;i<node.n;++i) {
    if(const char* id=guideId(node.o[i].to)) {
      if(migrated.document(id)) continue;
      Entry guide{};
      guide.id=id;guide.format="md";guide.path="content/guide/"+guide.id+".md";
      migrated.articles[0].push_back(guide);
    }
  }
  assert(triageAvailable(migrated));
  assert(sharedCatalog(migrated).find("triage\troot")!=Text::npos);
  migrated.packId="other-pack";
  assert(!triageAvailable(migrated));
  assert(sharedCatalog(migrated).find("triage\troot")==Text::npos);
  migrated.packId="legacy-local";
  migrated.articles[0].back().format="epub";
  assert(!triageAvailable(migrated));
  migrated.articles[0].pop_back();
  assert(!triageAvailable(migrated));
  assert(triageAvailable(Library{}));
  Library oldPets;
  assert(oldPets.append(Library::Categories,"goodboy\tGood Boy\t#8B5E3C"));
  assert(oldPets.categories[0].title=="Pets" && oldPets.categories[0].icon=="pets");
  assert(oldPets.append(Library::Articles,"dog-guide\tgoodboy\tDog guide"));
  assert(oldPets.document("dog-guide"));
  Text legacyPack="schema_version,pack_id,pack_version,title,region,language\n"
                  "1,legacy-local,1.0,Local,,\n";
  Text oldCategories="id,parent_id,title,sort_order,icon,color\n"
                     "goodboy,,Good Boy,0,goodboy,#8B5E3C\n";
  Text oldDocuments="id,category_id,title,path,format,sort_order,tags,source_id,review_status\n"
                    "dog-guide,goodboy,Dog guide,content/goodboy/guide.md,md,0,,,\n";
  assert(loadCatalogV1(legacyPack,oldCategories,oldDocuments,oldPets,error));
  assert(oldPets.categories[0].title=="Pets" && oldPets.categories[0].icon=="pets");
  assert(oldPets.documentPath(*oldPets.document("dog-guide"))=="/PrepperCache/content/goodboy/guide.md");

  assert(sharedCatalog(lib).find("category\tnotes\t#66cc77\tField Notes\tfield\tnotes")!=Text::npos);
  assert(sharedCatalog(lib).find("kit;inventory")!=Text::npos);
  for(const auto& group:lib.articles) for(const auto& entry:group) {
    Text data=readRequired(lib.documentPath(entry)),html;
    Document doc;
    assert(doc.layoutStyled(data,lib.markdown(entry),220,[](char){return 8;},11,true,0,[](char,int size){return 8+size*4;},lib.documentPath(entry)));
    if(lib.markdown(entry)) assert(markdown::html(data,entry.id,true,html,lib.documentPath(entry)));
    assert(readRequired(lib.sourcePath(entry)).find("Demonstration")!=Text::npos);
  }
  assert(imagePath("![Photo](images/chart.jpg)",lib.documentPath(*kit))=="/PrepperCache/content/prepare/images/chart.jpg");
  assert(imagePath("![Photo](images/../secret.jpg)",lib.documentPath(*kit)).empty());
  assert(imagePath("![Photo](https://host/image.jpg)",lib.documentPath(*kit)).empty());
  assert(imagePath("![Photo](img/chart.jpg)")=="/wiki/img/chart.jpg");
  assert(imagePath("![Photo](../chart.jpg)").empty());
  Navigation nav; nav.enter(Screen::Articles,field);nav.enter(Screen::Articles,notes);nav.enter(Screen::Reader);nav.back();nav.back();
  assert(nav.current().screen==Screen::Articles && nav.current().question==field);
  // Parser rejects malformed, incomplete, duplicate and escaping paths without
  // replacing the caller's previously loaded catalog.
  auto bad=[&](Text pp,Text cc,Text dd){
    assert(!loadCatalogV1(pp,cc,dd,lib,error) && !error.empty());
    assert(lib.v1 && lib.document("kit"));
  };
  Text invalid=p;auto at=invalid.find("\n1,");invalid[at+1]='2';bad(invalid,c,d);
  invalid=c+"field,,Duplicate,1,,\n";bad(p,invalid,d);
  invalid=c;at=invalid.find("field,,");invalid.replace(at,7,"field,notes,");bad(p,invalid,d);
  invalid=c;at=invalid.find("notes,field,");invalid.replace(at,12,"notes,missing,");bad(p,invalid,d);
  bad(p,c,d+"kit,prepare,Duplicate,content/a.md,md,0,,,\n");
  bad(p,c,d+"bad,prepare,Escape,content/../private.md,md,0,,,\n");
  bad(p,c,d+"bad,prepare,Escape,/content/private.md,md,0,,,\n");
  bad(p,c,d+"bad,prepare,Wrong ext,content/file.txt,md,0,,,\n");
  bad(p,c,d+"bad,prepare,\"Unclosed,content/a.md,md,0,,,\n");
  bad(p,c,d+"bad,prepare,\"Multi\nline\",content/a.md,md,0,,,\n");
  bad(p,c,d+"bad,prepare,\"Bad\"suffix,content/a.md,md,0,,,\n");
  Library bom;
  assert(loadCatalogV1("\xef\xbb\xbf"+p,c,d,bom,error));
  std::vector<Text> cells;
  assert(csvRows("a,\"A \"\"quoted\"\" title\",\r\n",[&](const std::vector<Text>& row,unsigned){cells=row;return true;}));
  assert(cells.size()==3&&cells[1]=="A \"quoted\" title"&&cells[2].empty());
  printf("Catalog v1 sample: %zu categories, 3 documents; validation and route tests passed\n",lib.categories.size());
}
