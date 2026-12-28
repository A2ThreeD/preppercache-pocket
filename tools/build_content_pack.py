#!/usr/bin/env python3
# PrepperCache Pocket
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Stage the reader's reference documents, convert selected Wikipedia ZIM articles, and index them."""

import argparse
import hashlib
import json
import posixpath
import re
import shutil
import xml.etree.ElementTree as ET
import zipfile
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import quote, unquote

INDEX_LIMIT = 1024 * 1024
RECORD_LIMIT = 1536
TEXT_LIMIT = 1024
BOOK_SUFFIXES = {".epub", ".txt", ".md", ".xtc", ".xtch"}
SECTIONS = ("Prepare", "Rebuild and Repair", "Survival", "Wikipedia")
SURVIVAL_TOPICS = ("Shelter", "Food", "Water", "Fire", "First Aid", "Medicine", "Defense")
PILOT = {
    "ready-gov-build-a-kit": "Prepare/Build a Kit.epub",
    "cdc-power-outage": "Prepare/Power Outage.epub",
    "nps-shelter-site-selection": "Survival/Shelter/Shelter Site Selection.epub",
    "nws-during-a-flood": "Survival/Shelter/During a Flood.epub",
    "cdc-emergency-water-supply": "Survival/Water/Emergency Water Supply.epub",
    "epa-flooded-homes": "Rebuild and Repair/Flooded Homes.epub",
}
WIKI_PILOT = ("Columbia River", "Compass", "Earthquake", "Electricity", "Map", "Topographic map", "Water",
              "Weather", "Wildfire")
SKIP_TAGS = {"head", "style", "script", "noscript", "table", "figure", "nav", "footer", "sup", "math", "svg"}
PARAGRAPH_TAGS = {"p", "li", "br", "blockquote", "h1", "h2", "h3", "h4", "h5", "dt", "dd"}


class PlainText(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.parts = []
        self.skipped = []

    def handle_starttag(self, tag, attrs):
        if tag in SKIP_TAGS:
            self.skipped.append(tag)
        elif not self.skipped and tag in PARAGRAPH_TAGS:
            self.parts.append("\n")

    def handle_endtag(self, tag):
        if self.skipped and tag == self.skipped[-1]:
            self.skipped.pop()
        elif not self.skipped and tag in PARAGRAPH_TAGS:
            self.parts.append("\n")

    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        self.handle_endtag(tag)

    def handle_data(self, data):
        if not self.skipped:
            self.parts.append(re.sub(r"\s+", " ", data))

    def text(self):
        return "\n\n".join(line.strip() for line in "".join(self.parts).splitlines() if line.strip())


def html_text(html):
    parser = PlainText()
    parser.feed(html)
    parser.close()
    return parser.text()


def install_pilot(published, root):
    for resource, relative in PILOT.items():
        matches = sorted(published.rglob(f"{resource}.epub"))
        if len(matches) != 1:
            raise ValueError(f"Expected one published EPUB for {resource}, found {len(matches)}")
        epub = matches[0]
        destination = root / relative
        provenance = epub.with_name(f"{resource}.provenance.json")
        if not provenance.exists():
            provenance = epub.with_suffix(".json")
        if not provenance.is_file():
            raise ValueError(f"Published EPUB has no provenance record: {epub}")
        source_record = json.loads(provenance.read_text(encoding="utf-8"))
        if source_record.get("redistribution") != "permitted":
            raise ValueError(f"Published EPUB requires rights review: {epub}")
        destination.parent.mkdir(parents=True, exist_ok=True)
        provenance_out = root / "Sources" / f"{resource}.json"
        provenance_out.parent.mkdir(exist_ok=True)
        shutil.copyfile(provenance, provenance_out)
        shutil.copyfile(epub, destination)
    for topic in SURVIVAL_TOPICS:
        (root / "Survival" / topic).mkdir(parents=True, exist_ok=True)


def safe_filename(title):
    cleaned = re.sub(r'[<>:"/\\|?*\x00-\x1f]+', "-", title).strip(" .")
    if not cleaned or len(cleaned.encode()) > 240 or cleaned.split(".")[0].upper() in {
        "CON", "PRN", "AUX", "NUL", *(f"COM{i}" for i in range(1, 10)), *(f"LPT{i}" for i in range(1, 10))
    }:
        raise ValueError(f"Title cannot be used as a microSD filename: {title!r}")
    return cleaned


def convert_wiki(zim, titles, root):
    from libzim.reader import Archive

    archive = Archive(zim)
    wiki = root / "Wikipedia"
    wiki.mkdir(parents=True, exist_ok=True)
    extracted = []
    for title in titles:
        entry = archive.get_entry_by_title(title)
        for _ in range(8):
            if not entry.is_redirect:
                break
            entry = entry.get_redirect_entry()
        else:
            raise ValueError(f"Redirect chain exceeds eight steps: {title}")
        item = entry.get_item()
        if item.mimetype != "text/html" or item.size > 2 * 1024 * 1024:
            raise ValueError(f"Unsupported article type or size: {title}")
        text = html_text(bytes(item.content).decode("utf-8", errors="replace"))
        if text.startswith(entry.title + "\n\n"):
            text = text[len(entry.title) + 2:]
        if not text:
            raise ValueError(f"Empty article: {title}")
        article = f"https://simple.wikipedia.org/wiki/{quote(entry.title.replace(' ', '_'))}"
        history = f"{article}?action=history"
        credit = (f"Simple English Wikipedia contributors · CC BY-SA 4.0\n"
                  f"{article}\nContributor history · {history}\n"
                  "https://creativecommons.org/licenses/by-sa/4.0/\n"
                  f"Adapted from {zim.name}. Plain text conversion removes non-text elements and links.")
        destination = wiki / (safe_filename(entry.title) + ".txt")
        extracted.append((destination, f"{entry.title}\n\n{text}\n\n{credit}\n", entry.path, article))
    if len({dest.name.casefold() for dest, *_ in extracted}) != len(extracted):
        raise ValueError("Selected articles resolve to duplicate filenames")
    if any(dest.exists() for dest, *_ in extracted):
        raise ValueError("Article destination already exists. Use a fresh pack folder.")
    sources = root / "Sources"
    sources.mkdir(exist_ok=True)
    for destination, text, _, _ in extracted:
        destination.write_text(text, encoding="utf-8")
    with zim.open("rb") as archive_file:
        digest = hashlib.file_digest(archive_file, "sha256").hexdigest()
    data = {"archive": zim.name, "sha256": digest, "articles": [
        {"file": dest.name, "zim_path": path, "source": article} for dest, _, path, article in extracted
    ]}
    (sources / "wikipedia.json").write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def epub_excerpt(path):
    with zipfile.ZipFile(path) as epub:
        container = ET.fromstring(epub.read("META-INF/container.xml"))
        package_path = container.find(".//{*}rootfile").attrib["full-path"]
        package = ET.fromstring(epub.read(package_path))
        assets = {item.attrib["id"]: item.attrib["href"] for item in package.findall("./{*}manifest/{*}item")}
        chunks = []
        for item in package.findall("./{*}spine/{*}itemref"):
            uri = unquote(assets[item.attrib["idref"]].split("#", 1)[0])
            member = posixpath.normpath(posixpath.join(posixpath.dirname(package_path), uri))
            with epub.open(member) as chapter:
                chunks.append(html_text(chapter.read(128 * 1024).decode("utf-8", errors="replace")))
            if sum(len(chunk) for chunk in chunks) >= TEXT_LIMIT:
                break
    return " ".join(chunks)


def clean_field(text):
    return " ".join(text.replace("\x00", " ").split())


def build_index(root):
    records = [b"PCSEARCH1\n"]
    for section in SECTIONS:
        for path in sorted((root / section).rglob("*"), key=lambda item: str(item).casefold()):
            if not path.is_file() or path.suffix.lower() not in BOOK_SUFFIXES:
                continue
            relative = path.relative_to(root).as_posix()
            if any(ch in relative for ch in "\\:\r\n\t") or len(relative.encode()) > 320:
                raise ValueError(f"Unsupported document path: {relative}")
            excerpt = ""
            if path.suffix.lower() == ".epub":
                excerpt = epub_excerpt(path)
            elif path.suffix.lower() in {".txt", ".md"}:
                with path.open(encoding="utf-8", errors="replace") as text:
                    excerpt = text.read(TEXT_LIMIT)
            prefix = f"{clean_field(path.stem)}\t{relative}\t".encode()
            budget = min(TEXT_LIMIT, RECORD_LIMIT - len(prefix))
            field = clean_field(excerpt).encode()[:budget].decode("utf-8", errors="ignore").encode()
            records.append(prefix + field + b"\n")

    if sum(map(len, records)) > INDEX_LIMIT:
        raise ValueError("Search index exceeds 1 MiB. Reduce the content selection.")
    temp = root / "search.tsv.tmp"
    temp.write_bytes(b"".join(records))
    temp.replace(root / "search.tsv")
    return len(records) - 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="staging directory named PrepperCache")
    parser.add_argument("--published", type=Path, help="stage the pilot from DisasterReference's published folder")
    parser.add_argument("--zim", type=Path, help="convert selected articles from Simple English Wikipedia")
    parser.add_argument("--title", action="append", help="article title, repeatable; defaults to pilot titles")
    args = parser.parse_args()
    if args.title and not args.zim:
        parser.error("--title requires --zim")
    args.root.mkdir(parents=True, exist_ok=True)
    if args.published:
        install_pilot(args.published, args.root)
    if args.zim:
        convert_wiki(args.zim, args.title or WIKI_PILOT, args.root)
    print(f"Indexed {build_index(args.root)} documents in {args.root}")


if __name__ == "__main__":
    main()
