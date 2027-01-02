// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
// Exercise the embedded browser script without a network or physical Pocket.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const source=fs.readFileSync(path.join(__dirname,'../../../firmware/pocket/src/modular/services/PortalMapPage.h'),'utf8')
  .split('<script>')[1].split('</script>')[0];
const requests=[],elements=new Map();
let strokes=0;
const ctx=new Proxy({}, {get(target,key){
  if(key==='measureText')return text=>({width:text.length*7});
  if(key==='stroke')return ()=>strokes++;
  return target[key]??(()=>{});
}});
function element(){return {append(){},addEventListener(){},setPointerCapture(){},clientWidth:320,clientHeight:360,
  getContext:()=>ctx,textContent:'',value:'1'};}
const document={querySelector(id){if(!elements.has(id))elements.set(id,element());return elements.get(id);},createElement:element};
const bytes=Uint8Array.from([80,67,86,49,6,1,2,0,0,0,0,0,0,16,0,16,65]).buffer;
const index=Uint8Array.from([80,67,86,50,6,0,0,0]).buffer;
const sandbox=vm.createContext({document,TextDecoder,Uint8Array,DataView,addEventListener(){},
  fetch:async url=>{requests.push(url);return url==='/map/manifest'?
    {ok:true,text:async()=>'PCV3 45.6 -122.5 15 9 15'}:
    {ok:true,arrayBuffer:async()=>url.split('/').length===6?index:bytes};}});
vm.runInContext(source,sandbox);
const settle=()=>new Promise(resolve=>setImmediate(resolve));
(async()=>{
  await settle();await settle();
  assert.match(elements.get('#status').textContent,/Zoom 15/);
  assert.ok(strokes>0);
  assert.ok(requests.some(x=>x.startsWith('/map/tile/15/')));
  assert.ok(requests.some(x=>x.split('/').length===7&&x.endsWith('/5')));
  assert.equal(vm.runInContext('[...cache.values()].find(Boolean).features.length',sandbox),6);
  elements.get('#plus').onclick();
  await settle();await settle();
  assert.match(elements.get('#status').textContent,/Zoom 16 \(source 15\)/);
  assert.ok(!requests.some(x=>x.startsWith('/map/tile/16/')));
  elements.get('#mode').value='0';elements.get('#mode').onchange();
  assert.equal(vm.runInContext('visible.has(7)',sandbox),false);
  sandbox.fetch=async url=>({ok:true,arrayBuffer:async()=>bytes});
  const legacy=await vm.runInContext("loadTile('15/1/2')",sandbox);
  assert.equal(legacy.features.length,1);
  assert.equal(legacy.incomplete,false);
  sandbox.fetch=async url=>url.endsWith('/2/3')?{ok:false,status:404}:
    {ok:true,arrayBuffer:async()=>url.split('/').length===6?index:bytes};
  const partial=await vm.runInContext("loadTile('15/1/2')",sandbox);
  assert.equal(partial.features.length,5);
  assert.equal(partial.incomplete,true);
  sandbox.fetch=async()=>({ok:true,arrayBuffer:async()=>Uint8Array.from([80,67,86,50,1,4,0,0]).buffer});
  await assert.rejects(vm.runInContext("loadTile('15/1/2')",sandbox),/Invalid chunk index/);
  sandbox.bad=Uint8Array.from([80,67,86,49,6,1]).buffer;
  assert.throws(()=>vm.runInContext('decode(bad)',sandbox),/Truncated tile/);
  console.log('Browser vector map render/overzoom/layer checks passed');
})().catch(error=>{console.error(error);process.exitCode=1});
