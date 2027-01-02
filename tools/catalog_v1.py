#!/usr/bin/env python3
# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
"""Optional, offline catalog validation and non-destructive legacy content migration."""
import argparse
import csv
import re
import shutil
import tempfile
from pathlib import Path

HEADERS = {
    "pack.csv": "schema_version,pack_id,pack_version,title,region,language".split(","),
    "categories.csv": "id,parent_id,title,sort_order,icon,color".split(","),
    "documents.csv": "id,category_id,title,path,format,sort_order,tags,source_id,review_status".split(","),
}
ID = re.compile(r"[A-Za-z0-9_-]{1,80}\Z")
PART = re.compile(r"[A-Za-z0-9_-][A-Za-z0-9_.-]*\Z")
IMAGE = re.compile(r"^!\[[^\]]*\]\((img/[A-Za-z0-9_-]{1,80}\.jpe?g)\)\s*$", re.M)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def confined(root, path):
    require(len(path.encode()) <= 180 and all(PART.fullmatch(p) for p in path.split("/")),
            f"Unsafe path: {path}")
    result = root.joinpath(*path.split("/"))
    require(result.resolve().is_relative_to(root.resolve()), f"Path leaves pack: {path}")
    return result


def rows(root, name):
    path = confined(root, name)
    require(0 < path.stat().st_size <= 32768, f"{name}: invalid size")
    with path.open(encoding="utf-8-sig", newline="") as file:
        records = list(csv.reader(file, strict=True))
    records = [r for r in records if r and r != [""]]
    require(records and records[0] == HEADERS[name], f"{name}: wrong header")
    for n, row in enumerate(records[1:], 2):
        require(len(row) == len(records[0]) and all(len(x.encode()) <= 512 and
                all(ord(ch) >= 32 and ord(ch) != 127 for ch in x) for x in row),
                f"{name}: malformed row {n}")
    return [dict(zip(records[0], r)) for r in records[1:]]


def write_rows(root, name, records):
    with (root / name).open("w", encoding="utf-8", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(HEADERS[name])
        writer.writerows(records)


def text_ok(value, limit, optional=False):
    return (optional and not value) or (bool(value.strip(" ")) and len(value.encode()) <= limit)


def order_ok(value):
    return bool(re.fullmatch(r"[0-9]{1,5}", value)) and int(value) <= 65535


def validate(root):
    pack = rows(root, "pack.csv")
    require(len(pack) == 1, "pack.csv: expected one metadata row")
    p = pack[0]
    require(p["schema_version"] == "1" and ID.fullmatch(p["pack_id"]) and
            text_ok(p["pack_version"], 40) and text_ok(p["title"], 100) and
            text_ok(p["region"], 80, True) and text_ok(p["language"], 20, True),
            "Invalid pack metadata")
    categories = rows(root, "categories.csv")
    documents = rows(root, "documents.csv")
    require(0 < len(categories) <= 64 and len(documents) <= 256, "Catalog count exceeds firmware limits")
    tree = {}
    for c in categories:
        key = c["id"]
        require(ID.fullmatch(key) and key not in tree and text_ok(c["title"], 100) and
                order_ok(c["sort_order"]) and (not c["icon"] or ID.fullmatch(c["icon"])) and
                (not c["color"] or re.fullmatch(r"#[0-9a-fA-F]{6}", c["color"])),
                f"Invalid category: {key}")
        tree[key] = c["parent_id"]
    for key in tree:
        parent, seen = key, set()
        while parent:
            require(parent in tree and parent not in seen and len(seen) < 5,
                    f"Invalid parent or depth: {key}")
            seen.add(parent)
            parent = tree[parent]
    ids = set()
    for d in documents:
        key, fmt = d["id"], d["format"]
        require(ID.fullmatch(key) and key not in ids and d["category_id"] in tree and
                text_ok(d["title"], 120) and order_ok(d["sort_order"]) and
                text_ok(d["tags"], 200, True) and text_ok(d["review_status"], 40, True) and
                (not d["source_id"] or ID.fullmatch(d["source_id"])) and
                fmt in {"md", "txt", "epub"} and d["path"].startswith("content/") and
                d["path"].endswith("." + fmt), f"Invalid document: {key}")
        ids.add(key)
        path = confined(root, d["path"])
        require(path.is_file() and path.stat().st_size > 0, f"Missing or empty document: {d['path']}")
        if fmt in {"md", "txt"}:
            require(path.stat().st_size <= 32768, f"Document exceeds 32 KiB: {d['path']}")
            path.read_text(encoding="utf-8-sig")
        if d["source_id"]:
            source = confined(root, "sources/" + d["source_id"] + ".md")
            require(source.is_file() and 0 < source.stat().st_size <= 32768, f"Missing or oversized source: {source}")
    print(f"Valid catalog: {len(categories)} categories, {len(documents)} documents")


def legacy_rows(path):
    with path.open(encoding="utf-8-sig") as file:
        for line in file:
            line = line.rstrip("\r\n")
            if line and not line.startswith("#"):
                yield line.split("\t")


def migrate(card, destination, include_books=False):
    """Make a new local copy. Never edit the source or replace a destination."""
    require(not destination.exists(), f"Destination already exists: {destination}")
    require(destination.parent.is_dir(), "Destination parent must exist")
    require(not destination.resolve().is_relative_to(card.resolve()),
            "Choose a destination outside the legacy card/source tree")
    stage = Path(tempfile.mkdtemp(prefix=".pocket-catalog-", dir=destination.parent))
    try:
        categories, documents, known, ids = [], [], set(), set()
        for row in legacy_rows(card / "wiki/categories.tsv"):
            require(len(row) >= 3, "Malformed legacy category row")
            key, title, color = row[:3]
            if key == "goodboy":
                key, title = "pets", "Pets"
            require(ID.fullmatch(key) and key not in known, f"Invalid category: {key}")
            known.add(key)
            categories.append([key, "", title, len(categories)*10, key, color])
        for row in legacy_rows(card / "wiki/catalog.tsv"):
            require(len(row) >= 3, "Malformed legacy article row")
            key, category, title = row[:3]
            if category == "goodboy":
                category = "pets"
            require(ID.fullmatch(key) and key not in ids and category in known, f"Invalid article: {key}")
            ids.add(key)
            rel = f"content/{category}/{key}.md"
            source = confined(card, f"wiki/articles/{key}.md")
            target = confined(stage, rel)
            require(source.is_file() and 0 < source.stat().st_size <= 32768, f"Cannot migrate: {source}")
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
            for image in IMAGE.findall(source.read_text(encoding="utf-8-sig")):
                src, dst = confined(card, "wiki/" + image), confined(stage, f"content/{category}/{image}")
                require(src.is_file(), f"Missing image: {src}")
                dst.parent.mkdir(parents=True, exist_ok=True)
                if not dst.exists():
                    shutil.copy2(src, dst)
            # Original article bytes and frontmatter remain intact. No license
            # or editorial approval is inferred from its presence on the card.
            record = confined(stage, f"sources/{key}.md")
            record.parent.mkdir(exist_ok=True)
            record.write_text(f"# Legacy source record\n\nOriginal local path: wiki/articles/{key}.md\n\n"
                              "Original document and frontmatter preserved. Publisher and reuse rights "
                              "require review before redistribution.\n", encoding="utf-8")
            documents.append([key, category, title, rel, "md", len(documents)*10, "", key, "unreviewed"])
        if include_books:
            root = "reference-books"
            require(root not in known, f"Category already exists: {root}")
            known.add(root)
            categories.append([root, "", "Reference books", len(categories)*10, "book", "#487C78"])
            for row in legacy_rows(card / "library/catalog.tsv"):
                require(len(row) >= 3, "Malformed legacy book row")
                key, title, count = row[:3]
                category = "book-" + key
                require(ID.fullmatch(key) and ID.fullmatch(category) and category not in known
                        and category not in ids and count.isdecimal() and 0 < int(count) <= 256,
                        f"Invalid book: {key}")
                known.add(category)
                categories.append([category, root, title, len(categories)*10, "book", "#487C78"])
                record = confined(stage, f"sources/{category}.md")
                record.parent.mkdir(exist_ok=True)
                require(not record.exists(), f"Duplicate source: {category}")
                description = row[4] if len(row) > 4 else ""
                record.write_text(f"# Legacy book source record\n\nOriginal local path: library/{key}/\n\n"
                                  f"Original catalog source note: {description}\n\n"
                                  "Original text preserved. Source note is transcribed, not independently "
                                  "verified. PDF, if present, remains in the original library.\n",
                                  encoding="utf-8")
                for part in range(1, int(count)+1):
                    part_id = f"{category}-{part:04d}"
                    require(ID.fullmatch(part_id) and part_id not in ids, f"Duplicate book part: {part_id}")
                    ids.add(part_id)
                    rel = f"content/{category}/{part:04d}.txt"
                    source = confined(card, f"library/{key}/{part:04d}.txt")
                    target = confined(stage, rel)
                    require(source.is_file() and 0 < source.stat().st_size <= 32768,
                            f"Cannot migrate: {source}")
                    target.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(source, target)
                    documents.append([part_id, category, f"Part {part} of {count}", rel,
                                      "txt", part*10, title, category, "unreviewed"])
        write_rows(stage, "pack.csv", [["1", "legacy-local", "1.0", "Migrated local library", "", ""]])
        write_rows(stage, "categories.csv", categories)
        write_rows(stage, "documents.csv", documents)
        validate(stage)
        require(not destination.exists(), "Destination appeared during migration")
        stage.rename(destination)
        print(f"Created {destination}; original files unchanged. For local use only pending rights review.")
    finally:
        if stage.exists():
            shutil.rmtree(stage)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("validate").add_argument("pack", type=Path)
    migration = commands.add_parser("migrate")
    migration.add_argument("legacy_card", type=Path)
    migration.add_argument("destination", type=Path)
    migration.add_argument("--include-books", action="store_true",
                           help="Also copy split TXT book parts into Reference books")
    args = parser.parse_args()
    try:
        if args.command == "validate":
            validate(args.pack)
        else:
            migrate(args.legacy_card, args.destination, args.include_books)
    except (OSError, ValueError, csv.Error) as exc:
        parser.exit(1, f"Catalog error: {exc}\n")


if __name__ == "__main__":
    main()
