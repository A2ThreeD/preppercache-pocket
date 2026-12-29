# PrepperCache Pocket Map Exporter
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Exercise real PMTiles decoding, geographic alignment and SD ZIP export."""

from io import BytesIO
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
from email.message import Message
import unittest
from zipfile import ZipFile

from PIL import Image
from mapbox_vector_tile import encode
from pmtiles.tile import Compression, TileType, zxy_to_tileid
from pmtiles.writer import Writer

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from app import MapHandler, open_source
from color_street import color_plan, tile_bounds


class ColorStreetTest(unittest.TestCase):
    def test_export(self):
        # One source tile at z=2, x=1, y=1. The road is at its center,
        # the water polygon fills the upper-left quarter.
        features = [
            {"name": "roads", "features": [{"geometry": {"type": "LineString",
                "coordinates": [[0, 2048], [4096, 2048]]},
                "properties": {"kind": "highway"}}]},
            {"name": "water", "features": [{"geometry": {"type": "Polygon",
                "coordinates": [[[0, 0], [2048, 0], [2048, 2048], [0, 2048], [0, 0]]]},
                "properties": {"kind": "water"}}]},
        ]
        payload = encode(features, default_options={"y_coord_down": True})
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.pmtiles"
            with path.open("wb") as f:
                writer = Writer(f)
                writer.write_tile(zxy_to_tileid(2, 1, 1), payload)
                writer.finalize({"tile_type": TileType.MVT, "tile_compression": Compression.NONE,
                                 "min_lon_e7": -900000000, "min_lat_e7": 0,
                                 "max_lon_e7": 0, "max_lat_e7": 665000000},
                                {"vector_layers": [{"id": "roads"}, {"id": "water"}]})
            source = open_source(path, None)
            bounds = [-80, 5, -10, 60]
            plan = color_plan(source, bounds, 2, 4)
            self.assertEqual(plan["tileCount"], 21)
            with self.assertRaises(ValueError):
                color_plan(source, bounds, 2, 5)
            progress_id = "12345678-1234-1234-1234-123456789abc"
            snapshots = []

            def make_handler(path, payload=b""):
                handler = MapHandler.__new__(MapHandler)
                handler.path = path
                handler.server = SimpleNamespace(source=source, server_port=8765)
                handler.headers = Message()
                handler.headers["Host"] = "127.0.0.1:8765"
                handler.headers["Content-Type"] = "application/json"
                handler.headers["Content-Length"] = str(len(payload))
                handler.rfile = BytesIO(payload)
                handler.wfile = BytesIO()
                handler.send_response = lambda code: setattr(handler, "status", code)
                handler.send_header = lambda *args: None
                handler.end_headers = lambda: None
                return handler

            def post(endpoint, data):
                payload = json.dumps(data).encode()
                handler = make_handler("/api/" + endpoint, payload)
                if data.get("progressId"):
                    original_report = handler.report

                    def report(*args):
                        original_report(*args)
                        poll = make_handler("/api/progress/" + progress_id)
                        poll.do_GET()
                        self.assertEqual(poll.status, 200)
                        snapshots.append(json.loads(poll.wfile.getvalue()))
                    handler.report = report
                handler.do_POST()
                self.assertEqual(handler.status, 200, handler.wfile.getvalue()[:200])
                return handler.wfile.getvalue()

            entry = {"kind": "street", "name": "Test", "bounds": bounds, "minZoom": 2, "maxZoom": 4}
            result = json.loads(post("color-street", entry))
            self.assertEqual(result, plan)
            data = {"target": "color", "entries": [entry], "progressId": progress_id}
            with ZipFile(BytesIO(post("export", data))) as archive:
                names = set(archive.namelist())
                expected = set()
                for z in plan["zooms"]:
                    x0, y0, x1, y1 = tile_bounds(bounds, z)
                    expected.update(f"maps/street/{z}/{x}/{y}.jpg"
                                    for x in range(x0, x1) for y in range(y0, y1))
                self.assertEqual(names, expected | {"maps/street/center.txt", "maps/street/attribution.txt"})
                lat, lon, start, low, high = archive.read("maps/street/center.txt").decode().split()
                self.assertEqual((float(lat), float(lon), int(low), int(high)), (32.5, -45., 2, 4))
                self.assertIn(int(start), plan["zooms"])
                for name in expected:
                    with Image.open(BytesIO(archive.read(name))) as im:
                        self.assertEqual((im.format, im.size, im.mode), ("JPEG", (256, 256), "RGB"))
                        self.assertFalse(im.info.get("progressive"))
                with Image.open(BytesIO(archive.read("maps/street/2/1/1.jpg"))) as im:
                    # Upper left is water. The road is horizontally centered.
                    self.assertGreater(im.getpixel((64, 64))[2], im.getpixel((64, 64))[0])
                    self.assertGreater(im.getpixel((128, 128))[0], im.getpixel((128, 128))[2] + 50)
                # On overzoom the source center road lies at a tile boundary.
                with Image.open(BytesIO(archive.read("maps/street/4/5/6.jpg"))) as im:
                    self.assertGreater(im.getpixel((128, 0))[0], im.getpixel((128, 0))[2] + 50)
            tiles = [p for p in snapshots if p.get("unit") == "tiles"]
            self.assertEqual(tiles[0]["completed"], 0)
            self.assertEqual(tiles[-1]["completed"], plan["tileCount"])
            self.assertTrue(all(p["total"] == plan["tileCount"] for p in tiles))
            self.assertEqual([p["completed"] for p in tiles], sorted(p["completed"] for p in tiles))
            files = [p for p in snapshots if p.get("unit") == "files"]
            self.assertEqual(files[-1]["completed"], plan["tileCount"] + 2)
            self.assertEqual(files[-1]["completed"], files[-1]["total"])
            self.assertEqual(snapshots[-1]["stage"], "Complete")
            unknown = make_handler("/api/progress/12345678-1234-1234-1234-123456789abd")
            unknown.do_GET()
            self.assertEqual(json.loads(unknown.wfile.getvalue()), {})
            snapshots.clear()
            with Image.open(BytesIO(post("preview", data))) as im:
                self.assertEqual(im.size, (320, 360))
                self.assertEqual(im.mode, "RGB")
            tiles = [p for p in snapshots if p.get("unit") == "tiles"]
            self.assertEqual(tiles[-1]["completed"], tiles[-1]["total"])
            self.assertLess(tiles[-1]["total"], plan["tileCount"])
            # The existing e-ink exporter must still produce its original format.
            eink = {"entries": [{"kind": "street", "name": "Reader", "bounds": bounds, "details": 2}]}
            with ZipFile(BytesIO(post("export", eink))) as archive:
                self.assertTrue(archive.read("PrepperCache/Maps/Regional Street Maps/Reader/map.txt").startswith(b"PCMAP1"))


if __name__ == "__main__":
    unittest.main()
