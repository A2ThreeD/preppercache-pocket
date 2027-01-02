# PrepperCache Pocket Map Exporter
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Download bounded regional USGS National Map tiles as baseline XYZ JPEGs."""

from io import BytesIO
import time
from urllib.request import Request, urlopen
from urllib.error import URLError
from PIL import Image, UnidentifiedImageError

from color_street import TILE, project, tile_bounds

TOPO_SOURCE = "https://basemap.nationalmap.gov/arcgis/rest/services/USGSTopo/MapServer"
TOPO_CREDIT = "Data available from U.S. Geological Survey, National Geospatial Program."
TOPO_PROVENANCE = (
    "USGS The National Map: National Boundaries Dataset, 3DEP Elevation Program, "
    "Geographic Names Information System, National Hydrography Dataset, "
    "National Land Cover Database, National Structures Dataset, National Transportation Dataset; "
    "USGS Global Ecosystems; U.S. Census Bureau TIGER/Line data; USFS Road data; "
    "Natural Earth Data; U.S. Department of State HIU; NOAA National Centers for Environmental Information.\n"
    + TOPO_SOURCE
)
MIN_ZOOM = 5
MAX_ZOOM = 17
# Regional, sequential requests only. This is not a bulk mirror of the service.
MAX_TILES = 1200
MAX_TILE_BYTES = 1024 * 1024
EST_BYTES_PER_TILE = 32 * 1024


def topo_plan(bounds, min_zoom, max_zoom):
    if (type(min_zoom) is not int or type(max_zoom) is not int or
            not MIN_ZOOM <= min_zoom <= max_zoom <= MAX_ZOOM):
        raise ValueError(f"Choose consecutive topo zoom levels between {MIN_ZOOM} and {MAX_ZOOM}.")
    zooms = list(range(min_zoom, max_zoom + 1))
    count = 0
    for z in zooms:
        x0, y0, x1, y1 = tile_bounds(bounds, z)
        count += (x1 - x0) * (y1 - y0)
    if count > MAX_TILES:
        raise ValueError(f"Selection needs {count:,} topo tiles. Choose a smaller area or lower maximum zoom (limit {MAX_TILES:,}).")
    return {"zooms": zooms, "tileCount": count, "estimatedBytes": count * EST_BYTES_PER_TILE,
            "sourceMaxZoom": MAX_ZOOM, "maxDisplayZoom": MAX_ZOOM}


def fetch_tile(z, x, y):
    # ArcGIS serves /level/row/column, whereas Pocket uses /z/x/y.
    url = f"{TOPO_SOURCE}/tile/{z}/{y}/{x}"
    request = Request(url, headers={"User-Agent": "PrepperCachePocketMapExporter/0.2",
                                    "Accept": "image/png,image/jpeg"})
    with urlopen(request, timeout=25) as response:
        if response.headers.get_content_type() not in ("image/png", "image/jpeg"):
            raise URLError("USGS returned a non-image tile")
        data = response.read(MAX_TILE_BYTES + 1)
        if len(data) > MAX_TILE_BYTES:
            raise URLError("USGS tile exceeded the download limit")
    time.sleep(0.15)
    return data


def write_topo_tiles(bounds, zooms, root, preview=False, progress=None, downloaded=None, fetch=fetch_tile):
    topo_plan(bounds, min(zooms), max(zooms))
    west, south, east, north = bounds
    lat, lon = (south + north) / 2, (west + east) / 2
    jobs = []
    for z in zooms:
        x0, y0, x1, y1 = tile_bounds(bounds, z)
        if preview:
            px, py = project(lon, lat, z)
            x0, x1 = max(x0, (int(px) - 160) // TILE), min(x1, (int(px) + 159) // TILE + 1)
            y0, y1 = max(y0, (int(py) - 180) // TILE), min(y1, (int(py) + 179) // TILE + 1)
        jobs.extend((z, x, y) for x in range(x0, x1) for y in range(y0, y1))
    root.mkdir(parents=True)
    received = 0
    for done, (z, x, y) in enumerate(jobs):
        if progress:
            progress(f"Downloading USGS topo tiles · zoom {z}", done, len(jobs), "tiles")
        try:
            data = fetch(z, x, y)
            received += len(data)
            if downloaded:
                downloaded(received)
            with Image.open(BytesIO(data)) as tile:
                if tile.size != (TILE, TILE) or tile.format not in ("PNG", "JPEG"):
                    raise ValueError("Unexpected USGS tile format or size")
                rgba = tile.convert("RGBA")
                image = Image.new("RGB", rgba.size, "white")
                image.paste(rgba, mask=rgba.getchannel("A"))
                folder = root / str(z) / str(x)
                folder.mkdir(parents=True, exist_ok=True)
                image.save(folder / f"{y}.jpg", "JPEG", quality=88, progressive=False, subsampling=0)
        except (UnidentifiedImageError, OSError, ValueError) as error:
            raise ValueError(f"Could not obtain USGS topo tile {z}/{x}/{y}. "
                             "Check coverage and connectivity, then retry with a smaller region.") from error
        if progress:
            progress(f"Downloading USGS topo tiles · zoom {z}", done + 1, len(jobs), "tiles")
    start = next((z for z in zooms if
                  project(east, south, z)[0] - project(west, north, z)[0] >= 320 or
                  project(east, south, z)[1] - project(west, north, z)[1] >= 360), zooms[-1])
    (root / "center.txt").write_text(f"{lat:.8f} {lon:.8f} {start} {min(zooms)} {max(zooms)}\n", encoding="ascii")
    (root / "attribution.txt").write_text(TOPO_CREDIT + "\n" + TOPO_PROVENANCE + "\n", encoding="utf-8")
