# PrepperCache Pocket Map Exporter
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Render Protomaps vector data into GPS-aligned color XYZ JPEG tiles."""

from functools import lru_cache
import gzip
import math

from PIL import Image, ImageDraw
from mapbox_vector_tile import decode

from build_map_pack import draw_labels, road_label_anchor

TILE = 256
BLOCK = 4
MARGIN = 64
MAX_TILES = 6000
EST_BYTES_PER_TILE = 20 * 1024
LAND = "#f2efe6"
WATER = "#a5d4ee"
PARK = "#cde5b6"
ROADS = {
    "highway": (7, "#f5bf68"),
    "major_road": (5, "#ffdc94"),
    "medium_road": (4, "#ffffff"),
    "minor_road": (3, "#ffffff"),
    "path": (2, "#a08360"),
    "rail": (2, "#929292"),
}


def project(lon, lat, zoom):
    world = TILE << zoom
    return ((lon + 180) / 360 * world,
            (1 - math.asinh(math.tan(math.radians(lat))) / math.pi) * world / 2)


def tile_bounds(bounds, zoom):
    west, south, east, north = bounds
    left, top = project(west, north, zoom)
    right, bottom = project(east, south, zoom)
    n = 1 << zoom
    return (max(0, math.floor(left / TILE)), max(0, math.floor(top / TILE)),
            min(n, math.ceil(right / TILE)), min(n, math.ceil(bottom / TILE)))


def color_plan(source, bounds, min_zoom, max_zoom):
    west, south, east, north = bounds
    sw, ss, se, sn = source.bounds
    if west < sw or south < ss or east > se or north > sn:
        raise ValueError("Select a region inside the street archive’s coverage.")
    limit = min(17, source.max_zoom + 2)
    if (type(min_zoom) is not int or type(max_zoom) is not int or
            not source.min_zoom <= min_zoom <= max_zoom <= limit):
        raise ValueError(f"Choose consecutive zoom levels between {source.min_zoom} and {limit}.")
    zooms = list(range(min_zoom, max_zoom + 1))
    counts = {}
    for z in zooms:
        x0, y0, x1, y1 = tile_bounds(bounds, z)
        counts[z] = (x1 - x0) * (y1 - y0)
    count = sum(counts.values())
    if count > MAX_TILES:
        raise ValueError(f"Selection needs {count:,} tiles. Choose a smaller area or lower maximum zoom (limit {MAX_TILES:,}).")
    return {"zooms": zooms, "tileCount": count, "estimatedBytes": count * EST_BYTES_PER_TILE,
            "sourceMaxZoom": source.max_zoom, "maxDisplayZoom": limit}


def cached_vectors(reader):
    @lru_cache(maxsize=48)
    def get(z, x, y):
        data = reader.get(z, x, y)
        if data is None:
            return None
        return decode(gzip.decompress(data) if data.startswith(b"\x1f\x8b") else data,
                      default_options={"y_coord_down": True})
    return get


def render_block(get, z, source_z, x0, y0, x1, y1):
    """Draw a tile-aligned block with a buffer, then crop it into exact XYZ tiles."""
    left = x0 * TILE - MARGIN
    top = y0 * TILE - MARGIN
    width = (x1 - x0) * TILE + 2 * MARGIN
    height = (y1 - y0) * TILE + 2 * MARGIN
    size = width, height
    scale_tile = TILE << (z - source_z)
    n = 1 << source_z
    image = Image.new("RGB", size, LAND)
    draw = ImageDraw.Draw(image)
    polygons = []
    lines = []
    labels = []
    present = False
    for sx in range(max(0, left // scale_tile), min(n, math.ceil((left + width) / scale_tile))):
        for sy in range(max(0, top // scale_tile), min(n, math.ceil((top + height) / scale_tile))):
            layers = get(source_z, sx, sy)
            if layers is None:
                continue
            present = True
            for layer_name in ("landuse", "landcover", "buildings", "water", "roads", "places"):
                layer = layers.get(layer_name)
                if not layer:
                    continue
                scale = scale_tile / layer["extent"]
                def point(p):
                    return round(sx * scale_tile - left + p[0] * scale), round(sy * scale_tile - top + p[1] * scale)
                for feature in layer["features"]:
                    props = feature["properties"]
                    geometry = feature["geometry"]
                    kind, coords = geometry["type"], geometry["coordinates"]
                    category = props.get("kind", "")
                    if kind in ("Polygon", "MultiPolygon"):
                        if layer_name == "water":
                            order, fill = 3, WATER
                        elif layer_name == "buildings" and z >= 15:
                            order, fill = 2, "#ddd4c7"
                        elif layer_name in ("landuse", "landcover") and category in (
                                "park", "forest", "wood", "grass", "nature_reserve", "protected_area",
                                "national_park", "recreation_ground", "meadow", "garden"):
                            order, fill = 1, PARK
                        else:
                            continue
                        for rings in [coords] if kind == "Polygon" else coords:
                            if rings:
                                polygons.append((order, fill, [[point(p) for p in ring] for ring in rings]))
                    elif kind in ("LineString", "MultiLineString") and layer_name in ("roads", "water"):
                        if layer_name == "roads" and category not in ROADS:
                            continue
                        weight, fill = ROADS[category] if layer_name == "roads" else (2, WATER)
                        for segment in [coords] if kind == "LineString" else coords:
                            if len(segment) < 2:
                                continue
                            path = [point(p) for p in segment]
                            lines.append((weight if layer_name == "roads" else 0, weight, fill, path))
                            name = props.get("name", "") or props.get("ref", "")
                            if layer_name == "roads" and name and z >= (12 if weight >= 5 else 15):
                                anchor = road_label_anchor(path, size)
                                if anchor:
                                    labels.append((30 - weight, str(name), *anchor))
                    elif layer_name == "places" and kind == "Point" and props.get("name"):
                        priority = props.get("min_zoom", 20)
                        if priority <= z + 1:
                            labels.append((priority, str(props["name"]), *point(coords)))
    # Draw each polygon on a local mask so holes preserve earlier layers.
    for _, fill, rings in sorted(polygons, key=lambda p: p[0]):
        if not rings[0]:
            continue
        bx0 = max(0, min(p[0] for p in rings[0]))
        by0 = max(0, min(p[1] for p in rings[0]))
        bx1 = min(width, max(p[0] for p in rings[0]) + 1)
        by1 = min(height, max(p[1] for p in rings[0]) + 1)
        if bx1 <= bx0 or by1 <= by0:
            continue
        mask = Image.new("L", (bx1 - bx0, by1 - by0))
        pen = ImageDraw.Draw(mask)
        for i, ring in enumerate(rings):
            if len(ring) >= 3:
                pen.polygon([(x - bx0, y - by0) for x, y in ring], fill=0 if i else 255)
        image.paste(fill, (bx0, by0, bx1, by1), mask)
    for order, weight, fill, path in sorted(lines, key=lambda line: line[0]):
        if order >= 3:
            draw.line(path, fill="#b6ad9f", width=weight + 2, joint="curve")
        draw.line(path, fill=fill, width=weight, joint="curve")
    draw_labels(draw, labels, size)
    return image, present


def write_tiles(reader, bounds, zooms, root, credit, provenance, preview=False, progress=None):
    header = reader.header()
    if min(zooms) < header["min_zoom"] or max(zooms) > header["max_zoom"] + 2:
        raise ValueError("Requested zoom is outside the source archive.")
    get = cached_vectors(reader)
    root.mkdir(parents=True)
    # Count the actual work, including only the blocks used by a preview.
    blocks = []
    west, south, east, north = bounds
    for z in zooms:
        x0, y0, x1, y1 = tile_bounds(bounds, z)
        px, py = project((west + east) / 2, (south + north) / 2, z)
        for x in range(x0, x1, BLOCK):
            for y in range(y0, y1, BLOCK):
                end_x, end_y = min(x + BLOCK, x1), min(y + BLOCK, y1)
                if preview and (end_x * TILE <= px - 160 or x * TILE >= px + 160 or
                                end_y * TILE <= py - 180 or y * TILE >= py + 180):
                    continue
                blocks.append((z, x, y, end_x, end_y))

    total = sum((end_x - x) * (end_y - y) for _, x, y, end_x, end_y in blocks)
    done = 0
    present = set()
    for z, x, y, end_x, end_y in blocks:
        if progress:
            progress(f"Rendering map tiles · zoom {z}", done, total, "tiles")
        image, found = render_block(get, z, min(z, header["max_zoom"]), x, y, end_x, end_y)
        if found:
            present.add(z)
        for tx in range(x, end_x):
            folder = root / str(z) / str(tx)
            folder.mkdir(parents=True, exist_ok=True)
            for ty in range(y, end_y):
                left, top = MARGIN + (tx - x) * TILE, MARGIN + (ty - y) * TILE
                image.crop((left, top, left + TILE, top + TILE)).save(
                    folder / f"{ty}.jpg", "JPEG", quality=88, progressive=False, subsampling=0)
                done += 1
        if progress:
            progress(f"Rendering map tiles · zoom {z}", done, total, "tiles")
    for z in zooms:
        if z not in present:
            raise ValueError(f"No source data covers this area at zoom {z}.")
    west, south, east, north = bounds
    lat, lon = (south + north) / 2, (west + east) / 2
    # Open at a useful overview scale when possible.
    start = next((z for z in zooms if
                  (project(east, south, z)[0] - project(west, north, z)[0]) >= 320 or
                  (project(east, south, z)[1] - project(west, north, z)[1]) >= 360), zooms[-1])
    (root / "center.txt").write_text(f"{lat:.8f} {lon:.8f} {start} {min(zooms)} {max(zooms)}\n", encoding="ascii")
    (root / "attribution.txt").write_text(credit + "\n" + provenance + "\n", encoding="utf-8")


def preview_tiles(root, bounds, z, size=(320, 360)):
    west, south, east, north = bounds
    px, py = project((west + east) / 2, (south + north) / 2, z)
    left, top = int(px) - size[0] // 2, int(py) - size[1] // 2
    image = Image.new("RGB", size, "#36564f")
    for x in range(left // TILE, (left + size[0] - 1) // TILE + 1):
        for y in range(top // TILE, (top + size[1] - 1) // TILE + 1):
            path = root / str(z) / str(x) / f"{y}.jpg"
            if path.is_file():
                with Image.open(path) as tile:
                    image.paste(tile, (x * TILE - left, y * TILE - top))
    return image
