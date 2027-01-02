#!/usr/bin/env python3
# PrepperCache Pocket Toolkit
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Serve the loopback-only PrepperCache Pocket toolkit."""

import argparse
from dataclasses import dataclass
from functools import lru_cache
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from io import BytesIO
import json
import mmap
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from threading import Lock
from urllib.error import URLError
from urllib.parse import urlencode, urlsplit
from urllib.request import Request, urlopen
from zipfile import ZIP_DEFLATED, ZipFile

from pmtiles.reader import Reader

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build_content_pack import SECTIONS, SURVIVAL_TOPICS
from build_map_pack import (
    MAP_VIEWPORT,
    STREET_OVERZOOM,
    render_street_levels,
    street_frame,
    street_levels,
    street_size,
    topo_levels,
    valid_street_size,
    write_pack,
)

from color_street import color_plan, write_tiles, preview_tiles
from vector_pack import write_pack as write_vector_pack
from color_topo import topo_plan, write_topo_tiles, MIN_ZOOM as TOPO_MIN_ZOOM, MAX_ZOOM as TOPO_MAX_ZOOM

WEB = Path(__file__).resolve().parent
PROJECT = WEB.parents[1]
PILOT_ZIP = PROJECT / "output/firmware-pilot/preppercache-pocket-pilot-sd.zip"
STREET_SOURCE = "https://data.source.coop/protomaps/openstreetmap/v4.pmtiles"
TOPO_CATALOG = "https://tnmaccess.nationalmap.gov/api/v1/products"
TOPO_HOST = "prd-tnm.s3.amazonaws.com"
TOPO_DIRECTORY = "/StagedProducts/Maps/USTopo/PDF/"
STREET_CREDIT = "© OpenStreetMap contributors (ODbL)"
STREET_FOLDER = "Regional Street Maps"
TOPO_FOLDER = "Topographical Maps"
MAX_MAPS = 16
MAX_ZOOM_LEVELS = 8
MAX_BODY = 64 * 1024
MAX_PDF = 80 * 1024 * 1024
RANGE_SIZE = 128 * 1024
MAX_STREET_DOWNLOAD = 96 * 1024 * 1024
EXPORT_LOCK = Lock()
PROGRESS_LOCK = Lock()
PROGRESS = {}
STATIC = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/sd-card": ("sd-card.html", "text/html; charset=utf-8"),
    "/preppercache-pocket-mark.svg": (PROJECT / "assets/branding/preppercache-pocket-mark.svg", "image/svg+xml"),
    "/style.css": ("style.css", "text/css; charset=utf-8"),
    "/map.js": ("map.js", "text/javascript; charset=utf-8"),
    "/vendor/leaflet.js": ("vendor/leaflet.js", "text/javascript; charset=utf-8"),
    "/vendor/leaflet.css": ("vendor/leaflet.css", "text/css; charset=utf-8"),
    "/vendor/images/layers.png": ("vendor/images/layers.png", "image/png"),
    "/vendor/images/layers-2x.png": ("vendor/images/layers-2x.png", "image/png"),
}


def empty_card_zip():
    folders = (*SECTIONS, *(f"Survival/{topic}" for topic in SURVIVAL_TOPICS),
               "Maps", f"Maps/{STREET_FOLDER}", f"Maps/{TOPO_FOLDER}", "Sources")
    content = BytesIO()
    with ZipFile(content, "w") as archive:
        archive.mkdir("PrepperCache/")
        for folder in folders:
            archive.mkdir(f"PrepperCache/{folder}/")
    return content.getvalue()


@dataclass(frozen=True)
class Source:
    path: Path | None
    pmtiles: str | None
    bounds: tuple[float, float, float, float]
    min_zoom: int
    max_zoom: int


def open_source(path, cli):
    if path is None:
        return Source(None, cli, (-180, -85, 180, 85), 5, 15)
    with path.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
        reader = Reader(lambda offset, length: data[offset:offset + length])
        header = reader.header()
        layers = {layer["id"] for layer in reader.metadata().get("vector_layers", [])}
        if "roads" not in layers:
            raise ValueError("Choose a Protomaps vector PMTiles archive with a roads layer.")
    bounds = tuple(header[key] / 1e7 for key in ("min_lon_e7", "min_lat_e7", "max_lon_e7", "max_lat_e7"))
    return Source(path, cli, bounds, header["min_zoom"], header["max_zoom"])


def bounds_from(value):
    try:
        if not isinstance(value, list) or len(value) != 4 or any(type(v) not in (int, float) for v in value):
            raise ValueError
        west, south, east, north = (round(float(v), 6) for v in value)
        if not (-180 <= west < east <= 180 and -85 <= south < north <= 85):
            raise ValueError
        return west, south, east, north
    except (ValueError, OverflowError):
        raise ValueError("Select an area within 85° latitude that stays on one side of the date line.") from None


def street_zoom_plan(source, bounds, details):
    if type(details) is not int or not 1 <= details <= MAX_ZOOM_LEVELS:
        raise ValueError("Choose one to eight street-map zoom levels.")
    west, south, east, north = bounds
    sw, ss, se, sn = source.bounds
    if west < sw or south < ss or east > se or north > sn:
        raise ValueError("Select a region inside the street archive’s coverage.")
    suitable = []
    max_display_zoom = min(22, source.max_zoom + STREET_OVERZOOM)
    for zoom in range(source.min_zoom, max_display_zoom + 1):
        size = street_size(street_frame(bounds, zoom))
        if valid_street_size(size):
            suitable.append((zoom, size))
    if not suitable:
        raise ValueError("Select a smaller area with usable map detail.")
    last = len(suitable) - 1
    view_width, view_height = MAP_VIEWPORT
    start = next((i for i, (_, (width, height)) in enumerate(suitable)
                  if 2 * min(width, view_width) * min(height, view_height) >= view_width * view_height), last)
    count = min(details, len(suitable))
    start = min(start, last - count + 1)
    # Preserve the opening scale and finest detail when only a few levels are requested.
    indices = [last] if count == 1 else [start + round(i * (last - start) / (count - 1)) for i in range(count)]
    return {
        "zooms": [suitable[i][0] for i in indices],
        "areaMaxZoom": suitable[-1][0],
        "sourceMaxZoom": source.max_zoom,
        "maxDisplayZoom": max_display_zoom,
    }


def safe_pdf_url(url):
    parsed = urlsplit(url)
    return (parsed.scheme == "https" and parsed.netloc == TOPO_HOST and parsed.path.startswith(TOPO_DIRECTORY)
            and not parsed.query and not parsed.fragment and parsed.path.lower().endswith(".pdf")
            and not any(part in (".", "..") for part in parsed.path.split("/")))


def upstream(url):
    return urlopen(Request(url, headers={"User-Agent": "PrepperCachePocketMapExporter/0.1"}), timeout=25)


def public_street_reader(on_download=None):
    """Read only the archive blocks touched by one regional render."""
    total = None
    etag = None
    downloaded = 0

    @lru_cache(maxsize=128)
    def block(start):
        nonlocal total, etag, downloaded
        end = start + RANGE_SIZE - 1
        if total is not None:
            end = min(end, total - 1)
        if end < start or downloaded + end - start + 1 > MAX_STREET_DOWNLOAD:
            raise ValueError("Select a smaller street region or fewer zoom levels.")
        headers = {"Range": f"bytes={start}-{end}", "Accept-Encoding": "identity",
                   "User-Agent": "PrepperCachePocketMapExporter/0.1"}
        if etag:
            headers["If-Match"] = etag
        with urlopen(Request(STREET_SOURCE, headers=headers), timeout=20) as response:
            match = re.fullmatch(r"bytes (\d+)-(\d+)/(\d+)", response.headers.get("Content-Range", ""))
            if response.status != 206 or not match:
                raise ValueError("The street archive is unavailable for regional downloads. Try again shortly.")
            first, last, size = map(int, match.groups())
            tag = response.headers.get("ETag")
            if (first, last) != (start, min(end, size - 1)) or (total is not None and (total, etag) != (size, tag)):
                raise ValueError("The street archive changed during export. Try again.")
            expected = last - first + 1
            data = response.read(expected + 1)
            if len(data) != expected:
                raise ValueError("The street archive returned an incomplete download. Try again.")
            total, etag = size, tag
            downloaded += len(data)
            if on_download:
                on_download(downloaded)
            return data

    def read(offset, length):
        result = bytearray()
        while length:
            start = offset // RANGE_SIZE * RANGE_SIZE
            index = offset - start
            chunk = block(start)[index:index + length]
            if not chunk:
                raise ValueError("The street archive contains an invalid tile reference.")
            result.extend(chunk)
            offset += len(chunk)
            length -= len(chunk)
        return bytes(result)

    return Reader(read)


@lru_cache(maxsize=24)
def topo_catalog(bounds):
    west, south, east, north = bounds
    if east-west > 3 or north-south > 3:
        raise ValueError("Select a smaller US Topo area, up to 3° in each direction.")
    args = urlencode({"datasets": "US Topo", "bbox": ",".join(map(str, bounds)), "max": 250, "outputFormat": "JSON"})
    with upstream(f"{TOPO_CATALOG}?{args}") as response:
        data = json.loads(response.read(5 * 1024 * 1024))
    if int(data.get("total", 0)) > 250:
        raise ValueError("The USGS catalog returned too many editions. Draw a smaller area.")
    sheets = []
    for row in data.get("items", []):
        url = row.get("downloadURL") or ""
        identifier = row.get("sourceId")
        box = row.get("boundingBox") or {}
        if not identifier or not safe_pdf_url(url) or not all(k in box for k in ("minX", "minY", "maxX", "maxY")):
            continue
        extent = [box[k] for k in ("minX", "minY", "maxX", "maxY")]
        if not (west < extent[2] and east > extent[0] and south < extent[3] and north > extent[1]):
            continue
        state = urlsplit(url).path.split("/")[-2]
        name = re.split(r"\s+map for\s+", row["title"], maxsplit=1)[-1].split(",")[0]
        date = row.get("publicationDate") or ""
        sheets.append({"id": identifier, "name": name, "state": state, "date": date, "bounds": extent, "url": url})
    return sheets


def topo_sheets(bounds):
    latest = {}
    for sheet in topo_catalog(bounds):
        key = tuple(sheet["bounds"])
        if key not in latest or sheet["date"] > latest[key]["date"]:
            latest[key] = sheet
    return sorted(latest.values(), key=lambda item: item["name"].casefold())


def safe_name(value):
    if not isinstance(value, str) or not 1 <= len(value.strip()) <= 64:
        raise ValueError("Enter a map name with 1 to 64 characters.")
    name = value.strip()
    if (name.endswith(".") or name.startswith(".") or re.search(r'[<>:"/\\|?*\x00-\x1f]', name)
            or re.fullmatch(r"CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9]", name.split(".")[0], re.I)):
        raise ValueError("Choose a map name that can be used as a microSD folder.")
    return name


def plan_export(source, entries):
    if not isinstance(entries, list) or not 1 <= len(entries) <= MAX_MAPS:
        raise ValueError("Save between 1 and 16 maps before exporting.")
    jobs = {}
    for entry in entries:
        if not isinstance(entry, dict):
            raise ValueError("Invalid saved map.")
        bounds = bounds_from(entry.get("bounds"))
        name = safe_name(entry.get("name"))
        if entry.get("kind") == "street":
            key = ("street", name.casefold())
            if key in jobs:
                raise ValueError(f"Street map name already used: {name}")
            zooms = street_zoom_plan(source, bounds, entry.get("details"))["zooms"]
            jobs[key] = (STREET_FOLDER, name, bounds, zooms)
        elif entry.get("kind") == "topo":
            selected = entry.get("sheets")
            if not isinstance(selected, list) or not 1 <= len(selected) <= MAX_MAPS or not all(isinstance(s, str) for s in selected):
                raise ValueError("Choose the US Topo sheets to export.")
            available = {sheet["id"]: sheet for sheet in topo_catalog(bounds)}
            for identifier in selected:
                if identifier not in available:
                    raise ValueError(f"USGS sheet selection changed for {name}. Remove it and find sheets again.")
                sheet = available[identifier]
                label = safe_name(f'{sheet["name"]} ({sheet["state"]})')
                key = ("topo", label.casefold())
                job = (TOPO_FOLDER, label, sheet)
                if key in jobs and jobs[key] != job:
                    raise ValueError(f"Two USGS sheets have the same name: {label}")
                jobs[key] = job
        else:
            raise ValueError("Choose street maps or US Topo.")
    if len(jobs) > MAX_MAPS:
        raise ValueError("This export is limited to 16 individual maps and topo sheets.")
    return list(jobs.values())


def render_job(source, job, temp, preview=False, report=None, downloaded=None):
    if job[0] == STREET_FOLDER:
        _, _, bounds, zooms = job
        if preview:
            zooms = zooms[-1:]
        file = source.path
        if report:
            report(f"Reading and rendering {job[1]}")
        if file is None and source.pmtiles:
            if report:
                report(f"Downloading source data for {job[1]}")
            file = temp / "region.pmtiles"
            file.unlink(missing_ok=True)
            result = subprocess.run([source.pmtiles, "extract", STREET_SOURCE, str(file),
                                     "--bbox=" + ",".join(map(str, bounds)),
                                     f"--minzoom={min(zooms[0], source.max_zoom)}",
                                     f"--maxzoom={min(zooms[-1], source.max_zoom)}"],
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=150)
            if result.returncode:
                raise ValueError("Protomaps could not export this area. Try again or use a smaller region.")
        archive_source = STREET_SOURCE if source.path is None else source.path.name
        provenance = f"Protomaps basemap · {archive_source}\n{STREET_CREDIT}\nhttps://www.openstreetmap.org/copyright"
        if report:
            report(f"Rendering {job[1]}")
        levels = (street_levels(file, bounds, zooms) if file else
                  render_street_levels(public_street_reader(downloaded), bounds, zooms))
        return levels, STREET_CREDIT, provenance
    sheet = job[2]
    file = temp / "topo.pdf"
    if report:
        report(f"Downloading US Topo sheet: {job[1]}")
    with upstream(sheet["url"]) as response:
        if not safe_pdf_url(response.geturl()):
            raise ValueError("USGS returned an unexpected PDF location.")
        with file.open("wb") as output:
            size = 0
            while chunk := response.read(256 * 1024):
                size += len(chunk)
                if size > MAX_PDF:
                    raise ValueError("The USGS PDF is too large to convert.")
                output.write(chunk)
                if downloaded:
                    downloaded(size)
    if report:
        report(f"Rendering US Topo sheet: {job[1]}")
    if not shutil.which("pdftoppm"):
        raise ValueError("The host needs Poppler’s pdftoppm to convert US Topo PDFs.")
    credit = "USGS US Topo"
    return topo_levels(file, 212), credit, f'{job[1]} · {sheet["date"]}\n{sheet["url"]}'


class MapHandler(BaseHTTPRequestHandler):
    def log_request(self, code="-", size="-"):
        if self.path.startswith("/api/progress/") and code == 200:
            return
        super().log_request(code, size)

    def send_bytes(self, data, content_type, status=200, *, filename=None):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        if filename is not None:
            self.send_header("Content-Disposition", f'attachment; filename="{filename}"')
        self.end_headers()
        self.wfile.write(data)

    def json_response(self, data, status=200):
        self.send_bytes(json.dumps(data, ensure_ascii=False).encode(), "application/json; charset=utf-8", status)

    def local_request(self):
        host = f"127.0.0.1:{self.server.server_port}"
        return self.headers.get("Host") == host and self.headers.get("Origin", f"http://{host}") == f"http://{host}"

    def report(self, stage, completed=None, total=None, unit=None):
        with PROGRESS_LOCK:
            if getattr(self, "progress_id", None) and PROGRESS.get("id") == self.progress_id:
                PROGRESS.update(stage=stage, completed=completed, total=total, unit=unit)

    def report_download(self, size):
        with PROGRESS_LOCK:
            if getattr(self, "progress_id", None) and PROGRESS.get("id") == self.progress_id:
                PROGRESS["sourceBytes"] = size

    def do_GET(self):
        if not self.local_request():
            return self.send_error(403)
        match = re.fullmatch(r"/api/progress/([a-f0-9-]{36})", self.path)
        if match:
            with PROGRESS_LOCK:
                progress = dict(PROGRESS) if PROGRESS.get("id") == match.group(1) else {}
            return self.json_response(progress)
        if self.path == "/api/config":
            source = self.server.source
            return self.json_response({"coverage": source.bounds if source.path else None, "streetAvailable": True, "minZoom": source.min_zoom, "colorMaxZoom": min(17,source.max_zoom+2), "vectorMaxZoom": min(16,source.max_zoom), "topoMinZoom": TOPO_MIN_ZOOM, "topoMaxZoom": TOPO_MAX_ZOOM})
        if self.path == "/downloads/sd-card-folders.zip":
            return self.send_bytes(empty_card_zip(), "application/zip", filename="PrepperCache-Pocket-SD-Folders.zip")
        if self.path == "/downloads/pilot-sd-card.zip":
            try:
                data = PILOT_ZIP.read_bytes()
            except FileNotFoundError:
                return self.send_error(404, "The pilot pack is missing. Use the folder template to set up your card.")
            return self.send_bytes(data, "application/zip", filename=PILOT_ZIP.name)
        asset = STATIC.get(urlsplit(self.path).path)
        if asset is None:
            return self.send_error(404)
        filename, content_type = asset
        self.send_bytes((WEB/filename).read_bytes(), content_type)

    def do_POST(self):
        if not self.local_request():
            return self.send_error(403)
        if self.path not in ("/api/street", "/api/color-street", "/api/color-topo", "/api/sheets", "/api/export", "/api/preview"):
            return self.send_error(404)
        try:
            size = int(self.headers.get("Content-Length", "0"))
            if self.headers.get_content_type() != "application/json" or not 0 < size <= MAX_BODY:
                raise ValueError("Invalid map selection request.")
            data = json.loads(self.rfile.read(size))
            if not isinstance(data, dict):
                raise ValueError("Invalid map selection request.")
            source = self.server.source
            if self.path == "/api/street":
                return self.json_response(street_zoom_plan(source, bounds_from(data.get("bounds")), data.get("details")))
            if self.path == "/api/color-street":
                return self.json_response(color_plan(source, bounds_from(data.get("bounds")),
                                                     data.get("minZoom"), data.get("maxZoom")))
            if self.path == "/api/color-topo":
                return self.json_response(topo_plan(bounds_from(data.get("bounds")),
                                                    data.get("minZoom"), data.get("maxZoom")))
            if self.path == "/api/sheets":
                sheets = topo_sheets(bounds_from(data.get("bounds")))
                return self.json_response({"sheets": [{k:v for k,v in s.items() if k != "url"} for s in sheets]})
            progress_id = data.get("progressId")
            if progress_id is not None and (not isinstance(progress_id, str) or
                    not re.fullmatch(r"[a-f0-9-]{36}", progress_id)):
                raise ValueError("Invalid progress identifier.")
            if not EXPORT_LOCK.acquire(blocking=False):
                return self.json_response({"error": "A map is already being generated. Try again when it finishes."}, 409)
            try:
                self.progress_id = progress_id
                with PROGRESS_LOCK:
                    PROGRESS.clear()
                    if progress_id:
                        PROGRESS.update(id=progress_id, stage="Preparing map selection", sourceBytes=0)
                self.generate(source, data)
                self.report("Complete")
            except Exception:
                self.report("Map generation failed")
                raise
            finally:
                EXPORT_LOCK.release()
        except (BrokenPipeError, ConnectionResetError):
            return
        except (ValueError, TypeError, KeyError) as error:
            self.json_response({"error": str(error)}, 400)
        except (URLError, OSError, subprocess.SubprocessError) as error:
            self.log_error("%s", error)
            self.json_response({"error": "The map source or converter is unavailable. Try again or check the host setup."}, 502)

    def generate_color(self, source, data):
        entries = data.get("entries")
        if not isinstance(entries, list) or len(entries) != 1 or not isinstance(entries[0], dict):
            raise ValueError("Choose one color region per export.")
        entry = entries[0]
        if entry.get("kind") not in ("street", "topo"):
            raise ValueError("Choose street or topographic maps.")
        safe_name(entry.get("name"))
        bounds = bounds_from(entry.get("bounds"))
        if entry["kind"] == "topo":
            return self.generate_topo(entry, bounds)
        plan = color_plan(source, bounds, entry.get("minZoom"), entry.get("maxZoom"))
        preview = self.path == "/api/preview"
        zooms = plan["zooms"][-1:] if preview else plan["zooms"]
        provenance = f"Protomaps basemap · {source.path.name if source.path else STREET_SOURCE}\nhttps://www.openstreetmap.org/copyright"
        with TemporaryDirectory(prefix="preppercache-color-") as directory:
            temp = Path(directory)
            root = temp / "maps" / "street"
            self.report("Opening local map archive" if source.path else "Connecting to map source")
            if source.path:
                with source.path.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as archive:
                    write_tiles(Reader(lambda offset, length: archive[offset:offset+length]),
                                bounds, zooms, root, STREET_CREDIT, provenance, preview, self.report)
            else:
                write_tiles(public_street_reader(self.report_download), bounds, zooms, root, STREET_CREDIT, provenance, preview, self.report)
            if preview:
                self.report("Preparing preview image")
                content = BytesIO()
                preview_tiles(root, bounds, zooms[-1]).save(content, "PNG")
                return self.send_bytes(content.getvalue(), "image/png")
            self.send_zip(temp, temp / "maps", "PrepperCache-Color-Street.zip")

    def generate_topo(self, entry, bounds):
        plan = topo_plan(bounds, entry.get("minZoom"), entry.get("maxZoom"))
        preview = self.path == "/api/preview"
        zooms = plan["zooms"][-1:] if preview else plan["zooms"]
        with TemporaryDirectory(prefix="preppercache-topo-") as directory:
            temp = Path(directory)
            root = temp / "maps" / "topo"
            write_topo_tiles(bounds, zooms, root, preview, self.report, self.report_download)
            if preview:
                self.report("Preparing preview image")
                content = BytesIO()
                preview_tiles(root, bounds, zooms[-1]).save(content, "PNG")
                return self.send_bytes(content.getvalue(), "image/png")
            self.send_zip(temp, temp / "maps", "PrepperCache-Color-Topo.zip")

    def generate_vector(self, source, data):
        if self.path != "/api/export":
            raise ValueError("Vector previews use the Pocket map portal.")
        bounds = bounds_from(data.get("bounds"))
        low, high = data.get("minZoom"), data.get("maxZoom")
        with TemporaryDirectory(prefix="preppercache-vector-") as directory:
            output = Path(directory) / "PrepperCache-Vector.zip"
            self.report("Opening vector source")
            options = dict(progress=self.report, source_name=source.path.name if source.path else STREET_SOURCE,
                           max_tiles=25000,indexed=data.get("indexed") is True)
            if source.path:
                with source.path.open("rb") as stream, mmap.mmap(stream.fileno(),0,access=mmap.ACCESS_READ) as archive:
                    write_vector_pack(Reader(lambda offset,length:archive[offset:offset+length]),bounds,low,high,output,**options)
            else:
                write_vector_pack(public_street_reader(self.report_download),bounds,low,high,output,**options)
            self.report("Sending vector ZIP to browser")
            self.send_response(200)
            self.send_header("Content-Type","application/zip")
            self.send_header("Content-Disposition",f'attachment; filename="{output.name}"')
            self.send_header("Content-Length",str(output.stat().st_size))
            self.send_header("Cache-Control","no-store")
            self.end_headers()
            with output.open("rb") as stream:
                shutil.copyfileobj(stream,self.wfile)

    def generate(self, source, data):
        if data.get("target") == "vector":
            return self.generate_vector(source,data)
        if data.get("target", "eink") == "color":
            return self.generate_color(source, data)
        if data.get("target", "eink") != "eink":
            raise ValueError("Choose a supported Pocket device.")
        jobs = plan_export(source, data.get("entries"))
        with TemporaryDirectory(prefix="preppercache-map-") as directory:
            temp = Path(directory)
            if self.path == "/api/preview":
                levels, _, _ = render_job(source, jobs[0], temp, preview=True, report=self.report, downloaded=self.report_download)
                image = levels[0]
                if jobs[0][0] == STREET_FOLDER:
                    width, height = (min(actual, view) for actual, view in zip(image.size, MAP_VIEWPORT))
                    left, top = (image.width - width) // 2, (image.height - height) // 2
                    image = image.crop((left, top, left + width, top + height))
                preview = temp / "preview.png"
                image.convert("1", dither=0).save(preview)
                return self.send_bytes(preview.read_bytes(), "image/png")

            root = temp / "PrepperCache" / "Maps"
            for index, job in enumerate(jobs, 1):
                def report(stage, completed=None, total=None, unit=None):
                    self.report(f"Map {index} of {len(jobs)} · {stage}", index - 1, len(jobs), "maps")
                self.report_download(0)
                levels, credit, provenance = render_job(source, job, temp, report=report, downloaded=self.report_download)
                report(f"Writing {job[1]}")
                write_pack(root/job[0]/job[1], levels, credit, provenance)
            self.send_zip(temp, root, "PrepperCache-Maps.zip")

    def send_zip(self, temp, root, filename):
        archive = temp / filename
        files = sorted(file for file in root.rglob("*") if file.is_file())
        self.report("Packaging SD-card ZIP", 0, len(files), "files")
        with ZipFile(archive, "w", ZIP_DEFLATED, compresslevel=5) as output:
            for index, file in enumerate(files, 1):
                output.write(file, file.relative_to(temp))
                self.report("Packaging SD-card ZIP", index, len(files), "files")
        self.report("Sending ZIP to browser")
        self.send_response(200)
        self.send_header("Content-Type", "application/zip")
        self.send_header("Content-Disposition", f'attachment; filename="{filename}"')
        self.send_header("Content-Length", str(archive.stat().st_size))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        with archive.open("rb") as output:
            shutil.copyfileobj(output, self.wfile)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--street-source", type=Path, help="Use a local Protomaps PMTiles archive")
    parser.add_argument("--pmtiles-cli", default=shutil.which("pmtiles"),
                        help="Optional path to a PMTiles CLI for extracting online regions")
    args = parser.parse_args()
    try:
        source = open_source(args.street_source, args.pmtiles_cli)
        with ThreadingHTTPServer(("127.0.0.1", args.port), MapHandler) as server:
            server.source = source
            print(f"PrepperCache Pocket toolkit at http://127.0.0.1:{server.server_port}/", flush=True)
            server.serve_forever()
    except KeyboardInterrupt:
        return


if __name__ == "__main__":
    main()
