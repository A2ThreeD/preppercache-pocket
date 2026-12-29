#!/usr/bin/env python3
# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
"""Copy an existing Crisis Codex SD pack locally, without replacing the Pocket portal."""
import argparse
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Path to Crisis Codex's sdcard directory")
    parser.add_argument("--destination", type=Path, default=ROOT / "sdcard")
    args = parser.parse_args()
    src = args.source.resolve()
    dest = args.destination.resolve()
    required = ("wiki/categories.tsv", "wiki/catalog.tsv", "library/catalog.tsv")
    for name in required:
        if not (src / name).is_file():
            parser.error(f"Missing source file: {src / name}")
    for name in ("wiki", "library"):
        if (dest / name).exists():
            parser.error(f"{dest / name} already exists; move it aside before importing.")
    dest.mkdir(parents=True, exist_ok=True)
    for name in ("wiki", "library"):
        shutil.copytree(src / name, dest / name, ignore=shutil.ignore_patterns(".DS_Store"))
    print(f"Reference content copied to {dest}. Existing portal/config files were not touched.")


if __name__ == "__main__":
    main()
