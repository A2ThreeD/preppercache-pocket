#!/usr/bin/env python3
# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
"""Prepare a color map pack from locally available, licensed XYZ raster tiles."""
import argparse
import math
from pathlib import Path
import shutil
import tempfile

from PIL import Image


def center_tile(latitude, longitude, zoom):
    n = 1 << zoom
    x = (longitude + 180) / 360 * n
    y = (1 - math.asinh(math.tan(math.radians(latitude))) / math.pi) * n / 2
    return min(n - 1, max(0, int(x))), min(n - 1, max(0, int(y)))


def build(source, destination, latitude, longitude, zoom, attribution):
    if not (-85.05112878 <= latitude <= 85.05112878 and -180 <= longitude <= 180):
        raise ValueError("Center must be within the Web Mercator map extent")
    if not source.is_dir() or destination.exists():
        raise ValueError("The source must be a folder and the destination must not already exist")
    destination.parent.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix=".pocket-map-", dir=destination.parent))
    levels = set()
    count = 0
    try:
        for item in sorted(source.glob("*/*/*")):
            if item.suffix.lower() not in (".jpg", ".jpeg", ".png", ".webp"):
                continue
            parts = (item.parent.parent.name, item.parent.name, item.stem)
            if not all(part.isascii() and part.isdecimal() and len(part) <= 9 for part in parts):
                raise ValueError(f"Invalid tile path: {item}")
            z, x, y = map(int, parts)
            if not 0 <= z <= 19 or not (0 <= x < 1 << z and 0 <= y < 1 << z):
                raise ValueError(f"Tile outside XYZ range: {item}")
            out = stage / str(z) / str(x) / f"{y}.jpg"
            if out.exists():
                raise ValueError(f"Duplicate tile: {item}")
            out.parent.mkdir(parents=True, exist_ok=True)
            with Image.open(item) as image:
                if image.size != (256, 256):
                    raise ValueError(f"Expected 256x256 pixels: {item}")
                rgba = image.convert("RGBA")
                rgb = Image.new("RGB", rgba.size, "white")
                rgb.paste(rgba, mask=rgba.getchannel("A"))
                rgb.save(out, "JPEG", quality=88)
            levels.add(z)
            count += 1
        if not levels or zoom not in levels:
            raise ValueError("No tiles at the requested starting zoom")
        if levels != set(range(min(levels), max(levels) + 1)):
            raise ValueError("Zoom levels must be consecutive")
        for z in levels:
            x, y = center_tile(latitude, longitude, z)
            if not (stage / str(z) / str(x) / f"{y}.jpg").exists():
                raise ValueError(f"Map center is missing a tile at zoom {z}")
        (stage / "center.txt").write_text(
            f"{latitude:.8f} {longitude:.8f} {zoom} {min(levels)} {max(levels)}\n", encoding="ascii")
        (stage / "attribution.txt").write_text(attribution.strip() + "\n", encoding="utf-8")
        stage.rename(destination)
    except BaseException:
        shutil.rmtree(stage, ignore_errors=True)
        raise
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Existing z/x/y raster tile directory")
    parser.add_argument("destination", type=Path, help="New maps/street or maps/topo directory")
    parser.add_argument("--lat", type=float, required=True)
    parser.add_argument("--lon", type=float, required=True)
    parser.add_argument("--zoom", type=int, required=True)
    parser.add_argument("--attribution", required=True, help="Data source and attribution / license notice")
    args = parser.parse_args()
    if not args.attribution.strip():
        parser.error("Attribution must not be empty")
    try:
        count = build(args.source, args.destination, args.lat, args.lon, args.zoom, args.attribution)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(f"Prepared {count} tiles in {args.destination}")


if __name__ == "__main__":
    main()
