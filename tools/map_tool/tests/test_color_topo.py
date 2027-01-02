# PrepperCache Pocket Map Exporter
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Check the topographic export API with deterministic synthetic USGS tiles."""

from email.message import Message
from io import BytesIO
import json
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch
from zipfile import ZipFile

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import app
import color_topo
from color_street import tile_bounds


class ColorTopoTest(unittest.TestCase):
    bounds = [-122.7, 45.5, -122.3, 45.8]

    def setUp(self):
        self.entry = {"kind": "topo", "name": "Test topo", "bounds": self.bounds,
                      "minZoom": 10, "maxZoom": 13}
        self.data = {"target": "color", "entries": [self.entry]}
        self.calls = []

    def tile(self, z, x, y):
        self.calls.append((z, x, y))
        image = Image.new("RGBA", (256, 256), (50, 180, 90, 255))
        image.putpixel((0, 0), (0, 0, 0, 0))
        out = BytesIO()
        image.save(out, "PNG")
        return out.getvalue()

    def post(self, endpoint, data):
        handler = app.MapHandler.__new__(app.MapHandler)
        handler.path = "/api/" + endpoint
        # Deliberately incompatible street coverage/zoom range: topo is independent.
        handler.server = SimpleNamespace(source=app.Source(None, None, (0, 0, 1, 1), 6, 7), server_port=8765)
        raw = json.dumps(data).encode()
        handler.headers = Message()
        handler.headers["Host"] = "127.0.0.1:8765"
        handler.headers["Content-Type"] = "application/json"
        handler.headers["Content-Length"] = str(len(raw))
        handler.rfile = BytesIO(raw)
        handler.wfile = BytesIO()
        handler.send_response = lambda code: setattr(handler, "status", code)
        handler.send_header = lambda *args: None
        handler.end_headers = lambda: None
        self.progress = []
        handler.report = lambda *args: self.progress.append(args)
        handler.do_POST()
        return handler.status, handler.wfile.getvalue()

    def mocked_writer(self, *args):
        return color_topo.write_topo_tiles(*args, fetch=self.tile)

    def test_export_preview_and_alignment(self):
        code, payload = self.post("color-topo", self.entry)
        self.assertEqual(code, 200)
        plan = json.loads(payload)
        expected = set()
        for z in plan["zooms"]:
            x0, y0, x1, y1 = tile_bounds(self.bounds, z)
            expected.update((z, x, y) for x in range(x0, x1) for y in range(y0, y1))
        self.assertEqual(plan["tileCount"], len(expected))
        with patch.object(app, "write_topo_tiles", self.mocked_writer):
            code, payload = self.post("export", self.data)
            self.assertEqual(code, 200, payload[:200])
            self.assertEqual(len(self.calls), len(expected))
            self.assertEqual(set(self.calls), expected)
            with ZipFile(BytesIO(payload)) as archive:
                self.assertEqual(set(archive.namelist()), {
                    f"maps/topo/{z}/{x}/{y}.jpg" for z, x, y in expected
                } | {"maps/topo/center.txt", "maps/topo/attribution.txt"})
                lat, lon, start, low, high = archive.read("maps/topo/center.txt").decode().split()
                self.assertAlmostEqual(float(lat), 45.65)
                self.assertAlmostEqual(float(lon), -122.5)
                self.assertEqual((int(low), int(high)), (10, 13))
                self.assertIn(int(start), plan["zooms"])
                self.assertIn(b"U.S. Geological Survey", archive.read("maps/topo/attribution.txt"))
                z, x, y = next(iter(expected))
                with Image.open(BytesIO(archive.read(f"maps/topo/{z}/{x}/{y}.jpg"))) as im:
                    self.assertEqual((im.format, im.size, im.mode), ("JPEG", (256, 256), "RGB"))
                    self.assertFalse(im.info.get("progressive"))
                    self.assertGreater(im.getpixel((100, 100))[1], 150)
            counts = [p for p in self.progress if len(p) == 4 and p[3] == "tiles"]
            self.assertEqual(counts[0][1], 0)
            self.assertEqual(counts[-1][1:3], (len(expected), len(expected)))
            self.calls.clear()
            code, payload = self.post("preview", self.data)
            self.assertEqual(code, 200)
            with Image.open(BytesIO(payload)) as im:
                self.assertEqual(im.size, (320, 360))
            self.assertLess(len(self.calls), len(expected))
            self.assertTrue(all(z == 13 for z, x, y in self.calls))

    def test_limits_and_failed_tile(self):
        for values in ({"minZoom": 4}, {"maxZoom": 18}, {"minZoom": True},
                       {"bounds": [-125, 25, -65, 49], "maxZoom": 17}):
            code, _ = self.post("color-topo", {**self.entry, **values})
            self.assertEqual(code, 400)
        with patch.object(app, "write_topo_tiles",
                          lambda *args: color_topo.write_topo_tiles(*args, fetch=lambda *a: b"not an image")):
            code, payload = self.post("export", self.data)
            self.assertEqual(code, 400)
            self.assertIn(b"Could not obtain USGS topo tile", payload)

    def test_arcgis_row_column_order(self):
        response = BytesIO(self.tile(12, 654, 1463))
        response.headers = Message()
        response.headers["Content-Type"] = "image/png"
        with patch.object(color_topo, "urlopen", return_value=response) as request, patch.object(color_topo.time, "sleep"):
            color_topo.fetch_tile(12, 654, 1463)
        self.assertTrue(request.call_args.args[0].full_url.endswith("/tile/12/1463/654"))


if __name__ == "__main__":
    unittest.main()
