// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
namespace pocket {
static const char portalPage[]=R"PAGE(<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0a151e">
<title>PrepperCache Pocket</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#151b21;color:#f4f8fa;font:17px/1.55 system-ui,sans-serif}
header{background:repeating-radial-gradient(ellipse at 95% 130%,transparent 0 17px,#38b6ff19 18px 19px,transparent 20px 26px),#0a151e;border-bottom:1px solid #40505d}
main,header div{max-width:760px;margin:auto;padding:20px}
header a{display:flex;align-items:center;gap:10px;color:white;font-size:21px;font-weight:750}
svg{width:44px;height:44px}
span,a{color:#72ceff;text-decoration:none}
h1{font-size:1.65rem;line-height:1.2;letter-spacing:-.03em}
h2{font-size:1.2rem;margin:1.6em 0 .4em}
input,.tile{background:#212a33;color:inherit;border:1px solid #40505d;border-radius:10px;padding:14px;font:inherit;width:100%}
input{margin-bottom:14px}
section{display:grid;gap:10px;grid-template-columns:repeat(auto-fit,minmax(min(100%,290px),1fr))}
.tile{display:flex;gap:10px;align-items:center;justify-content:space-between;border-left:5px solid var(--accent,#38b6ff);font-weight:600}
small{color:#b7c7d2;white-space:nowrap}
.tile:hover,:focus-visible{outline:2px solid #38b6ff}
article{overflow-wrap:anywhere;line-height:1.7}
article h2,article h3,article h4,article h5,article h6{color:#f4f8fa;line-height:1.25;margin:1.5em 0 .55em}
article h2{font-size:1.55rem;font-weight:750}
article h3{font-size:1.3rem;color:#72ceff;font-weight:700}
article h4{font-size:1.05rem;color:#72ceff;font-weight:700}
article h5,article h6{font-size:1rem;font-weight:700}
article blockquote{margin:1em 0;padding:.6em 1em;border-left:3px solid #72ceff}
article hr{border:0;border-top:1px solid #40505d;margin:1.5em 0}
article code,.md-code{font-family:ui-monospace,monospace;background:#212a33;padding:.15em .3em;border-radius:4px}
.md-code{margin:0;padding:.15em .8em;white-space:pre-wrap;overflow-wrap:anywhere}
.md-list{display:flex;align-items:baseline;gap:.65em;margin:.35em 0;padding-left:.5em}
.md-list span{color:#72ceff}
.md-number{padding-left:.5em}
.table-scroll{overflow:auto;margin:1.1em 0;border:1px solid #40505d;border-radius:8px}
article table{border-collapse:collapse;width:100%;font-size:.92em}
article th,article td{text-align:left;padding:.65em .8em;border:1px solid #40505d;vertical-align:top;min-width:85px}
article th{background:#283e50;color:#bfe8ff}
article tr:nth-child(even){background:#212a33}
.flow-node{margin:0 auto;padding:.6em 1em;text-align:center;border:1px solid #72ceff;border-radius:8px;background:#212a33;width:min(100%,320px)}
.flow-arrow{text-align:center;color:#72ceff;font-size:1.5em;line-height:1.4}
.reader-mode{display:flex;gap:4px;width:fit-content;margin:1em 0;padding:3px;border:1px solid #40505d;border-radius:8px}
.reader-mode button{border:0;padding:7px 12px;border-radius:5px;color:#b7c7d2;background:transparent;font:inherit;cursor:pointer}
.reader-mode button[aria-pressed=true]{background:#385369;color:white}
article.plain{white-space:pre-wrap}

p{margin:.65em 0}
nav{display:flex;justify-content:space-between;margin:24px 0}
figure{margin:18px 0}
figure button{display:block;background:none;border:0;padding:0;width:100%;cursor:zoom-in}
figure img{display:block;max-width:100%;max-height:48vh;margin:auto;border-radius:8px}
figcaption{font-size:.9rem;text-align:center;color:#b7c7d2}
dialog{width:100%;height:100%;max-width:none;max-height:none;background:#000;color:white;border:0;padding:0}
dialog[open]{display:flex;flex-direction:column}
dialog img{width:100%;flex:1;min-height:0;object-fit:contain}
dialog nav{margin:0;background:#212a33;padding:16px 24px}
dialog button{color:inherit;background:none;border:0;font:inherit}
</style>
<header><div><a href="#home">
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 360 360" width="360" height="360" role="img" aria-labelledby="title">
  <!--
    PrepperCache Pocket
    Copyright (c) 2026 Aaron Morris / A2ThreeD.
    SPDX-License-Identifier: MIT
  -->
  <title id="title">PrepperCache Pocket shield, case, and open book</title>
  <path fill="#fff" stroke="#000" stroke-width="15" stroke-linejoin="round"
        d="M180 22 305 66q9 3 9 14v95c0 72-43 119-134 164C89 294 46 247 46 175V80q0-11 9-14Z"/>
  <g transform="translate(180 171) scale(.81) translate(-180 -171)">
    <path fill="#000" d="M134 102V89q0-20 20-20h52q20 0 20 20v13h-14V90q0-7-7-7h-50q-7 0-7 7v12Z"/>
    <rect x="61" y="116" width="238" height="151" rx="25" fill="#000"/>
    <rect x="52" y="102" width="256" height="58" rx="15" fill="#fff" stroke="#000" stroke-width="10"/>
    <path fill="none" stroke="#000" stroke-width="7" stroke-linecap="round" d="M166 130h28"/>
    <g fill="#fff" stroke="#000" stroke-width="6">
      <rect x="84" y="135" width="33" height="37" rx="6"/>
      <rect x="243" y="135" width="33" height="37" rx="6"/>
    </g>
    <path stroke="#000" stroke-width="5" d="M93 153h15m144 0h15"/>
    <path fill="none" stroke="#fff" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"
          d="M118 194v40c24-2 43 1 62 13 19-12 38-15 62-13v-40"/>
    <path fill="#fff" d="M126 180c23-3 39 1 51 12v45c-15-10-32-14-51-12Zm108 0c-23-3-39 1-51 12v45c15-10 32-14 51-12Z"/>
  </g>
</svg>
<div style="margin:0;padding:0">PrepperCache <span>Pocket</span></div></a></div></header>
<nav style="max-width:760px;margin:12px auto;padding:0 20px"><a href="/maps">Offline maps ›</a></nav>
<main>Loading library…</main>
<script>
const main=document.querySelector('main');
function node(parent,tag,text=''){
  const el=document.createElement(tag);
  el.textContent=text;
  parent.append(el);
  return el;
}
function link(parent,text,target){
  const a=node(parent,'a',text);
  a.href='#'+target;
  return a;
}
function tile(parent,title,target,count,color,icon){
  const a=link(parent,title,target);
  if(icon==='pets'||icon==='goodboy'){
    const paw=document.createElement('span');
    paw.textContent='🐾 ';
    paw.setAttribute('aria-hidden','true');
    const label=document.createElement('span');
    label.style.color='inherit';
    label.append(paw,document.createTextNode(title));
    a.replaceChildren(label);
  }
  a.className='tile';
  if(color)a.style.setProperty('--accent',color);
  node(a,'small',count+' ›');
}
async function load(path){
  const response=await fetch(path);
  if(!response.ok)throw Error();
  return response.text();
}
function enlarge(img){
  const dialog=node(document.body,'dialog');
  const full=node(dialog,'img');
  full.src=img.src;
  full.alt=img.alt;
  full.onclick=()=>dialog.close();
  const bar=node(dialog,'nav');
  node(bar,'button','← Back').onclick=()=>dialog.close();
  link(bar,'⌂ Home','home').onclick=()=>dialog.close();
  dialog.onclose=()=>dialog.remove();
  dialog.showModal();
}
let richView=true;
try{richView=localStorage.getItem('pocketReaderView')!=='plain'}catch{}
async function reader(parent,id,version){
  const controls=node(parent,'div');
  controls.className='reader-mode';
  const rich=node(controls,'button','Rich view'),plain=node(controls,'button','Plain text');
  const article=node(parent,'article');
  let sequence=0;
  async function mode(value){
    richView=value;
    try{localStorage.setItem('pocketReaderView',value?'rich':'plain')}catch{}
    rich.setAttribute('aria-pressed',String(value));
    plain.setAttribute('aria-pressed',String(!value));
    const request=++sequence;
    article.textContent='Loading…';
    try{
      const content=await load((value?'/render/':'/plain/')+id);
      if(version!==revision||request!==sequence)return;
      article.className=value?'':'plain';
      // The server generates this fragment from escaped Markdown tokens.
      article.innerHTML=content;
      for(const img of article.querySelectorAll('figure img')){
        const button=img.parentElement;
        img.onerror=()=>{button.textContent='Image unavailable';button.disabled=true};
        button.onclick=()=>enlarge(img);
        if(img.complete&&!img.naturalWidth&&img.getAttribute('loading')!=='lazy')img.onerror();
      }
    }catch{
      if(version===revision&&request===sequence){
        article.textContent='Unable to render this document. ';
        const retry=node(article,'button','Retry');
        retry.onclick=()=>mode(value);
      }
    }
  }
  rich.onclick=()=>mode(true);
  plain.onclick=()=>mode(false);
  await mode(richView);
}
let catalog,revision=0;
async function render(){
  const version=++revision;
  main.textContent='Loading…';
  scrollTo(0,0);
  try{
    if(!catalog){
      const data=await load('/catalog');
      if(version!==revision)return;
      catalog=data.trimEnd().split('\n').map(row=>row.split('\t'));
    }
    const [type,id,part]=location.hash.slice(1).split('/');
    const entries=kind=>catalog.filter(r=>r[0]===kind);
    const articles=entries('article'),books=entries('book'),categories=entries('category');
    const entry=catalog.find(r=>r[0]===type&&r[1]===id);
    main.replaceChildren();
    if(!entry){
      node(main,'h1',entries('pack')[0]?.[3]||'Field library');
      const warning=entries('warning')[0];
      if(warning)node(main,'p','Catalog v1 unavailable: '+warning[3]);
      const search=node(main,'input');
      search.type='search';
      search.placeholder='Search titles and tags';
      search.setAttribute('aria-label',search.placeholder);
      const results=node(main,'div');
      function filter(){
        results.replaceChildren();
        const query=search.value.trim().toLowerCase();
        if(!query){
          node(results,'h2','Topics');
          const grid=node(results,'section');
          if(entries('triage').length)tile(grid,'Triage','triage/root','','#d92e42');
          for(const [,key,color,name,parent,icon] of categories)
            if(!parent)tile(grid,name,'category/'+key,articles.filter(a=>a[2]===key).length+categories.filter(c=>c[4]===key).length,color,icon||key);
        }
        for(const [label,items] of [['Articles',query?articles:[]],['Books',books]]){
          const matches=items.filter(r=>(r[3]+' '+(r[5]||'')).toLowerCase().includes(query));
          if(!matches.length)continue;
          node(results,'h2',label);
          const grid=node(results,'section');
          for(const [kind,key,n,name] of matches)
            tile(grid,name,kind+'/'+key,kind==='book'?n+' parts':'');
        }
        if(!results.childElementCount)results.textContent='No titles found.';
      }
      search.oninput=filter;
      filter();
      return;
    }
    if(type==='triage'){
      link(main,'‹ Library','home');
      node(main,'h1','Triage');
      node(main,'p',entry[3]);
      const options=node(main,'section');
      for(let i=4;i<entry.length;i+=2)tile(options,entry[i],entry[i+1],'','#d92e42');
      return;
    }
    const [,,value,title]=entry;
    const reading=type==='book'&&part;
    link(main,'‹ '+(reading?'All parts':type==='article'?'Topic':'Library'),
      reading?'book/'+id:type==='article'?'category/'+value:type==='category'&&entry[4]?'category/'+entry[4]:'home');
    node(main,'h1',title);
    if(type==='category'){
      const grid=node(main,'section');
      for(const [,key,color,name,parent,icon] of categories)
        if(parent===id)tile(grid,name,'category/'+key,articles.filter(a=>a[2]===key).length+categories.filter(c=>c[4]===key).length,color,icon||key);
      for(const [,key,group,name,format] of articles)
        if(group===id)tile(grid,name,'article/'+key,format==='epub'?'EPUB':'',value);
      if(!grid.childElementCount)node(main,'p','No documents in this category.');
    }else if(type==='book'&&!part){
      const grid=node(main,'section');
      for(let i=1;i<=+value;i++)tile(grid,'Part '+i,'book/'+id+'/'+i,'');
    }else{
      if(reading){
        const text=await load('/book/'+id+'/'+part);
        if(version!==revision)return;
        node(main,'small','Part '+part+' of '+value);
        node(main,'article',text).style.whiteSpace='pre-wrap';
        const nav=node(main,'nav');
        if(+part>1)link(nav,'‹ Previous','book/'+id+'/'+(+part-1));
        if(+part<+value)link(nav,'Next part ›','book/'+id+'/'+(+part+1));
      }else{
        const format=entry[4]||'md';
        if(format==='epub')node(main,'p','EPUB reading is not supported on this device yet.');
        else if(format==='txt'){
          const text=await load('/article/'+id);
          if(version!==revision)return;
          node(main,'article',text).style.whiteSpace='pre-wrap';
        }else await reader(main,id,version);
        if(version!==revision)return;
        if(entry[7])node(main,'p','Review status: '+entry[7]);
        if(entry[6]){
          const details=node(main,'details');
          node(details,'summary','Source: '+entry[6]);
          try{
            const source=await load('/source/'+id);
            if(version===revision)node(details,'article',source).style.whiteSpace='pre-wrap';
          }catch{if(version===revision)node(details,'p','Source record unavailable.');}
        }
      }
    }
  }catch{
    if(version!==revision)return;
    main.textContent='Unable to load. Check the Pocket hotspot and SD card. ';
    node(main,'button','Retry').onclick=()=>{catalog=null;render()};
    link(main,' Library','home');
  }
}
addEventListener('hashchange',render);
render();
</script></html>)PAGE";
}
