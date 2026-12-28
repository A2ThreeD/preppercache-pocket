#!/usr/bin/env python3
# PrepperCache Pocket
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Build a PCMAP1 pyramid from a US Topo PDF or Protomaps vector PMTiles."""

import argparse
import gzip
import math
import mmap
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps

TILE = 128
STREET_TILE_PIXELS = 160
STREET_OVERZOOM = 2
MAP_VIEWPORT = (480, 716)
ROAD_WIDTH = {"highway": 4, "major_road": 3, "medium_road": 2, "minor_road": 1, "path": 1}


def write_pack(destination, levels, credit, source):
    if not 1 <= len(levels) <= 8 or any(not 1 <= d <= 65536 for image in levels for d in image.size):
        raise ValueError("Unsupported map pyramid dimensions")
    if destination.exists():
        raise ValueError(f"Choose a new map pack folder: {destination}")

    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as tmp:
        pack = Path(tmp) / "pack"
        pack.mkdir()
        lines = ["PCMAP1", str(len(levels))]
        for zoom, image in enumerate(levels):
            lines.append(f"{image.width} {image.height}")
            for left in range(0, image.width, TILE):
                column = pack / str(zoom) / str(left // TILE)
                column.mkdir(parents=True)
                for top in range(0, image.height, TILE):
                    tile = Image.new("L", (TILE, TILE), 255)
                    tile.paste(image.crop((left, top, min(left + TILE, image.width), min(top + TILE, image.height))))
                    ink = ImageOps.invert(tile).convert("1", dither=Image.Dither.NONE)
                    (column / f"{top // TILE}.bin").write_bytes(ink.tobytes())
        (pack / "map.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
        (pack / "credit.txt").write_text(credit, encoding="utf-8")
        (pack / "source.txt").write_text(source + "\n", encoding="utf-8")
        pack.rename(destination)


def topo_levels(source, threshold):
    with tempfile.TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "topo"
        subprocess.run(["pdftoppm", "-f", "1", "-l", "1", "-scale-to", "3200", "-singlefile", "-png",
                        str(source), str(prefix)], check=True)
        with Image.open(prefix.with_suffix(".png")) as rendered:
            base = rendered.convert("L")
    levels = []
    for long_side in (570, 1100, 2200, 3200):
        size = tuple(max(1, round(length * long_side / max(base.size))) for length in base.size)
        scaled = base.resize(size, resample=Image.Resampling.LANCZOS)
        levels.append(scaled.point(lambda pixel: 0 if pixel <= threshold else 255))
    return levels


def project(lon, lat, zoom):
    world = STREET_TILE_PIXELS << zoom
    return (lon + 180) / 360 * world, (1 - math.asinh(math.tan(math.radians(lat))) / math.pi) * world / 2


def street_frame(bounds, zoom):
    west, south, east, north = bounds
    return (*project(west, north, zoom), *project(east, south, zoom))


def street_size(frame):
    left, top, right, bottom = frame
    return round(right - left), round(bottom - top)


def valid_street_size(size):
    return min(size) >= 1 and max(size) <= 8192 and math.prod(size) <= 16_000_000


def road_label_anchor(path, size):
    # Use the longest visible segment so a street crossing the crop can still get a label.
    longest = 0
    anchor = None
    for (x, y), (end_x, end_y) in zip(path, path[1:]):
        dx, dy = end_x - x, end_y - y
        start, end = 0.0, 1.0
        for origin, delta, extent in ((x, dx, size[0]), (y, dy, size[1])):
            if delta:
                edge_a, edge_b = -origin / delta, (extent - 1 - origin) / delta
                start, end = max(start, min(edge_a, edge_b)), min(end, max(edge_a, edge_b))
            elif not 0 <= origin < extent:
                end = -1
        length = math.hypot(dx, dy) * (end - start)
        if length > longest:
            longest = length
            middle = (start + end) / 2
            anchor = round(x + dx * middle), round(y + dy * middle)
    return anchor


def draw_street_level(reader, bounds, zoom, source_zoom):
    from mapbox_vector_tile import decode

    frame = street_frame(bounds, zoom)
    left, top, right, bottom = frame
    size = street_size(frame)
    if not valid_street_size(size):
        raise ValueError(f"Crop or lower zoom {zoom}: output would be {size[0]} x {size[1]}")
    tile_pixels = STREET_TILE_PIXELS << (zoom - source_zoom)

    image = Image.new("L", size, 255)
    water = Image.new("L", size)
    water_draw = ImageDraw.Draw(water)
    draw = ImageDraw.Draw(image)
    roads = []
    labels = []
    present = 0
    for tx in range(int(left // tile_pixels), math.ceil(right / tile_pixels)):
        for ty in range(int(top // tile_pixels), math.ceil(bottom / tile_pixels)):
            tile = reader.get(source_zoom, tx, ty)
            if tile is None:
                continue
            present += 1
            layers = decode(gzip.decompress(tile) if tile.startswith(b"\x1f\x8b") else tile,
                            default_options={"y_coord_down": True})
            for layer_name in ("water", "roads", "places"):
                layer = layers.get(layer_name)
                if not layer:
                    continue
                scale = tile_pixels / layer["extent"]
                offset_x = tx * tile_pixels - left
                offset_y = ty * tile_pixels - top

                def point(coordinates):
                    x, y = coordinates
                    return round(offset_x + x * scale), round(offset_y + y * scale)

                for feature in layer["features"]:
                    props = feature["properties"]
                    geo = feature["geometry"]
                    kind, coords = geo["type"], geo["coordinates"]
                    if layer_name == "water" and kind in {"Polygon", "MultiPolygon"}:
                        for rings in [coords] if kind == "Polygon" else coords:
                            water_draw.polygon([point(p) for p in rings[0]], fill=255)
                            for hole in rings[1:]:
                                water_draw.polygon([point(p) for p in hole], fill=0)
                    elif layer_name in {"roads", "water"} and kind in {"LineString", "MultiLineString"}:
                        road = props.get("kind")
                        if layer_name == "roads" and road not in ROAD_WIDTH:
                            continue
                        width = ROAD_WIDTH[road] if layer_name == "roads" else 1
                        for segment in [coords] if kind == "LineString" else coords:
                            if len(segment) < 2:
                                continue
                            path = [point(p) for p in segment]
                            if layer_name == "water":
                                draw.line(path, fill=0, width=width)
                            else:
                                roads.append((width, path))
                                ref = props.get("ref", "").split(";")[0].strip()
                                name = props.get("name", "").strip()
                                if name and road != "path" and zoom >= (13 if width >= 3 else 15):
                                    if (anchor := road_label_anchor(path, size)) is not None:
                                        labels.append((30 - width, name, *anchor))
                                elif ref and width >= 3 and len(ref) <= 12:
                                    labels.append((25, ref, *path[len(path) // 2]))
                    elif layer_name == "places" and kind == "Point" and props.get("name"):
                        priority = props.get("min_zoom", 20)
                        if priority <= zoom + 1:
                            labels.append((priority, props["name"], *point(coords)))

    if not present:
        raise ValueError(f"No source tiles cover the output at zoom {zoom}")
    if not roads:
        raise ValueError(f"No Protomaps roads at zoom {zoom}. Check the archive and layer schema.")
    for y in range(0, size[1], 4):
        for x in range((y // 4 % 2) * 2, size[0], 4):
            if water.getpixel((x, y)):
                draw.point((x, y), fill=0)
    for width, path in sorted(roads, key=lambda road: road[0]):
        draw.line(path, fill=0, width=width)
    draw_labels(draw, labels, size)
    return image


def draw_labels(draw, labels, size):
    font = ImageFont.load_default(size=16)
    street_font = ImageFont.load_default(size=18)
    occupied = {}
    drawn_labels = {}
    cell_size = 64
    for priority, label, x, y in sorted(labels):
        if any((x - old_x) ** 2 + (y - old_y) ** 2 < 128 ** 2 for old_x, old_y in drawn_labels.get(label, ())):
            continue
        label_font = street_font if priority > 25 else font
        left, top, right, bottom = draw.textbbox((x, y), label, font=label_font, anchor="mm", stroke_width=3)
        box = (left, top, right, bottom)
        if box[0] < 0 or box[1] < 0 or box[2] >= size[0] or box[3] >= size[1]:
            continue
        cells = [(cx, cy) for cx in range(box[0] // cell_size, box[2] // cell_size + 1)
                 for cy in range(box[1] // cell_size, box[3] // cell_size + 1)]
        if any(box[0] < other[2] and box[2] > other[0] and box[1] < other[3] and box[3] > other[1]
               for cell in cells for other in occupied.get(cell, ())):
            continue
        for cell in cells:
            occupied.setdefault(cell, []).append(box)
        drawn_labels.setdefault(label, []).append((x, y))
        draw.text((x, y), label, fill=0, font=label_font, anchor="mm", stroke_width=2, stroke_fill=255)


def render_street_levels(reader, bounds, zooms):
    west, south, east, north = bounds
    if not (-180 <= west < east <= 180 and -85 <= south < north <= 85):
        raise ValueError("Pass a non-wrapping west/south/east/north bounding box")
    if not 1 <= len(zooms) <= 8 or sorted(set(zooms)) != zooms or min(zooms) < 0 or max(zooms) > 22:
        raise ValueError("Pass 1 to 8 unique zoom levels in ascending order")
    header = reader.header()
    if min(zooms) < header["min_zoom"] or max(zooms) > header["max_zoom"] + STREET_OVERZOOM:
        raise ValueError("Requested zoom is outside the source archive and its display zoom range")
    return [draw_street_level(reader, bounds, zoom, min(zoom, header["max_zoom"])) for zoom in zooms]


def street_levels(source, bounds, zooms):
    from pmtiles.reader import Reader

    with source.open("rb") as archive, mmap.mmap(archive.fileno(), 0, access=mmap.ACCESS_READ) as data:
        return render_street_levels(Reader(lambda offset, length: data[offset:offset + length]), bounds, zooms)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subparsers = parser.add_subparsers(dest="kind", required=True)
    topo = subparsers.add_parser("topo")
    street = subparsers.add_parser("street")
    for command in (topo, street):
        command.add_argument("source", type=Path)
        command.add_argument("destination", type=Path)
        command.add_argument("--source-url", required=True)
        command.add_argument("--preview", type=Path)
    topo.add_argument("--threshold", type=int, choices=range(1, 255), default=212, metavar="1..254")
    street.add_argument("--bounds", type=float, nargs=4, required=True, metavar=("WEST", "SOUTH", "EAST", "NORTH"))
    street.add_argument("--zooms", type=int, nargs="+", required=True)
    args = parser.parse_args()
    if args.kind == "topo":
        levels = topo_levels(args.source, args.threshold)
        credit = "USGS US Topo"
        source = f"{args.source.name}\n{args.source_url}"
    else:
        levels = street_levels(args.source, args.bounds, args.zooms)
        credit = "© OpenStreetMap contributors (ODbL)"
        source = f"Protomaps basemap · {args.source_url}\n{credit}\nhttps://www.openstreetmap.org/copyright"
    write_pack(args.destination, levels, credit, source)
    if args.preview:
        levels[0].save(args.preview)
    print(f"{args.destination} ({len(levels)} levels)")


if __name__ == "__main__":
    main()
