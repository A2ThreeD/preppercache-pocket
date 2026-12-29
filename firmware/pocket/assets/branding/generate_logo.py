# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
import struct,zlib
from pathlib import Path
root = Path(__file__).resolve().parents[2]
src=(root / 'assets/branding/preppercache-pocket-eink.png').read_bytes()
assert src[:8] == b'\x89PNG\r\n\x1a\n'
pos=8; idat=b''
while pos<len(src):
    n,kind=struct.unpack_from('>I4s',src,pos)
    data=src[pos+8:pos+8+n]
    if kind==b'IHDR':
        width,height,depth,color,compression,filtering,interlace=struct.unpack('>IIBBBBB',data)
        assert (depth,color,compression,filtering,interlace)==(1,0,0,0,0)
    if kind==b'IDAT':idat+=data
    pos+=12+n
raw=zlib.decompress(idat); stride=(width+7)//8; rows=[]; prior=bytearray(stride)
def paeth(a,b,c):
    p=a+b-c
    d=(abs(p-a),abs(p-b),abs(p-c))
    return (a,b,c)[d.index(min(d))]
for y in range(height):
    f=raw[y*(stride+1)]; r=bytearray(raw[y*(stride+1)+1:(y+1)*(stride+1)])
    for x in range(stride):
        a=r[x-1] if x else 0; b=prior[x]; c=prior[x-1] if x else 0
        r[x]=(r[x]+[0,a,b,(a+b)//2,paeth(a,b,c)][f])&255
    rows.append([not bool(r[x//8]&(128>>(x%8))) for x in range(width)])
    prior=r
xs=[];ys=[]
for y,row in enumerate(rows):
    for x,ink in enumerate(row):
        if ink:xs.append(x);ys.append(y)
left,right,top,bottom=min(xs),max(xs)+1,min(ys),max(ys)+1
w,h=right-left,bottom-top
print('Logo source bounds:',left,top,right,bottom)
# Area coverage downsampling, preserve the complete original wordmark.
def pack(outw):
    outh=round(outw*h/w)
    pixels=[]
    for y in range(outh):
        y0=top+y*h//outh;y1=top+max((y+1)*h//outh,y*h//outh+1)
        for x in range(outw):
            x0=left+x*w//outw;x1=left+max((x+1)*w//outw,x*w//outw+1)
            n=sum(sum(rows[sy][x0:x1]) for sy in range(y0,y1))
            pixels.append(n*2 >= (x1-x0)*(y1-y0))
    assert outw%8==0
    buf=bytes(sum(int(pixels[i+j])<<(7-j) for j in range(8)) for i in range(0,len(pixels),8))
    return outh,buf
out=['// PrepperCache Pocket boot wordmark, derived from the original e-ink artwork.',
     '// Copyright (c) 2026 Aaron Morris / A2ThreeD. SPDX-License-Identifier: MIT',
     '// Source: firmware/assets/branding/preppercache-pocket-eink.png',
     '#pragma once','#include <Arduino.h>','#include "config.h"']
for index,outw in enumerate((208,280)):
    outh,buf=pack(outw)
    print(outw,outh,len(buf))
    out += ['#if SCR_W < 300' if index==0 else '#else',
            f'static constexpr int POCKET_LOGO_W = {outw};',
            f'static constexpr int POCKET_LOGO_H = {outh};',
            'static const uint8_t POCKET_LOGO[] PROGMEM = {']
    out += ['  '+', '.join(f'0x{b:02x}' for b in buf[i:i+16])+',' for i in range(0,len(buf),16)]
    out+=['};']
out+=['#endif','']
(root / 'src/generated/pocket_logo.h').write_text('\n'.join(out))
