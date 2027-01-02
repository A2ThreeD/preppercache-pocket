# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
"""Experimental PCV1/PCV2/PCV3 vector map compiler from a local Protomaps PMTiles archive."""
import argparse
import json
import math
from collections import defaultdict
import mmap
from pathlib import Path
import struct
import sys
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

from pmtiles.reader import Reader
from shapely.geometry import shape, box, LineString
from shapely.strtree import STRtree
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from color_street import cached_vectors, tile_bounds, project

EXTENT = 4096
LIMIT = 32768
MAX_CHUNKS = 1024
LAND, BUILDING, WATER, MAJOR, ROAD, TRAIL, CONTOUR, POI = range(1, 9)
PARKS = {"park", "forest", "wood", "grass", "nature_reserve", "protected_area",
         "national_park", "recreation_ground", "meadow", "garden"}


def category(layer, props):
    kind = props.get("kind", "")
    if layer in ("landuse", "landcover") and kind in PARKS:
        return LAND
    if layer == "buildings":
        return BUILDING
    if layer == "water":
        return WATER
    if layer == "roads":
        if kind in ("highway", "major_road", "medium_road"):
            return MAJOR
        if kind == "path":
            return TRAIL
        if kind in ("minor_road", "rail"):
            return ROAD
    if layer in ("contours", "contour"):
        return CONTOUR
    if layer in ("places", "pois"):
        return POI
    return None


def parts(g):
    if g.is_empty:
        return
    if g.geom_type in ("Point", "LineString", "LinearRing"):
        yield g
    elif hasattr(g, "geoms"):
        for part in g.geoms:
            yield from parts(part)


def compile_tile(layers):
    """Return bounded PCV1 chunks in drawing order, retaining all line segments."""
    records = defaultdict(list)
    for layer, data in (layers or {}).items():
        extent = data["extent"]
        clip = box(0, 0, extent, extent)
        for f in data["features"]:
            props = f["properties"]
            kind = category(layer, props)
            if kind is None:
                continue
            g = shape(f["geometry"])
            # Outline polygons for the initial line renderer; do not draw artificial
            # tile-edge segments when clipping polygons.
            if g.geom_type in ("Polygon", "MultiPolygon"):
                g = g.boundary
            g = g.intersection(clip)
            name = str(props.get("name") or props.get("ref") or
                       (props.get("ele", "") if kind == CONTOUR else ""))
            # Avoid splitting a UTF-8 character.
            label = name.encode("utf-8")[:80].decode("utf-8", "ignore").encode()
            for piece in parts(g):
                if (kind == POI) != (piece.geom_type == "Point"):
                    continue
                coords = []
                for x, y, *_ in piece.coords:
                    p = (max(0, min(EXTENT, round(x * EXTENT / extent))),
                         max(0, min(EXTENT, round(y * EXTENT / extent))))
                    if not coords or p != coords[-1]:
                        coords.append(p)
                if len(coords) < (1 if kind == POI else 2):
                    continue
                # Split exceptionally long individual lines too. Overlap one
                # endpoint so splitting never loses a segment.
                max_vertices = (LIMIT - 4 - 4 - len(label)) // 4
                groups = (coords,) if kind == POI else (
                    coords[i:i+max_vertices] for i in range(0,len(coords)-1,max_vertices-1))
                for group in groups:
                    record = struct.pack("<BBH", kind, len(label), len(group))
                    record += b"".join(struct.pack("<HH", *p) for p in group) + label
                    records[kind].append(record)
    # Geometry underlay first; roads and POIs above contours.
    chunks = []
    chunk = bytearray(b"PCV1")
    for kind in (LAND, BUILDING, WATER, CONTOUR, ROAD, MAJOR, TRAIL, POI):
        for record in records[kind]:
            if len(chunk) + len(record) > LIMIT:
                chunks.append(bytes(chunk))
                chunk = bytearray(b"PCV1")
            chunk.extend(record)
    chunks.append(bytes(chunk))
    if len(chunks) > MAX_CHUNKS:
        raise ValueError(f"Source tile needs {len(chunks)} chunks (safety limit {MAX_CHUNKS})")
    return chunks


class ContourSource:
    """Local WGS84 GeoJSON line features; no elevation synthesis or network fetch."""
    def __init__(self, path, credit):
        self.credit = credit
        data = json.loads(path.read_text(encoding="utf-8"))
        if data.get("type") != "FeatureCollection":
            raise ValueError("Contour input must be a WGS84 GeoJSON FeatureCollection")
        self.lines, self.labels = [], []
        for feature in data.get("features", []):
            geom = shape(feature["geometry"])
            if geom.geom_type not in ("LineString", "MultiLineString"):
                raise ValueError("Contours must be LineString or MultiLineString")
            props = feature.get("properties") or {}
            label = str(props.get("name") or props.get("ele") or props.get("elevation") or "")
            for part in parts(geom):
                coords = []
                last_lon = None
                for lon, lat, *_ in part.coords:
                    if not math.isfinite(lon) or not math.isfinite(lat) or not -180 <= lon <= 180 or not -85 <= lat <= 85:
                        raise ValueError("Contour coordinates must be WGS84 within Web Mercator bounds")
                    if last_lon is not None and abs(lon-last_lon)>180:
                        raise ValueError("Split contours at the antimeridian before import")
                    last_lon=lon
                    coords.append(tuple(v/256 for v in project(lon,lat,0)))
                if len(coords)>=2:
                    self.lines.append(LineString(coords))
                    self.labels.append(label)
        self.index = STRtree(self.lines)

    def tile(self,z,x,y):
        if z<12:
            return None
        n=2**z
        bounds=box(x/n,y/n,(x+1)/n,(y+1)/n)
        features=[]
        for index in self.index.query(bounds):
            for part in parts(self.lines[index].intersection(bounds)):
                if part.geom_type != "LineString":
                    continue
                coords=[((px*n-x)*EXTENT,(py*n-y)*EXTENT) for px,py in part.coords]
                if len(coords)>=2:
                    features.append({"properties":{"name":self.labels[index]},
                                     "geometry":{"type":"LineString","coordinates":coords}})
        return {"extent":EXTENT,"features":features} if features else None


class IndexedZoom:
    """PVA1 archive: a direct rectangular XYZ index followed by bounded PCV1 chunks."""
    def __init__(self, stream, window):
        self.stream = stream
        self.x0, self.y0, x1, y1 = window
        self.w, self.h = x1-self.x0, y1-self.y0
        self.end = 20 + 8*self.w*self.h
        if self.end >= 2**32:
            raise ValueError("Indexed zoom table exceeds FAT32 file size")
        stream.write(struct.pack("<4sIIII", b"PVA1", self.x0, self.y0, self.w, self.h))
        # Sparse temporary file; absent cells remain zero in the final ZIP.
        stream.truncate(self.end)

    def add(self, x, y, chunks):
        count = len(chunks)
        pos = 4+8*count
        directory = bytearray(struct.pack("<I", count))
        for chunk in chunks:
            directory.extend(struct.pack("<II", pos, len(chunk)))
            pos += len(chunk)
        if self.end+pos >= 2**32:
            raise ValueError("Indexed zoom archive exceeds FAT32 file size; select a smaller region")
        offset = self.end
        self.stream.seek(offset)
        self.stream.write(directory)
        for chunk in chunks:
            self.stream.write(chunk)
        self.end += pos
        self.stream.seek(20+8*((x-self.x0)*self.h+y-self.y0))
        self.stream.write(struct.pack("<II", offset, pos))


def write_pack(reader, bounds, low, high, output, progress=None, source_name="Local PMTiles archive", max_tiles=None, contours=None, indexed=False):
    header = reader.header()
    if type(low) is not int or type(high) is not int or not 0 <= low <= high <= min(16, header["max_zoom"]) or low < header["min_zoom"]:
        raise ValueError("Choose source zoom levels within the archive (maximum 16)")
    west, south, east, north = bounds
    coverage = [header[k] / 1e7 for k in ("min_lon_e7", "min_lat_e7", "max_lon_e7", "max_lat_e7")]
    if not (-180 <= west < east <= 180 and -85 <= south < north <= 85 and
            coverage[0] <= west and coverage[1] <= south and east <= coverage[2] and north <= coverage[3]):
        raise ValueError("Bounds must be inside the archive coverage and not cross the date line")
    get = cached_vectors(reader)
    windows = [(z, tile_bounds(bounds,z)) for z in range(low,high+1)]
    planned = sum((x1-x0)*(y1-y0) for _,(x0,y0,x1,y1) in windows)
    if max_tiles is not None and planned > max_tiles:
        raise ValueError(f"Selection spans {planned:,} source tiles (desktop web limit {max_tiles:,}); use a smaller area or local CLI")
    total = count = done = dense = 0
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        staged = Path(tmp) / "pack.zip"
        with ZipFile(staged, "w", ZIP_DEFLATED) as archive:
            root = "maps/vector/"
            archive.writestr(root+"attribution.txt",
                             "Map data © OpenStreetMap contributors (ODbL) https://www.openstreetmap.org/copyright\n"
                             f"Protomaps vector basemap · {source_name}; PCV display-only conversion.\n"
                             "Source contour layers are included when present; no elevation data is generated.\n"+
                             (f"Supplemental contours: {contours.credit}\n" if contours else ""))
            for z,(x0,y0,x1,y1) in windows:
                zoom_path=Path(tmp)/f"z{z}.pva"
                zoom_file=zoom_path.open("w+b") if indexed else None
                try:
                    zoom_archive=IndexedZoom(zoom_file,(x0,y0,x1,y1)) if indexed else None
                    for x in range(x0,x1):
                        for y in range(y0,y1):
                            if progress:
                                progress(f"Compiling vector geometry · zoom {z}",done,planned,"source tiles")
                            layers = get(z,x,y)
                            done += 1
                            overlay=contours.tile(z,x,y) if contours else None
                            if layers is None and overlay is None:
                                continue
                            if overlay:
                                layers=dict(layers or {})
                                existing=layers.get("contours")
                                if existing and existing["extent"]!=EXTENT:
                                    raise ValueError("Combined contour layers have different source extents")
                                layers["contours"]={"extent":EXTENT,"features":list(existing["features"] if existing else [])+overlay["features"]}
                            try:
                                chunks = compile_tile(layers)
                            except ValueError as exc:
                                raise ValueError(f"Tile {z}/{x}/{y}: {exc}") from exc
                            stem = root+f"{z}/{x}/{y}"
                            if indexed:
                                zoom_archive.add(x,y,chunks)
                                if len(chunks)>1:
                                    dense += 1
                            elif len(chunks)==1:
                                archive.writestr(stem+".pcv",chunks[0])
                            else:
                                dense += 1
                                index = struct.pack("<4sI",b"PCV2",len(chunks))
                                archive.writestr(stem+".pcv",index)
                                total += len(index)
                                for part,chunk in enumerate(chunks):
                                    archive.writestr(stem+f".{part}.pcv",chunk)
                            count += 1
                            total += sum(map(len,chunks))
                finally:
                    if zoom_file:
                        zoom_file.close()
                if indexed:
                    archive.write(zoom_path,root+zoom_path.name)
                    zoom_path.unlink()
                print(f"Zoom {z}: {count:,} source tiles, {total:,} bytes", flush=True)
            if progress:
                progress("Packing vector map",done,planned,"source tiles")
            if not count:
                raise ValueError("No source tiles found")
            magic = "PCV3" if indexed else "PCV2" if dense else "PCV1"
            archive.writestr(root+"manifest.txt",f"{magic} {(south+north)/2:.7f} {(west+east)/2:.7f} {high} {low} {high}\n")
            print(f"{dense:,} source tiles split into bounded chunks",flush=True)
        staged.replace(output)
    return count,total


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source",type=Path,help="Local Protomaps-schema PMTiles")
    p.add_argument("--bounds",nargs=4,type=float,required=True,metavar=("W","S","E","N"))
    p.add_argument("--min-zoom",type=int,default=9)
    p.add_argument("--source-zoom",type=int,default=15)
    p.add_argument("--output",type=Path,required=True)
    p.add_argument("--indexed",action="store_true",help="Create PCV3 indexed zoom archives")
    p.add_argument("--contours",type=Path,help="Optional local WGS84 GeoJSON contour lines")
    p.add_argument("--contours-credit",help="Source/provenance and license for supplemental contours")
    a=p.parse_args()
    if bool(a.contours)!=bool(a.contours_credit):
        p.error("--contours and --contours-credit must be supplied together")
    if a.source.resolve()==a.output.resolve():
        p.error("Output must differ from source")
    if a.output.exists():
        p.error("Output already exists; choose a new filename")
    a.output.parent.mkdir(parents=True,exist_ok=True)
    try:
        contours=ContourSource(a.contours,a.contours_credit) if a.contours else None
        with a.source.open("rb") as stream, mmap.mmap(stream.fileno(),0,access=mmap.ACCESS_READ) as data:
            write_pack(Reader(lambda offset,length:data[offset:offset+length]),a.bounds,
                       a.min_zoom,a.source_zoom,a.output,source_name=a.source.name,contours=contours,indexed=a.indexed)
    except (OSError,ValueError) as e:
        p.exit(1,f"{e}\n")


if __name__=="__main__":
    main()
