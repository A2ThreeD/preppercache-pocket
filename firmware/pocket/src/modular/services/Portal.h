// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include "MarkdownHtml.h"
#include "Triage.h"
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include "PortalPage.h"
#include "PortalMapPage.h"
#include "VectorMap.h"

namespace pocket {
inline Text sharedPath(const Library& lib, const Text& route) {
  if (route.compare(0,9,"/article/")==0) {
    const auto* entry=lib.document(route.substr(9));
    if(entry && (!lib.v1 || entry->format!="epub")) return lib.documentPath(*entry);
  }
  if(route.compare(0,8,"/source/")==0) {
    const auto* entry=lib.document(route.substr(8));
    if(entry) return lib.sourcePath(*entry);
  }
  if (route.compare(0,6,"/book/")==0) {
    auto slash=route.find('/',6);
    if (slash==Text::npos) return {};
    Text part=route.substr(slash+1);
    if (part.empty() || part.size()>4 || part[0]=='0' ||
        part.find_first_not_of("0123456789")!=Text::npos) return {};
    unsigned number=atoi(part.c_str());
    for (const auto& book : lib.books) {
      if (number<=book.count && route.substr(6,slash-6)==book.id && validId(book.id)) {
        char suffix[16];
        snprintf(suffix,sizeof(suffix),"/%04u.txt",number);
        return "/library/"+book.id+suffix;
      }
    }
  }
  return {};
}

// Resolve an illustration by article and ordinal, never by a caller-supplied SD path.
inline Text articlePicture(const Library& lib,const Text& route,bool (*read)(const Text&,Text&)) {
  auto slash=route.find('/',7);
  if (slash==Text::npos) return {};
  Text index=route.substr(slash+1);
  if (index.empty() || index.size()>2 || index.find_first_not_of("0123456789")!=Text::npos) return {};
  int wanted=atoi(index.c_str());
  Text id=route.substr(7,slash-7);
  const auto* entry=lib.document(id);
  if(!entry || !lib.markdown(*entry)) return {};
  Text path=sharedPath(lib,"/article/"+id),article;
  if (path.empty() || !read(path,article)) return {};
  Text result;
  markdown::parse(std::move(article),[&](const markdown::Block& b){
    if(b.kind==markdown::Image && wanted--==0) { result=b.path; return false; }
    return true;
  },lib.v1?path:Text{});
  return result;
}

inline Text sharedCatalog(const Library& lib) {
  Text out;
  if(lib.v1) out+="pack\t"+lib.packId+"\t"+lib.packVersion+"\t"+lib.packTitle+"\n";
  if(!lib.warning.empty()) out+="warning\tinvalid\t-\t"+lib.warning+"\n";
  if(triageAvailable(lib)) for (const auto& node:TRIAGE) {
    out+="triage\t"+Text(node.id)+"\t-\t"+node.q;
    for (int i=0;i<node.n;++i) {
      auto& opt=node.o[i];
      const char* id=guideId(opt.to);
      out+="\t"+Text(opt.label)+"\t"+(id?"article/"+Text(id):"triage/"+Text(opt.to));
    }
    out+="\n";
  }
  char color[10];
  for (size_t i=0;i<lib.categories.size();++i) {
    const auto& c=lib.categories[i];
    snprintf(color,sizeof(color),"#%06x",c.color);
    out+="category\t"+c.id+"\t"+color+"\t"+c.title+"\t"+c.parent+"\t"+c.icon+"\n";
    for (const auto& a:lib.articles[i])
      out+="article\t"+a.id+"\t"+c.id+"\t"+a.title+"\t"+(lib.v1?a.format:"md")+"\t"+a.tags+"\t"+a.source+"\t"+a.review+"\n";
  }
  for (const auto& b:lib.books) {
    char count[12];
    snprintf(count,sizeof(count),"%u",b.count);
    out+="book\t"+b.id+"\t"+count+"\t"+b.title+"\n";
  }
  return out;
}

// Keep all SD access on the UI loop. Each poll does at most one read or send per peer.
class Portal {
  int listener=-1;
public:
  struct Peer {
    int fd=-1;
    uint32_t started=0;
    char request[2049];
    size_t used=0, sent=0;
    Text header, body;
    void reset() {
      if (fd>=0) close(fd);
      fd=-1;
      used=sent=0;
      header.clear();
      Text().swap(body);
    }
    void reply(const char* status, bool html=false,bool image=false,bool binary=false) {
      char buffer[512];
      snprintf(buffer,sizeof(buffer),
        "HTTP/1.1 %s\r\nConnection: close\r\nCache-Control: no-store\r\n"
        "Content-Type: %s\r\nContent-Length: %u\r\n"
        "X-Content-Type-Options: nosniff\r\nContent-Security-Policy: default-src 'none'; "
        "connect-src 'self'; img-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; "
        "base-uri 'none'; frame-ancestors 'none'\r\n\r\n",
        status,binary?"application/octet-stream":image?"image/jpeg":html?"text/html; charset=utf-8":"text/plain; charset=utf-8",unsigned(body.size()));
      header=buffer;
    }
    void poll(uint32_t now,const Library& lib,bool (*read)(const Text&,Text&)) {
      if (now-started >= (header.empty()?3000u:10000u)) return reset();
      if (!header.empty()) {
        bool first=sent<header.size();
        const Text& chunk=first?header:body;
        size_t offset=first?sent:sent-header.size();
        size_t n=chunk.size()-offset;
        int result=send(fd,chunk.data()+offset,n>2048?2048:n,0);
        if (result>0) sent+=result;
        else if (!result || (errno!=EAGAIN && errno!=EWOULDBLOCK)) return reset();
        if (sent==header.size()+body.size()) reset();
        return;
      }
      int got=recv(fd,request+used,sizeof(request)-1-used,0);
      if (got<0 && (errno==EAGAIN || errno==EWOULDBLOCK)) return;
      if (got<=0) return reset();
      if (memchr(request+used,0,got)) return reply("400 Bad Request");
      used+=got;
      request[used]=0;
      if (!strstr(request,"\r\n\r\n")) {
        if (used==sizeof(request)-1) reply("431 Request Header Fields Too Large");
        return;
      }
      if (strncmp(request,"GET ",4)) return reply("405 Method Not Allowed");
      char* end=strchr(request+4,' ');
      if (!end || end-request>132 ||
          (strncmp(end," HTTP/1.1\r\n",11) && strncmp(end," HTTP/1.0\r\n",11)))
        return reply("400 Bad Request");
      Text route(request+4,size_t(end-request-4));
      if (route=="/") {
        body=portalPage;
        return reply("200 OK",true);
      }
      if(route=="/maps") { body=portalMapPage;return reply("200 OK",true); }
      if(route.compare(0,5,"/map/")==0) {
        bool chunk=false;
        Text path=vectorPortalPath(route,&chunk);
        if(path.empty() || !read(path,body)) { body.clear();return reply("404 Not Found"); }
        if(route.compare(0,10,"/map/tile/")==0) {
          const auto* bytes=reinterpret_cast<const uint8_t*>(body.data());
          if(!vectorFeatures(bytes,body.size(),[](const VectorFeature&){}) &&
             (chunk || !vectorChunkCount(bytes,body.size()))) {
            body.clear();return reply("503 Service Unavailable");
          }
          return reply("200 OK",false,false,true);
        }
        return reply("200 OK");
      }
      if (route=="/catalog") body=sharedCatalog(lib);
      else {
        bool image=route.compare(0,7,"/image/")==0;
        bool rich=route.compare(0,8,"/render/")==0;
        bool plain=route.compare(0,7,"/plain/")==0;
        if(rich || plain) {
          Text id=route.substr(rich?8:7), source;
          Text article=sharedPath(lib,"/article/"+id);
          if(article.empty()) return reply("404 Not Found");
          if(!read(article,source)) return reply("503 Service Unavailable");
          const auto* entry=lib.document(id);
          if(entry && !lib.markdown(*entry)) body=markdown::escapeHtml(source);
          else if(!markdown::html(std::move(source),id,rich,body,lib.v1?article:Text{}))
            return reply("503 Service Unavailable");
          return reply("200 OK",true);
        }
        Text path=image?articlePicture(lib,route,read):sharedPath(lib,route);
        if (path.empty()) return reply("404 Not Found");
        if (!read(path,body)) {
          body.clear();
          return reply("503 Service Unavailable");
        }
        if (image) return reply("200 OK",false,true);
      }
      reply("200 OK");
    }
  };
private:
  Peer peers[2];
  static bool asyncSocket(int fd) {
    return fcntl(fd,F_SETFL,O_NONBLOCK)==0;
  }
public:
  bool begin(uint32_t address,uint16_t port=80) {
    stop();
    listener=socket(AF_INET,SOCK_STREAM,0);
    if (listener<0) return false;
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=address;
    addr.sin_port=htons(port);
    int reuse=1;
    setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
    if (!asyncSocket(listener) || bind(listener,(sockaddr*)&addr,sizeof(addr)) || listen(listener,3)) {
      stop();
      return false;
    }
    return true;
  }
  void stop() {
    for (auto& peer:peers) peer.reset();
    if (listener>=0) close(listener);
    listener=-1;
  }
  void poll(uint32_t now,const Library& lib,bool (*read)(const Text&,Text&)) {
    if (listener<0) return;
    for (auto& peer:peers) {
      if (peer.fd<0) {
        peer.fd=accept(listener,nullptr,nullptr);
        if (peer.fd<0) continue;
        if (!asyncSocket(peer.fd)) { peer.reset(); continue; }
        peer.started=now;
      }
      peer.poll(now,lib,read);
    }
  }
};
}
