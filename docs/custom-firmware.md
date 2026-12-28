# PrepperCache Pocket firmware pilot

The custom build targets the XTEINK X4 Classic (X4 V2). Home is a vertical list headed **PrepperCache Pocket**, with battery percentage and charging indication, a divider, icons, and a fixed button guide. **Library / Books** opens the CrossPoint library. **Settings / Utilities** opens a submenu for the original CrossPoint Settings, Browse Files, and File Transfer screens. The File Transfer web interface uses the PrepperCache Pocket name and shield.

| Home entry | Destination |
| --- | --- |
| Prepare | Preparedness reference documents |
| Survival | Critical Knowledge for Survival Situations. Opens Shelter, Food, Water, Fire, First Aid, Medicine, and Defense. |
| Rebuild and Repair | How to fix things. Opens recovery reference documents. |
| Wikipedia | Converted Simple English Wikipedia articles and article search |
| Library / Books | CrossPoint's book library |
| Maps | Regional Street Maps and Topographical Maps |
| Search | Results across the staged PrepperCache reference documents and Wikipedia |
| Settings / Utilities | Settings, Browse Files, and File Transfer |

## Firmware build

CrossPoint is pinned to `a3178331d6291e5c8828518f70378235997ce425` and FreeInk SDK to `995d9bd523b9c45b18710bca17a3158ce724a7f4`. Use Python 3.12 or later and PlatformIO. The staging script reads the pinned Git revision from the clone, copies the PrepperCache sources into a fresh directory, and applies the Home and return-to-category integration there. PlatformIO builds that staged directory.

```sh
python3 tools/stage_firmware.py ../../crosspoint-reader /tmp/preppercache-x4c
pio run -d /tmp/preppercache-x4c -e preppercache_x4c
```

The application's output is `/tmp/preppercache-x4c/.pio/build/preppercache_x4c/firmware.bin`. The script accepts `--sdk-tar` with the pinned FreeInk codeload archive for a local stage. The first device install depends on the unit's region and current firmware. Confirm the Classic-specific install and recovery procedure before loading a custom application binary. The original CrossPoint Settings still offers upstream updates, which can replace this build. [CrossPoint installer](https://crosspointreader.com/install) · [X4 Classic SDK profile](https://github.com/Free-Ink/freeink-sdk/blob/995d9bd523b9c45b18710bca17a3158ce724a7f4/docs/xteink-x4c-support.md)

New PrepperCache code is covered by the project's MIT license. The pinned CrossPoint source includes its own notices and documents GPLv3 terms for the combined firmware executable, including wolfSSL. Use the stage script and this project's source to reproduce the application. Check the pinned CrossPoint notices and corresponding-source requirements before public binary distribution. [Pinned CrossPoint license](https://github.com/crosspoint-reader/crosspoint-reader/blob/a3178331d6291e5c8828518f70378235997ce425/LICENSE)

## Pilot files

Development binaries, the pilot microSD ZIP, checksums and simulator previews may exist locally under `output/firmware-pilot/`. These generated artifacts are excluded from the public source repository. A fresh clone does not include the pilot ZIP or the six reference EPUBs; build or obtain appropriately licensed content separately. Public binary and content distribution require the license and provenance checks described above.

## Sleep screen

The boot and sleep screens share the monochrome PrepperCache Pocket logo. The **Dark** and **Light** sleep screens show **Sleeping** beneath the logo and a **Wake** arrow pointing toward the X4 Classic's upper-right power button. The screen faces the same way when entering sleep from a rotated book.

## microSD pilot

The local [PrepperCache Pocket Toolkit](map-exporter.md) has an **SD Card Setup** section with an empty folder template, an optional local pilot ZIP, and a guide to what files go in each folder. The pilot download is available only when that ZIP has been prepared locally.

Extract the pilot ZIP to a spare card so that `PrepperCache` sits at its root. The ZIP contains six DisasterReference EPUBs, nine articles converted from the June 2026 Simple English Wikipedia ZIM, the Columbia River Gorge regional street map, and the Multnomah Falls 2024 US Topo sheet. Food, Fire, First Aid, and Medicine have menu entries and empty folders in the pilot. The SD Card Setup folder template also creates `PrepperCache/Survival/Defense` for the Defense menu in current firmware source. Source records are in `PrepperCache/Sources` and the map pack folders. [Simple English Wikipedia ZIM catalog](https://lb.download.kiwix.org/zim/wikipedia/) · [US Topo source record](https://www.sciencebase.gov/catalog/item/663c3940d34e77890839c9b7) · [Protomaps basemap downloads](https://docs.protomaps.com/basemaps/downloads)

The reader starts at the first available level that fills at least half of the map viewport. If every level is smaller, it opens the largest one. Smaller overview levels remain available in Zoom mode. In Pan mode, press the front **Left** (previous page) and **Right** (next page) buttons to move the viewport left and right. Press the side **Up** and **Down** buttons to move it up and down. Pan is available on each axis where the map extends beyond the viewport. Press **Select** to switch between Pan and Zoom. Use **Left/Right** to zoom out and in, then **Select** to pan again. **Back** returns to the map list. The firmware displays the selected zoom level and map attribution. Maps are north-up as supplied by the source.

Previously exported maps open with the improved starting scale. Re-export regional street maps to get the additional zoom and street labels.

To add documents, place EPUB, TXT, Markdown, XTC, or XTCH files directly inside the corresponding category folder. Open the folder from Home to browse. Regenerate the search index after changing the card content. Search matches the title or beginning of the text in supported files, with title-only entries for XTC and XTCH. The Wikipedia search filters the same index to Wikipedia articles.

```sh
python3 -m pip install libzim Pillow pmtiles mapbox-vector-tile
python3 tools/build_content_pack.py /tmp/card/PrepperCache \
  --published ../DisasterReference/published \
  --zim /path/to/wikipedia_en-simple_all_mini_2026-06.zim
python3 tools/build_content_pack.py /tmp/card/PrepperCache
```

The first command that invokes `build_content_pack.py` stages the pilot and converts nine default articles. Pass repeatable `--title` arguments to choose the articles in a new pack. The second invocation updates just the index. Converted articles retain source and contributor-history links.

### Build maps for a region

The [web exporter](map-exporter.md) lets you draw and save regions, select US Topo sheets, and download one SD-card ZIP.

The street exporter accepts a Protomaps-schema vector PMTiles archive. Select the bounds and available source zoom levels. The topo exporter uses Poppler's `pdftoppm` to render the first sheet in a US Topo PDF. Both write a `PCMAP1` manifest and packed 128 × 128 monochrome tiles. The reader opens the visible tiles from the card.

```sh
python3 tools/build_map_pack.py street /path/to/gorge.pmtiles \
  "/tmp/card/PrepperCache/Maps/Regional Street Maps/Columbia River Gorge" \
  --source-url https://build.protomaps.com/20261122.pmtiles \
  --bounds -122.46 45.53 -121.49 45.75 --zooms 10 11 12 13

python3 tools/build_map_pack.py topo output/topo-pilot/sources/OR_Multnomah_Falls_20240503_TM_geo.pdf \
  "/tmp/card/PrepperCache/Maps/Topographical Maps/Multnomah Falls - US Topo" \
  --source-url https://www.sciencebase.gov/catalog/item/663c3940d34e77890839c9b7
```

## Verification

PlatformIO built both the pinned upstream X4 Classic baseline and the custom target. The original pilot application used 87.1% of its OTA app partition. The ESP32-S3 image and SD ZIP passed integrity checks. All 1,238 tiles across both map packs were decoded into complete, nonblank zoom levels. The search index resolves all 15 entries to packaged documents.

The X4 Classic desktop simulator exercised Home scrolling, each of the four original CrossPoint destinations, opening and returning from a Survival EPUB and a converted Wikipedia article, offline search, and pan and zoom on the pilot maps. This host needed temporary compatibility changes in the simulator staging copy for upstream CrossPoint APIs and Apple Clang. The device build used the unmodified toolchain configuration and the pinned CrossPoint base with the PrepperCache overlay. The 0.1.1-dev sleep layout was verified in the simulator in Light and Dark mode. The 0.1.2-dev simulator check covered the eight visible Home entries and all three Settings / Utilities destinations, including returning to the submenu with Back.

The user reported that the map reader worked well on the X4 Classic. The 0.1.3-dev simulator run verified all four pan directions on the Multnomah Falls map, along with switching between Pan and Zoom and returning to the map list. The revised button mapping awaits a physical check.

The 0.1.4-dev simulator run verified the boot artwork and version, the full PrepperCache Pocket Home title, and the Light and Dark sleep screens. The microSD pilot uses the same `PrepperCache` folder structure. This build awaits a physical check.

The 0.1.5-dev simulator opened the existing Columbia River Gorge pack at level 3 of 4 and stepped back to its overview. A fresh Portland export reached display zoom 17. The highest zoom in the simulator matched the street preview from the running exporter pixel for pixel. The new application binary passed its ESP32-S3 integrity checks. Physical display legibility remains a bench check.

The X4 Classic booted 0.1.5-dev from the alternate OTA slot, with 0.1.2-dev retained in the previous slot. USB serial confirmed the firmware version, microSD mount, saved settings load, display initialization, and entry into PrepperCache Home. The ROM reported the same bootloader SHA-256 warning recorded before this update. Flash read-back verified the new application image.

## Bench checks

- Confirm all eight Home entries are visible with the title, battery status, and bottom button guide.
- Open Shelter, read a document, and press Back to return to that list. Open Library / Books. Then open Settings / Utilities and check each native screen and its Back behavior.
- With Wi-Fi disabled, open both supplied maps. At a zoom where the map extends beyond the viewport, check Left, Right, Up, and Down individually. Zoom at a recognizable landmark and check that it stays centered where the viewport permits. Check refresh time, ghosting, and legibility at the highest zoom.
- Use Search for `water` and Wikipedia's Find article for `compass`. Open a result and press Back to return to the results.
- Boot with an empty card and check the missing-content messages. Return to Home, put the reader to sleep, and check that the arrow lines up with the upper-right power button. Press that button to wake the reader.

The pilot is for software and content evaluation on the target hardware. Keep the original card and a verified recovery path for the first bench session.
