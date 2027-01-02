// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/modular/services/Portal.h"
#include "../src/modular/services/CatalogV1.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <signal.h>
using namespace pocket;

static Library lib;

static Text root;
static bool load(const Text& path,Text& data) {
  if (root.empty()) {
    if(path=="/maps/vector/manifest.txt") {data="PCV1 45.6 -122.5 15 9 15\n";return true;}
    if(path=="/maps/vector/15/1/2.pcv") {data=Text("PCV1",4)+Text("\x06\x00\x02\x00\x00\x00\x00\x00\x00\x10\x00\x10",12);return true;}
    if(path=="/maps/vector/15/1/5.pcv") {data=Text("PCV2",4)+Text("\x02\x00\x00\x00",4);return true;}
    if(path=="/maps/vector/15/1/5.0.pcv") {data=Text("PCV1",4);return true;}
    if(path=="/maps/vector/15/1/5.1.pcv") {data=Text("PCV2",4)+Text("\x02\x00\x00\x00",4);return true;}
    if(path=="/maps/vector/15/1/3.pcv") {data="bad tile";return true;}
    data="test document";
    return path=="/wiki/articles/kit.md";
  }
  std::ifstream input(root+path);
  data.assign(std::istreambuf_iterator<char>(input),{});
  return !data.empty() && data.size()<=32768;
}
static Text request(Text data) {
  int pair[2];
  assert(socketpair(AF_UNIX,SOCK_STREAM,0,pair)==0);
  int fd=pair[0];
  Portal::Peer peer;
  peer.fd=pair[1];
  assert(fcntl(peer.fd,F_SETFL,O_NONBLOCK)==0);
  assert(send(fd,data.data(),data.size(),0)==ssize_t(data.size()));
  Text out;
  for (unsigned i=0;i<500;++i) {
    if (peer.fd>=0) peer.poll(i*10,lib,load);
    char buffer[4096];
    int n=recv(fd,buffer,sizeof(buffer),MSG_DONTWAIT);
    if (!n) break;
    if (n>0) out.append(buffer,n);

  }
  close(fd);
  return out;
}
int main(int argc,char** argv) {
  signal(SIGPIPE,SIG_IGN);

  auto get=[](Text path){ return request("GET "+path+" HTTP/1.1\r\nHost: localhost\r\n\r\n"); };
  if(argc==1) {
    assert(get("/maps").find("Offline maps")!=Text::npos);
    assert(get("/map/manifest").find("PCV1 45.6 -122.5")!=Text::npos);
    Text tile=get("/map/tile/15/1/2");
    assert(tile.find("Content-Type: application/octet-stream")!=Text::npos);
    assert(tile.substr(tile.find("\r\n\r\n")+4).size()==16);
    assert(get("/map/tile/15/1/3").find("503 Service Unavailable")!=Text::npos);
    assert(get("/map/tile/15/1/5").find("PCV2")!=Text::npos);
    assert(get("/map/tile/15/1/5/0").find("PCV1")!=Text::npos);
    assert(get("/map/tile/15/1/5/1").find("503 Service Unavailable")!=Text::npos);
    assert(get("/map/tile/15/1/5/2").find("404 Not Found")!=Text::npos);
    assert(get("/map/tile/15/1/5/1024").find("404 Not Found")!=Text::npos);
    for(auto bad:{"/map/tile/15/1/4","/map/tile/15/../2","/map/../private","/map/tile/15/01/2"})
      assert(get(bad).find("404 Not Found")!=Text::npos);
  }
  if (argc>=2) {
    root=argv[1];
    if(argc==3 && (Text(argv[2])=="--v1" || Text(argv[2])=="--v1-triage")) {
      Text pack,categories,documents,error;
      assert(load("/PrepperCache/pack.csv",pack));
      assert(load("/PrepperCache/categories.csv",categories));
      assert(load("/PrepperCache/documents.csv",documents));
      assert(loadCatalogV1(pack,categories,documents,lib,error));
      if(Text(argv[2])=="--v1-triage") {
        assert(lib.packId=="legacy-local" && triageAvailable(lib));
        Text catalog=get("/catalog");
        assert(catalog.find("triage\troot")!=Text::npos);
        assert(catalog.find("category\tpets\t#8b5e3c\tPets\t\tpets")!=Text::npos);
        int pets=lib.categoryIndex("pets");
        assert(pets>=0 && lib.articles[pets].size()==7);
        for(const auto& doc:lib.articles[pets])
          assert(get("/article/"+doc.id).find("200 OK")!=Text::npos);
        unsigned questions=0,links=0;
        for(const auto& node:TRIAGE) {
          assert(catalog.find("triage\t"+Text(node.id)+"\t")!=Text::npos);
          ++questions;
          for(int i=0;i<node.n;++i) {
            const char* target=node.o[i].to;
            if(const char* id=guideId(target)) {
              Text route="/article/"+Text(id),original;
              assert(catalog.find(route.substr(1))!=Text::npos);
              assert(load("/wiki/articles/"+Text(id)+".md",original));
              Text response=get(route);
              assert(response.find("200 OK")!=Text::npos);
              assert(response.substr(response.find("\r\n\r\n")+4)==original);
              assert(get("/render/"+Text(id)).find("200 OK")!=Text::npos);
              ++links;
            } else {
              assert(questionIndex(target)>=0);
              assert(catalog.find("triage/"+Text(target))!=Text::npos);
            }
          }
        }
        printf("Migrated Triage: %u questions, %u guide links verified against original article bytes\n",questions,links);
        return 0;
      }
      assert(get("/catalog").find("pack\tpocket-demo")!=Text::npos);
      assert(get("/catalog").find("triage\troot")==Text::npos);
      assert(get("/catalog").find("kit;inventory")!=Text::npos);
      assert(get("/render/kit").find("<h2>Personal equipment checklist</h2>")!=Text::npos);
      assert(get("/article/note-template").find("FIELD NOTE")!=Text::npos);
      assert(get("/source/kit").find("Sample content provenance")!=Text::npos);
      for(auto path:{"/article/../kit","/source/../demo","/source/demo","/image/kit/0","/article/unlisted"})
        assert(get(path).find("404 Not Found")!=Text::npos);
      puts("Catalog v1 portal HTTP tests passed");
      return 0;
    }
    auto table=[](Library::Table t,const char* path){
      std::ifstream file(root+path);
      assert(file);
      Text row;
      while (getline(file,row)) assert(lib.append(t,row));
    };
    table(Library::Categories,"/wiki/categories.tsv");
    table(Library::Articles,"/wiki/catalog.tsv");
    table(Library::Books,"/library/catalog.tsv");
    if (argc==3) {
      Text reply=get(argv[2]);
      assert(reply.find("200 OK")!=Text::npos);
      Text payload=reply.substr(reply.find("\r\n\r\n")+4);
      fwrite(payload.data(),1,payload.size(),stdout);
      return 0;
    }
    int images=0;
    for (auto& group:lib.articles) for (auto& article:group) {
      Text response=get("/article/"+article.id);
      assert(response.find("200 OK")!=Text::npos);
      assert(get("/render/"+article.id).find("200 OK")!=Text::npos);
      assert(get("/plain/"+article.id).find("200 OK")!=Text::npos);
      int ordinal=0;
      for (size_t pos=0;pos<response.size();) {
        auto end=response.find('\n',pos);
        Text line=response.substr(pos,end-pos);
        if (!line.empty() && line.back()=='\r') line.pop_back();
        Text file=imagePath(line);
        if (!file.empty()) {
          Text expected;
          assert(load(file,expected));
          Text reply=get("/image/"+article.id+"/"+std::to_string(ordinal++));
          assert(reply.find("Content-Type: image/jpeg")!=Text::npos);
          assert(reply.substr(reply.find("\r\n\r\n")+4)==expected);
          ++images;
        }
        if (end==Text::npos) break;
        pos=end+1;
      }
    }
    printf("%d article images checked byte for byte\n",images);
    for (const auto& node:TRIAGE) for (int i=0;i<node.n;i++) {
      auto target=node.o[i].to;
      if (auto id=guideId(target)) assert(!sharedPath(lib,"/article/"+Text(id)).empty());
      else assert(questionIndex(target)>=0);
    }
    for (auto& book:lib.books) for (unsigned i=1;i<=book.count;++i)
      assert(get("/book/"+book.id+"/"+std::to_string(i)).find("200 OK")!=Text::npos);
    return 0;
  }
  assert(lib.append(Library::Categories,"basic\tBasics\t#112233"));
  assert(lib.append(Library::Articles,"kit\tbasic\tKit"));
  assert(lib.append(Library::Books,"manual\tGuide\t12"));
  assert(sharedPath(lib,"/book/manual/12")=="/library/manual/0012.txt");
  assert(get("/").find("PrepperCache Pocket")!=Text::npos);
  assert(get("/catalog").find("article\tkit\tbasic\tKit")!=Text::npos);
  assert(get("/article/kit").find("test document")!=Text::npos);
  assert(get("/render/kit").find("<p>test document</p>")!=Text::npos);
  assert(get("/plain/kit").find("test document\n")!=Text::npos);
  assert(get("/render/../kit").find("404 Not Found")!=Text::npos);
  assert(get("/plain/other").find("404 Not Found")!=Text::npos);
  assert(get("/catalog").find("triage\troot")!=Text::npos);
  for (auto path:{"/image/kit/0","/image/../0","/image/kit/../","/image/kit/-1","/maps/points","/settings","/book/manual/13","/book/manual/0",
                  "/article/other","/article/kit?x","/article/../kit"})
    assert(get(path).find("404 Not Found")!=Text::npos);
  Text failure=get("/book/manual/1");
  assert(failure.find("503 Service")!=Text::npos && failure.find("test document")==Text::npos);
  assert(request("POST / HTTP/1.1\r\n\r\n").find("405 ")!=Text::npos);
  assert(request(Text(2048,'a')).find("431 ")!=Text::npos);
  assert(request("GET /").empty());
}
