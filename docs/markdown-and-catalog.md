# PrepperCache Pocket Markdown and catalog

## Implemented reader (modular touchscreen firmware)

The project-owned Markdown parser in `firmware/pocket/src/modular/services/Markdown.h`
produces a stream of semantic blocks. `Document.h` lays out those blocks for the LCD,
and `MarkdownHtml.h` renders escaped HTML for the offline Wi-Fi portal. They
do not depend on an imported Markdown or Mermaid rendering library. The original
project license is MIT. Existing display, JPEG, framework, triage and legacy
prototype code and content retain their respective notices; this work is not
a removal of those obligations.

- On Pocket: Settings → Touch / display → Reader view toggles **Rich** or
  **Plain text** (stored in device preferences). Rich is the default.
- In the portal: **Rich view / Plain text** is available on articles and the
  preference is remembered in the browser when local storage is available.
- Plain mode presents headings and lists as readable text, illustrations as
  captions, and supported diagrams as a sequence of text steps. It does not
  require changing the original Markdown file.
- Plain TXT book parts are unchanged.

### Supported authoring syntax

| Syntax | Rich LCD | Rich web portal |
| --- | --- | --- |
| ATX headings (`#` through `######`) | Bold hierarchy, white titles and blue section headings | Matching typographic hierarchy |
| Paragraphs, unordered/numbered lists, quotes | Wrapped text, bullets, callouts | Styled text, lists, callouts |
| Paired bold, emphasis and inline code | Readable text | Inline styling |
| Horizontal rules | Divider | Divider |
| Fenced code blocks | Wrapped shaded text | Monospace text |
| Pipe tables with dash separator | Wrapped grid, or labeled stacked rows when too narrow/wide | Scrollable HTML table |
| Standalone local JPEG reference | Fit preview; tap to enlarge; tap again to return | Thumbnail and tap-to-fit modal |
| Simple Mermaid directed chain | Vertical boxes and arrows | Vertical boxes and arrows |

The first Mermaid subset accepts `flowchart TD`, `flowchart TB`, `flowchart LR`
and the corresponding `graph` declarations followed by a single directed
chain of identifiers with optional rectangular labels, for example:

```mermaid
flowchart TD
  A[Open library] --> B[Pick a topic]
  B --> C[Read article]
```

Both screens use vertical layout for readability, regardless of the declared
direction. Branches, cycles, edge labels, decision diamonds, class styles,
sequence diagrams and other Mermaid syntax are not implemented. Valid but
unsupported diagrams fall back to a labeled source block; no instructions are
invented or silently discarded. For complex diagrams today, export a JPEG with
a text caption and provide an equivalent text explanation nearby.

This is a deliberately small Markdown dialect, not a complete CommonMark/GFM
engine. Nested lists, HTML, complex inline links, advanced formatting, arbitrary
image paths and PNG/SVG are not yet rendered as rich objects. Raw HTML is always
escaped in the portal. Tables with more than 16 columns remain source text;
at normal sizes the LCD uses a grid for 2–3 columns and stacked label/value
rows for wider tables. Keep rows short and units explicit. The LCD uses its
existing Latin font transliteration, while the portal preserves UTF-8.

Existing SD paths and limits remain: `/wiki/articles/<id>.md`,
`/wiki/img/<id>.jpg` or `.jpeg`, and 32 KiB text files. LCD layout is limited
to 2,048 rows and at most 64 graphical previews per article. The portal
currently serves the first 100 images referenced by an article through the
existing validated ordinal route, and applies a 128 KiB generated HTML limit.
The existing portal JPEG size limit is 32 KiB, unlike the LCD's 1 MiB limit.

An original test article is in [examples/markdown/reader-demo.md](../examples/markdown/reader-demo.md).
To try it on a spare card, copy it as `wiki/articles/reader-demo.md` and add
a valid article row to the existing `wiki/catalog.tsv` using an existing
category ID. Optionally supply your own `wiki/img/reader-demo.jpg`. The example
deliberately handles the missing-image case if no image is supplied.

### Recommended presentation improvements

1. Add section navigation (table of contents from headings and jump-to-heading),
   reading progress, resume position and favorites/bookmarks.
2. Add purpose-built callout styles (Note, Tip, Warning), task lists, and
   source/edition metadata visible at the end of each article.
3. Expand the original Mermaid subset to support bounded branching, decisions
   and edge labels; always keep the original source available as fallback.
4. Add support for relative image paths beside documents, offline cross-document
   links, and more formats such as PNG when decoder overhead is justified.
5. Add a host preview/validation workflow to spot oversized files, unreadable
   tables, broken links and images before copying to a card. Keep it optional:
   editing and reading existing packs should not depend on the validator.

## Independently designed catalog v1

Design for the PrepperCache ecosystem, not a reproduction of a third-party
catalog. Prefer plain ASCII/UTF-8 filenames and stable IDs, UTF-8 CSV manifests,
Markdown content, and optional sidecar metadata. CSV is easily edited in a text
editor or conventional spreadsheet; use a documented quoting convention so commas
inside titles are not ambiguous. Avoid a database, compressed search index,
required desktop application, or proprietary file format as the canonical source.

### SD layout

```text
/PrepperCache/
  pack.csv
  categories.csv
  documents.csv
  content/
    prepare/
      kit.md
    survival/
      water/
        water-storage.md
        images/
          storage.jpg
  sources/
    water-storage.md

```

- **pack.csv**: `schema_version,pack_id,pack_version,title,region,language`
  (one data row). Version the pack independently from firmware.
- **categories.csv**: `id,parent_id,title,sort_order,icon,color`.
  Empty `parent_id` marks a top-level category; optional icons and colors
  use the project's own set; unrecognized icon names use the category title initial.
  Known symbols include basics, water, fire, shelter, firstaid, food, navigation,
  signals, weather, vehicles, home, radio, family, hygiene, pets and triage.
- **documents.csv**: `id,category_id,title,path,format,sort_order,tags,source_id,review_status`.
  Markdown and TXT can be opened on the LCD and portal. EPUB can be cataloged
  but is marked unsupported until a compatible reader is implemented. Use semicolon-separated tags,
  e.g. `water;storage`. Keep filenames and IDs distinct so articles can move
  or change display name without breaking bookmarks.
- **sources/<source_id>.md**: original publisher, URL, edition, rights and
  attribution, last review date, jurisdiction and conversion notes.

Example category list (illustrative, not curated content):

```csv
id,parent_id,title,sort_order,icon,color
prepare,,Prepare,10,kit,#38B6FF
survival,,Survival,20,shelter,#66CC77
water,survival,Water,10,water,#38B6FF
repair,,Rebuild & Repair,30,tools,#E2A34B
```

Example document inventory:

```csv
id,category_id,title,path,format,sort_order,tags,source_id,review_status
kit,prepare,Equipment checklist,content/prepare/kit.md,md,10,kit;planning,kit,draft
water-storage,water,Water storage,content/survival/water/water-storage.md,md,10,water;storage,water-storage,draft
```

Keep the catalog separate from documents so browsing does not require reading
every article (the firmware checks each file exists and fits its size limit). Use Markdown frontmatter only for optional per-document
metadata. Avoid storing the same authoritative title/category data in two
places. Tags can supply cross-topic discovery without duplicate files.

### Install or edit a pack

Copy the entire [sample PrepperCache directory](../examples/catalog-v1/PrepperCache/)
to the SD root, preserving the directory name `PrepperCache`. Do not overwrite an
existing independent pack without backing it up. Open **Settings → Info / About →
Reload SD card**, or reboot. The main screen shows Preparation and Field Reference;
Field Reference contains Field Notes and Navigation. Open the sample Markdown and TXT
articles, use Back to return to the correct parent, and browse the same tree on the
phone portal. The source records and demo review status are included.

Edit the three CSVs and document files directly with a text editor or spreadsheet.
The headers and their order are fixed; use UTF-8, optional BOM, LF or CRLF, and
standard CSV double quotes around fields containing commas (double embedded quotes).
Do not embed newlines in fields. Category and document IDs are unique within
their respective tables, stable, 1–80 ASCII letters/digits/hyphens/underscores.
Sort order is an integer 0–65535; ties are resolved by stable ID.
The current bounds are 64 categories, 256 documents, five category levels,
32 KiB per manifest and readable document, 120 bytes per document title,
100 bytes per category title, and 200 bytes of tags.
Root categories have an empty parent ID. Empty icon and color are accepted;
unknown icons show an initial, empty colors default to blue.
Use portable paths under `content/` with each component made from ASCII
letters, digits, underscores, hyphens and dots; no absolute paths, traversal,
spaces or hidden files. Place JPEGs in a document's adjacent `images/` or
`img/` folder and reference them as `![Caption](images/example.jpg)`.
The older `/wiki/img/` convention remains for legacy articles.
The Pets category uses the original pawprint artwork; older category/icon IDs
remain accepted for compatibility. Article IDs and original frontmatter are unchanged.
The existing LCD font's Latin character coverage still applies.

### Compatibility and source records

A complete valid v1 pack takes precedence over the legacy TSV article catalog.
An incomplete, malformed or unsupported pack, or one referencing a missing/empty
or oversized readable document, displays a catalog error and falls back to the
legacy layout if available. The firmware never modifies either catalog. Rename
or remove the `PrepperCache` folder and reload to return to legacy articles.
The original Triage tree is available as the first home entry on the LCD and in
the modular web portal for legacy catalogs and the migrated `legacy-local` v1
pack. The latter must contain every referenced guide ID in Markdown format;
unrelated or incomplete v1 packs do not display the fixed tree. This preserves
the original guide routing rather than guessing from titles. A future separately
editable `triage.csv` is planned; for now the original tree remains in firmware
with its existing attribution. Existing split TXT books remain available
separately from the Library dock in either mode. Maps, apps and personal notes stay at their existing SD-root
locations (`/maps`, `/apps`, `/notes`).

The portal uses title and tag search, nested categories and a collapsible source
record. The LCD appends source ID, review status and up to 4 KiB of optional source
record to the end of a document where its size and layout limits permit; the
document itself still opens if the added section does not fit. A missing source
record is clearly indicated when opened; it does not invalidate the whole catalog.
A catalog's review status is author-provided metadata, not a firmware endorsement.
On-device search, heading jumps, persistent bookmarks and EPUB rendering remain
subsequent milestones.

### Optional validation and migration

These tools are optional; the catalog files need no special desktop application.
Python 3.9+ with the standard library is sufficient.

```sh
python3 tools/catalog_v1.py validate examples/catalog-v1/PrepperCache
python3 tools/catalog_v1.py migrate /path/to/legacy-card /path/to/new/PrepperCache
# Include the original split TXT reference books in the new catalog as well:
python3 tools/catalog_v1.py migrate /path/to/legacy-card /path/to/new/PrepperCache --include-books
```

Migration creates a new destination **outside** the source tree; its parent must
exist and the destination must not. It preserves legacy wiki article bytes and
frontmatter, IDs, category names/colors, and referenced standalone local JPEGs.
It creates unreviewed source records instead of assuming rights or editorial
approval. By default it does not migrate existing split books; add
`--include-books` to create a Reference books category with a subcategory for
each book, ordered TXT sections, and a source record preserving the original
catalog source note. PDFs remain in the original book folders. Maps, apps,
notes and settings are never migrated.
Copy the resulting folder to a spare SD card only after inspecting and validating
it. Do not redistribute migrated third-party content unless its terms permit it.

#### Full local content pack

The builder's existing SD content was migrated on January 1, 2027 into the
local, Git-ignored `sdcard/PrepperCache/` directory. It includes all 15 legacy
topic categories, 118 Markdown articles with original IDs and bytes, all 22
referenced JPEGs, and a Reference books category with the two original books
(72 ordered TXT parts). Totals: 18 categories and 190 documents. The
23,122-byte document manifest fits the 32 KiB firmware limit.

Copy that entire directory to the root of the SD card as `/PrepperCache/`.
Keep the original `/wiki/` and `/library/` folders for fallback, original book
navigation and PDFs. If replacing a demo pack on the SD card, back it up first;
do not merge its manifests with the migrated pack. The checked-in sample
remains separate and contains only demonstration content. No firmware rebuild
is needed. Native checks verified catalog parsing, portal routes, both reader
modes at both test widths, and byte-for-byte preservation of the original text
and referenced images. Full-pack hardware and live portal testing remain open. The restored Triage
was also checked against this pack: all 16 questions and 60 guide links resolve,
and each guide HTTP response matches the original Markdown article byte for byte.

The optional validator checks schema, file presence, path confinement, size and
source records. It is not an editorial review or a complete Markdown/link validator.
The firmware independently checks the three CSVs and selected file paths, with
legacy fallback. Shared catalog adoption by PrepperCache Deck/Portable and the
e-ink Pocket Reader is still planned.

### Verification

From the repository root:

```sh
c++ -std=c++17 firmware/pocket/tests/markdown_test.cpp -o /tmp/pocket-markdown-test
/tmp/pocket-markdown-test examples/markdown/reader-demo.md
c++ -std=c++17 firmware/pocket/tests/modular_test.cpp -o /tmp/pocket-reader-test
/tmp/pocket-reader-test sdcard
c++ -std=c++17 firmware/pocket/tests/portal_test.cpp -o /tmp/pocket-portal-test
/tmp/pocket-portal-test sdcard
/tmp/pocket-portal-test examples/catalog-v1 --v1
# If the full local migrated pack and original wiki are present:
/tmp/pocket-portal-test sdcard --v1-triage
c++ -std=c++17 firmware/pocket/tests/catalog_v1_test.cpp -o /tmp/pocket-catalog-test
/tmp/pocket-catalog-test examples/catalog-v1
python3 tools/catalog_v1.py validate examples/catalog-v1/PrepperCache
pio run -d firmware/pocket -e pocket-next-28 -e pocket-next-35
```

Hardware acceptance remains necessary: check all three font sizes and both supported boards, nested categories and Back,
legacy fallback and catalog reload, image fit and return, dragging across page boundaries,
long table cells, wide tables, supported and unsupported diagrams, mode
persistence, portal image taps and memory consumption with radios on. For safety
references, compare against the source and check all values, units and warnings.
