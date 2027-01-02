#!/usr/bin/env python3
# PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
"""Guard the modular partition geometry and the legacy build split."""
import configparser
import csv
from pathlib import Path

root = Path(__file__).resolve().parents[1]
with (root / "partitions-16mb.csv").open() as source:
    rows = [
        [field.strip() for field in row]
        for row in csv.reader(line for line in source if not line.lstrip().startswith("#"))
        if row
    ]

expected = {
    "nvs": ("data", "nvs", 0x9000, 0x5000),
    "otadata": ("data", "ota", 0xE000, 0x2000),
    "app0": ("app", "ota_0", 0x10000, 0x400000),
    "app1": ("app", "ota_1", 0x410000, 0x400000),
    "content": ("data", "spiffs", 0x810000, 0x600000),
    "coredump": ("data", "coredump", 0xFF0000, 0x10000),
}
actual = {}
previous_end = 0x9000  # bootloader and partition table are outside this CSV
for label, kind, subtype, offset, size, flags in rows:
    offset, size = int(offset, 0), int(size, 0)
    assert label not in actual and not flags
    assert offset >= previous_end and offset + size <= 0x1000000
    assert size > 0 and offset % 0x1000 == size % 0x1000 == 0
    if kind == "app":
        assert offset % 0x10000 == 0
    actual[label] = kind, subtype, offset, size
    previous_end = offset + size
assert actual == expected
assert previous_end == 0x1000000

config = configparser.ConfigParser(interpolation=None, inline_comment_prefixes=(";",))
config.read(root / "platformio.ini")
assert config["common"]["board_build.partitions"] == "huge_app.csv"
for size in ("28", "35"):
    assert "board_build.partitions" not in config[f"env:preppercache-pocket-{size}"]
    profile = config[f"env:pocket-next-{size}"]
    assert profile["board_build.partitions"] == "partitions-16mb.csv"
    assert profile["board_build.filesystem"] == "littlefs"

print("16 MiB layout verified: two 4 MiB app slots, 6 MiB content; legacy profiles unchanged")
