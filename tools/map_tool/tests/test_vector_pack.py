# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
import gzip
import json
from io import BytesIO
from types import SimpleNamespace
from email.message import Message
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile

from mapbox_vector_tile import encode
from pmtiles.reader import Reader
from pmtiles.tile import Compression, TileType, zxy_to_tileid
from pmtiles.writer import Writer

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from vector_pack import compile_tile, write_pack, TRAIL, CONTOUR, POI, ContourSource
from app import MapHandler, open_source


class VectorPackTest(unittest.TestCase):
    def test_contour_overlay(self):
        with tempfile.TemporaryDirectory() as directory:
            file=Path(directory)/"contours.geojson"
            # Equator and prime meridian are XYZ boundaries.
            file.write_text(json.dumps({"type":"FeatureCollection","features":[
                {"type":"Feature","properties":{"ele":100},"geometry":{
                    "type":"LineString","coordinates":[[0,-0.01],[0.01,-0.01]]}}]}))
            source=ContourSource(file,"Synthetic test")
            self.assertIsNone(source.tile(11,1024,1024))
            layer=source.tile(12,2048,2048)
            self.assertIsNotNone(layer)
            result=compile_tile({"contours":layer})[0]
            self.assertEqual(result[4],CONTOUR)
            self.assertTrue(result.endswith(b"100"))
            self.assertIsNone(source.tile(12,100,100))

    @staticmethod
    def records(chunks):
        for chunk in chunks:
            assert 4<=len(chunk)<=32768 and chunk[:4]==b"PCV1"
            offset=4
            while offset<len(chunk):
                kind,length,n=struct.unpack_from("<BBH",chunk,offset);offset+=4
                points=[struct.unpack_from("<HH",chunk,offset+i*4) for i in range(n)]
                offset+=n*4
                name=chunk[offset:offset+length].decode();offset+=length
                yield kind,points,name
            assert offset==len(chunk)

    def test_dense_pack_and_long_feature(self):
        features=[{"geometry":{"type":"LineString","coordinates":[[2,i+1],[4094,i+1]]},
                   "properties":{"kind":"path","name":f"Trail {i:04d} "+"x"*65}} for i in range(2100)]
        layer={"extent":4096,"features":features}
        chunks=compile_tile({"roads":layer})
        self.assertGreater(sum(map(len,chunks)),168840)
        self.assertGreaterEqual(len(chunks),6)
        records=list(self.records(chunks))
        self.assertEqual(len(records),len(features))
        for i,(kind,points,label) in enumerate(records):
            self.assertEqual((kind,points,label),(TRAIL,[(2,i+1),(4094,i+1)],features[i]["properties"]["name"]))
        with tempfile.TemporaryDirectory() as directory:
            source=Path(directory)/"dense.pmtiles"
            with source.open("wb") as f:
                writer=Writer(f)
                writer.write_tile(zxy_to_tileid(2,1,1),gzip.compress(encode(
                    [{"name":"roads","features":features}],default_options={"y_coord_down":True})))
                writer.finalize({"tile_type":TileType.MVT,"tile_compression":Compression.GZIP,
                                 "min_lon_e7":-900000000,"min_lat_e7":0,"max_lon_e7":0,"max_lat_e7":665000000},
                                {"vector_layers":[{"id":"roads"}]})
            data=source.read_bytes(); output=Path(directory)/"dense.zip"
            count,total=write_pack(Reader(lambda off,n:data[off:off+n]),[-80,5,-10,60],2,2,output)
            self.assertEqual(count,1)
            with ZipFile(output) as archive:
                stem="maps/vector/2/1/1"
                magic,n=struct.unpack("<4sI",archive.read(stem+".pcv"))
                self.assertEqual(magic,b"PCV2")
                packed=[archive.read(stem+f".{i}.pcv") for i in range(n)]
                self.assertEqual(packed,chunks)
                self.assertEqual(total,8+sum(map(len,packed)))
                self.assertTrue(archive.read("maps/vector/manifest.txt").startswith(b"PCV2 "))
            indexed=Path(directory)/"indexed.zip"
            write_pack(Reader(lambda off,n:data[off:off+n]),[-80,5,-10,60],2,2,indexed,indexed=True)
            with ZipFile(indexed) as archive:
                self.assertTrue(archive.read("maps/vector/manifest.txt").startswith(b"PCV3 "))
                raw=archive.read("maps/vector/z2.pva")
                self.assertEqual(struct.unpack_from("<4sIIII",raw), (b"PVA1",1,1,1,1))
                offset,size=struct.unpack_from("<II",raw,20)
                n,=struct.unpack_from("<I",raw,offset)
                self.assertEqual(n,len(chunks))
                self.assertEqual(offset+size,len(raw))
                actual=[]
                for part in range(n):
                    relative,length=struct.unpack_from("<II",raw,offset+4+8*part)
                    actual.append(raw[offset+relative:offset+relative+length])
                self.assertEqual(actual,chunks)
                self.assertEqual(len(archive.namelist()),3)
        coords=[(i*0.4,1000+i%2) for i in range(10000)]
        longchunks=compile_tile({"roads":{"extent":4096,"features":[
            {"geometry":{"type":"LineString","coordinates":coords},"properties":{"kind":"path","name":"Long"}}]}})
        lines=[points for _,points,_ in self.records(longchunks)]
        self.assertGreaterEqual(len(lines),2)
        self.assertEqual(lines[0][-1],lines[1][0])
        self.assertEqual(lines[0]+lines[1][1:],[(round(x),y) for x,y in coords])

    def test_geometry_and_export(self):
        def line(name,kind):
            return {"geometry":{"type":"LineString","coordinates":[[-100,2048],[4196,2048]]},
                    "properties":{"name":name,"kind":kind}}
        layers=[{"name":"roads","features":[line("Example trail","path")]},
                {"name":"contours","features":[line("100","contour")]},
                {"name":"pois","features":[{"geometry":{"type":"Point","coordinates":[2048,2048]},
                                             "properties":{"name":"Camp","kind":"camp_site"}}]}]
        with tempfile.TemporaryDirectory() as directory:
            source=Path(directory)/"fixture.pmtiles"
            with source.open("wb") as f:
                writer=Writer(f)
                writer.write_tile(zxy_to_tileid(2,1,1),gzip.compress(encode(layers,default_options={"y_coord_down":True})))
                writer.finalize({"tile_type":TileType.MVT,"tile_compression":Compression.GZIP,
                                 "min_lon_e7":-900000000,"min_lat_e7":0,"max_lon_e7":0,"max_lat_e7":665000000},
                                {"vector_layers":[{"id":l["name"]} for l in layers]})
            data=source.read_bytes()
            output=Path(directory)/"pack.zip"
            count,total=write_pack(Reader(lambda off,n:data[off:off+n]),[-80,5,-10,60],2,2,output)
            self.assertEqual(count,1)
            with ZipFile(output) as archive:
                tile=archive.read("maps/vector/2/1/1.pcv")
                self.assertEqual(len(tile),total)
                self.assertEqual(tile[:4],b"PCV1")
                self.assertTrue(archive.read("maps/vector/manifest.txt").endswith(b"2 2 2\n"))
                offset=4; kinds=[]
                while offset<len(tile):
                    kind,name_len,n=struct.unpack_from("<BBH",tile,offset)
                    offset+=4
                    coords=[struct.unpack_from("<HH",tile,offset+i*4) for i in range(n)]
                    offset+=n*4
                    name=tile[offset:offset+name_len].decode()
                    offset+=name_len
                    kinds.append(kind)
                    if kind==TRAIL:
                        self.assertEqual(coords,[(0,2048),(4096,2048)])
                        self.assertEqual(name,"Example trail")
                self.assertEqual(kinds,[CONTOUR,TRAIL,POI])
                self.assertFalse(any(x.endswith(".jpg") for x in archive.namelist()))
            request=json.dumps({"target":"vector","bounds":[-80,5,-10,60],"minZoom":2,"maxZoom":2}).encode()
            handler=MapHandler.__new__(MapHandler)
            handler.path="/api/export"
            handler.server=SimpleNamespace(source=open_source(source,None),server_port=8765)
            handler.headers=Message()
            handler.headers["Host"]="127.0.0.1:8765"
            handler.headers["Content-Type"]="application/json"
            handler.headers["Content-Length"]=str(len(request))
            handler.rfile=BytesIO(request);handler.wfile=BytesIO()
            handler.send_response=lambda code:setattr(handler,"status",code)
            handler.send_header=lambda *args:None
            handler.end_headers=lambda:None
            handler.do_POST()
            self.assertEqual(handler.status,200)
            with ZipFile(BytesIO(handler.wfile.getvalue())) as archive:
                self.assertEqual(archive.read("maps/vector/2/1/1.pcv"),tile)
            request=json.dumps({"target":"vector","bounds":[-80,5,-10,60],"minZoom":2,"maxZoom":2,"indexed":True}).encode()
            handler.headers.replace_header("Content-Length",str(len(request)))
            handler.rfile=BytesIO(request);handler.wfile=BytesIO()
            handler.do_POST()
            self.assertEqual(handler.status,200)
            with ZipFile(BytesIO(handler.wfile.getvalue())) as archive:
                self.assertTrue(archive.read("maps/vector/manifest.txt").startswith(b"PCV3 "))
                raw=archive.read("maps/vector/z2.pva")
                offset,size=struct.unpack_from("<II",raw,20)
                count,relative,length=struct.unpack_from("<III",raw,offset)
                self.assertEqual(count,1)
                self.assertEqual(raw[offset+relative:offset+relative+length],tile)

        self.assertEqual(compile_tile(None),[b"PCV1"])

if __name__=="__main__":
    unittest.main()
