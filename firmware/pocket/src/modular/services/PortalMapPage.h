// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
namespace pocket {
static const char portalMapPage[]=R"MAP(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Offline Maps | PrepperCache Pocket</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#151b21;color:#f4f8fa;font:16px system-ui,sans-serif}
main{max-width:1100px;margin:auto;padding:14px}header{display:flex;align-items:center;justify-content:space-between;gap:12px}
a{color:#72ceff}h1{font-size:1.4rem;margin:12px 0}button,select{font:inherit;color:inherit;background:#212a33;border:1px solid #54616b;padding:10px;border-radius:6px}
.controls{display:flex;gap:8px;flex-wrap:wrap;margin:8px 0}button{cursor:pointer;min-width:44px}
canvas{width:100%;height:clamp(300px,65vh,740px);background:#e7ebd5;display:block;touch-action:none;border:1px solid #54616b;border-radius:7px}
details{margin:12px 0}label{display:inline-block;margin:6px 12px 6px 0}p{margin:8px 0}#status{font-size:.9rem;color:#b7c7d2}
</style>
<main><header><a href="/">‹ Library</a><span>PrepperCache Pocket</span></header>
<h1>Offline maps</h1>
<div class="controls"><select id="mode" aria-label="Map mode"><option value="1">Topographic</option><option value="0">Street</option><option value="2">Outdoor</option></select>
<button id="minus" aria-label="Zoom out">−</button><button id="plus" aria-label="Zoom in">+</button><button id="reset">Reset view</button></div>
<canvas id="map" aria-label="Offline vector map; drag to pan, use plus and minus to zoom"></canvas>
<p id="status" role="status">Loading map pack…</p><details><summary>Map layers</summary><div id="layers"></div></details>
<p><a href="/map/attribution">Map attribution</a> · <small>Experimental vector map. Trail and terrain coverage depends on installed data.</small></p>
</main>
<script>
// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
const canvas=document.querySelector('#map'),ctx=canvas.getContext('2d'),status=document.querySelector('#status');
const mode=document.querySelector('#mode'),plus=document.querySelector('#plus'),minus=document.querySelector('#minus');
const names=['','Land boundaries','Buildings','Water','Main roads','Local roads','Trails','Contours','Points'];
const colors=['','#638d58','#9a8e72','#328cc7','#b37b31','#675f54','#81532f','#a89e75','#347a46'];
const presets=[[1,2,3,4,5,6,8],[1,2,3,4,5,6,7,8],[1,3,4,5,6,7,8]];
let visible=new Set(presets[1]),pack=null,zoom=0,center=[0,0],drag=null,fetching=false;
const cache=new Map(),checks=[];
for(let i=1;i<names.length;i++){
  const label=document.createElement('label'),input=document.createElement('input');
  input.type='checkbox';input.checked=visible.has(i);checks[i]=input;
  input.onchange=()=>{input.checked?visible.add(i):visible.delete(i);paint()};
  label.append(input,names[i]);document.querySelector('#layers').append(label);
}
mode.onchange=()=>{visible=new Set(presets[Number(mode.value)]);checks.forEach((c,i)=>c.checked=visible.has(i));paint()};
const clamp=(v,a,b)=>Math.min(b,Math.max(a,v));
function project(lat,lon,z){const n=256*2**z,r=clamp(lat,-85.05112878,85.05112878)*Math.PI/180;
  return [clamp((lon+180)/360*n,0,n-1),clamp((1-Math.asinh(Math.tan(r))/Math.PI)*n/2,0,n-1)]}
function unproject(x,y,z){const n=256*2**z;return [Math.atan(Math.sinh(Math.PI*(1-2*clamp(y,0,n-1)/n)))*180/Math.PI,clamp(x,0,n-1)/n*360-180]}
function decode(buffer){
  const b=new Uint8Array(buffer),v=new DataView(buffer),result=[];
  if(b.length<4||b.length>32768||b[0]!==80||b[1]!==67||b[2]!==86||b[3]!==49)throw Error('Invalid tile');
  for(let p=4;p<b.length;){
    if(p+4>b.length)throw Error('Truncated tile');
    const kind=b[p],len=b[p+1],n=v.getUint16(p+2,true);p+=4;
    if(kind<1||kind>8||len>80||n<(kind===8?1:2)||(kind===8&&n!==1)||p+n*4+len>b.length)throw Error('Invalid feature');
    const points=[];
    for(let i=0;i<n;i++,p+=4){const x=v.getUint16(p,true),y=v.getUint16(p+2,true);if(x>4096||y>4096)throw Error('Invalid point');points.push([x,y])}
    result.push({kind,points,name:new TextDecoder().decode(b.subarray(p,p+len))});p+=len;
  }
  return result;
}
async function loadTile(key){
  const url='/map/tile/'+key,r=await fetch(url);
  if(r.status===404)return null;
  if(!r.ok)throw Error('Read failed');
  const buffer=await r.arrayBuffer(),b=new Uint8Array(buffer);
  if(b.length!==8||b[0]!==80||b[1]!==67||b[2]!==86||b[3]!==50)
    return {features:decode(buffer),bytes:b.length,incomplete:false};
  const count=new DataView(buffer).getUint32(4,true);
  if(count<2||count>1024)throw Error('Invalid chunk index');
  const result={features:[],bytes:8,incomplete:false};
  for(let part=0;part<count;part++){
    try{
      const r=await fetch(url+'/'+part);
      if(!r.ok)throw Error('Chunk unavailable');
      const data=await r.arrayBuffer();
      result.features.push(...decode(data));result.bytes+=data.byteLength;
    }catch{result.incomplete=true}
  }
  return result;
}
function tiles(){
  if(!pack)return [];
  const z=Math.min(zoom,pack.high),n=2**z,span=256*2**(zoom-z);
  const left=center[0]-canvas.width/2,top=center[1]-canvas.height/2,items=[];
  for(let y=Math.floor(top/span);y<=Math.floor((top+canvas.height-1)/span);y++)
    for(let x=Math.floor(left/span);x<=Math.floor((left+canvas.width-1)/span);x++)
      if(x>=0&&y>=0&&x<n&&y<n)items.push({key:z+'/'+x+'/'+y,x:x*span-left,y:y*span-top,span});
  return items;
}
function paint(){
  if(!pack)return;
  ctx.fillStyle='#e7ebd5';ctx.fillRect(0,0,canvas.width,canvas.height);
  let found=0,missing=0,loading=0;const labels=[];
  for(const t of tiles()){
    if(!cache.has(t.key)){loading++;continue}
    const tile=cache.get(t.key);if(!tile){missing++;continue}found++;if(tile.incomplete)missing++;
    const features=tile.features;
    const scale=t.span/4096;
    for(const f of features){
      if(!visible.has(f.kind)||(f.kind===2&&zoom<15)||((f.kind===6||f.kind===7)&&zoom<12)||(f.kind===8&&zoom<13))continue;
      ctx.strokeStyle=ctx.fillStyle=colors[f.kind];ctx.lineWidth=f.kind===4?2.1:f.kind===6?1.5:1;
      const point=p=>[t.x+p[0]*scale,t.y+p[1]*scale];
      ctx.beginPath();
      if(f.kind===8){const [x,y]=point(f.points[0]);ctx.arc(x,y,3,0,2*Math.PI);ctx.fill()}
      else{f.points.forEach((p,i)=>{const [x,y]=point(p);i?ctx.lineTo(x,y):ctx.moveTo(x,y)});ctx.stroke()}
      if(f.name&&zoom>=16&&[4,5,6,7,8].includes(f.kind)){const [x,y]=point(f.points[Math.floor(f.points.length/2)]);if(x>12&&x<canvas.width-12&&y>14&&y<canvas.height-12)labels.push({x,y,name:f.name})}
    }
  }
  ctx.font='12px system-ui';ctx.textAlign='center';const used=[];
  for(const l of labels){const half=Math.min(90,ctx.measureText(l.name).width/2);
    if(used.some(a=>Math.abs(a.x-l.x)<a.half+half+5&&Math.abs(a.y-l.y)<15))continue;
    used.push({...l,half});ctx.lineWidth=3;ctx.strokeStyle='#f5f5e8';ctx.strokeText(l.name,l.x,l.y-4,180);ctx.fillStyle='#223328';ctx.fillText(l.name,l.x,l.y-4,180)}
  const [lat,lon]=unproject(...center,zoom),meters=40075016.69*Math.cos(lat*Math.PI/180)/(256*2**zoom);
  const desired=meters*80,power=10**Math.floor(Math.log10(desired)),length=[1,2,5,10].map(i=>i*power).find(x=>x>=desired);
  ctx.fillStyle='#223328';ctx.fillRect(12,canvas.height-18,length/meters,2);
  ctx.textAlign='left';ctx.fillText(length>=1000?length/1000+' km':length+' m',12,canvas.height-23);
  status.textContent=(loading?'Loading map… · ':!found?'Outside coverage or tiles unavailable · ':missing?'Partial coverage · ':'')+
    lat.toFixed(5)+', '+lon.toFixed(5)+' · Zoom '+zoom+(zoom>pack.high?' (source '+pack.high+')':'');
  plus.disabled=zoom>=20;minus.disabled=zoom<=pack.low;
}
async function refresh(){
  paint();if(fetching||!pack)return;fetching=true;
  try{
    while(true){
      const t=tiles().find(t=>!cache.has(t.key));if(!t)break;
      try{cache.set(t.key,await loadTile(t.key))}
      catch{cache.set(t.key,null)}
      // Keep a bounded cache while retaining currently visible tiles.
      const keys=new Set(tiles().map(t=>t.key));
      let byteCount=0;for(const v of cache.values())byteCount+=v?.bytes||0;
      for(const [k,v] of cache){
        if(cache.size<=96&&byteCount<=8*1024*1024)break;
        if(!keys.has(k)){cache.delete(k);byteCount-=v?.bytes||0}
      }
      paint();
    }
  }finally{fetching=false;paint()}
}
function resize(){canvas.width=Math.min(1200,Math.max(1,Math.round(canvas.clientWidth)));canvas.height=Math.min(800,Math.max(1,Math.round(canvas.clientHeight)));refresh()}
function change(delta){if(!pack)return;const next=clamp(zoom+delta,pack.low,20);const scale=2**(next-zoom);center=center.map(x=>x*scale);zoom=next;refresh()}
plus.onclick=()=>change(1);minus.onclick=()=>change(-1);
document.querySelector('#reset').onclick=()=>{if(pack){cache.clear();zoom=pack.start;center=project(pack.lat,pack.lon,zoom);refresh()}};
canvas.onpointerdown=e=>{if(!pack||drag)return;canvas.setPointerCapture(e.pointerId);drag={id:e.pointerId,x:e.clientX,y:e.clientY}};
canvas.onpointermove=e=>{if(!drag||drag.id!==e.pointerId)return;
  center[0]=clamp(center[0]-(e.clientX-drag.x)*canvas.width/canvas.clientWidth,0,256*2**zoom-1);
  center[1]=clamp(center[1]-(e.clientY-drag.y)*canvas.height/canvas.clientHeight,0,256*2**zoom-1);
  drag.x=e.clientX;drag.y=e.clientY;paint()};
canvas.onpointerup=canvas.onpointercancel=e=>{if(drag?.id===e.pointerId){drag=null;refresh()}};
canvas.addEventListener('wheel',e=>{e.preventDefault();change(e.deltaY<0?1:-1)},{passive:false});
addEventListener('resize',resize);
(async()=>{try{
  const r=await fetch('/map/manifest');if(!r.ok)throw Error();
  const [magic,...values]=(await r.text()).trim().split(/\s+/),[lat,lon,start,low,high]=values.map(Number);
  if(!['PCV1','PCV2','PCV3'].includes(magic)||values.length!==5||!values.every(v=>Number.isFinite(Number(v)))||Math.abs(lat)>85.05112878||Math.abs(lon)>180||
     ![start,low,high].every(Number.isInteger)||low<0||low>high||high>16||start<low||start>20)throw Error();
  pack={lat,lon,start,low,high};zoom=start;center=project(lat,lon,zoom);resize();
}catch{status.textContent='No valid vector map pack. Install maps/vector on the microSD card.';plus.disabled=minus.disabled=true}})();
</script></html>)MAP";
}
