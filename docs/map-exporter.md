# PrepperCache Pocket Toolkit

Use **SD Card Setup** for the folder template and a guide to what goes in each folder. The empty template adds the expected folders and contains no files. The pilot download requires a locally prepared ZIP; it is not included in a fresh public clone. If available, use it on a fresh or spare card to try its documents, maps, and search index.

## Experimental shared vector maps (2.8″ and 3.5″ Pocket)

The **Experimental vector maps** section compiles the current selected area into a microSD-ready vector ZIP for both the native LCD and the Wi-Fi portal. See [Shared vector maps](vector-maps.md) for installation, CLI use, format and limitations. Select Indexed (PCV3, latest firmware) for direct indexed per-zoom archives or Individual tiles (PCV1/PCV2) for compatibility. Existing raster map exports are unchanged.

## Export color street maps (2.8″ and 3.5″ Pocket)

The Map Exporter opens in **Pocket Color** mode. Both LCD models use the same map ZIP and geographic tile layout; no firmware upgrade is needed for the current modular map viewer.

1. Launch the local service using the instructions below. Pan or zoom the interactive map, select **Draw area**, **Use visible area**, or enter the bounding coordinates.
2. Name the region and select a detail preset or Custom. The tool reports the number of tiles and an estimated JPEG size before exporting. The estimate assumes 20 KiB per tile; actual compression and SD filesystem allocation vary.
3. Select **Save street map**. Use **Preview** to inspect the color map near the center at the highest selected zoom, at approximately the 3.5″ map viewport size.
4. Select **Download SD-card ZIP**. The exporter displays the current zoom, tiles completed, source bytes received, ZIP packaging progress, elapsed time and browser transfer progress. It obtains the regional vector data from Protomaps, renders color roads, trails when present, water, land cover, buildings at detailed zooms, and labels, and packages baseline 256 × 256 Web Mercator XYZ JPEGs. GPS and waypoint alignment use the same projection as the firmware.
5. Follow the **Install on your SD card** guide beside the download button. Extract `PrepperCache-Color-Street.zip`. Back up any previous `maps/street` directory on the card, then replace that directory with the one in the ZIP. Keep other card content, including any `maps/topo` directory. Reload the SD card or reboot, then select Street in Map Setup and use **Reset map view** to open the new region.

| Preset | Zoom range |
| --- | --- |
| Regional | 6–12 |
| Standard | 8–14 |
| Detailed | 10–16 |
| Maximum | 10–17 |
| Custom | Any consecutive range supported by the source |

Color exports are currently limited to one region and 6,000 tiles per ZIP to keep generation and browser downloads manageable. Select a smaller area or lower maximum zoom if the estimate exceeds the limit. Higher zooms redraw the available source vectors without adding missing source detail. The public archive is read using HTTP range requests; a local regional PMTiles archive can instead be specified with `--street-source`. The optional CLI extraction described below currently applies to e-ink street exports. The interactive map is for region selection only; exported map images are rendered from the vector archive, not downloaded from the public OpenStreetMap display tile server.

The ZIP includes `maps/street/center.txt`, attribution, and JPEG tiles. Color topographic exports are also available, as described below. Multiple managed regions and on-device downloads are planned separately.

**Hardware verification (December 28, 2026):** Aaron confirmed the downloaded street map displays on the 3.5″ Pocket, zoom in/out works, and the GPS location is marked. The 2.8″ board remains to be tested.

## Export color topographic maps (2.8″ and 3.5″ Pocket)

Choose **Pocket Color → US Topo**. The LCD export uses the [USGS National Map topographic basemap](https://basemap.nationalmap.gov/arcgis/rest/services/USGSTopo/MapServer), which includes contours, terrain, water, roads and place names where available. The source is already a 256 × 256 Web Mercator tile cache (EPSG:3857), so tiles align directly with the Pocket GPS and street maps without PDF reprojection. This is a seamless regional basemap, not individual US Topo quadrangle PDF sheets; those remain available for the e-ink reader.

1. Draw an area, use the visible map, or enter bounding coordinates.
2. Name the region and choose a zoom preset or Custom (5–17). The tile and storage estimate updates before saving. Actual terrain detail depends on USGS coverage; highest zoom does not guarantee additional detail.
3. Select **Save topo map**, then **Preview** to inspect the center at the highest zoom.
4. Select **Download SD-card ZIP**. The tool downloads tiles sequentially, converts them to baseline RGB JPEGs, reports completed tiles/source bytes, packages the ZIP and shows browser transfer progress. Regional exports are capped at 1,200 tiles (estimated at 32 KiB per tile) to limit source requests and local storage. A missing or invalid tile aborts rather than publishing an incomplete map.
5. Extract `PrepperCache-Color-Topo.zip`. Back up any previous `maps/topo` folder and copy the extracted `topo` folder into `maps` on the SD card. Keep any existing `maps/street` folder.
6. Reload the card or reboot. Open **Map → Setup**, select **Topographic**, and choose **Reset map view**.

The package includes `maps/topo/center.txt`, `attribution.txt`, and `z/x/y.jpg` tiles. Street and topo are separate exports; both can coexist on the same card. One saved color region is supported per export. The National Map data is [public domain](https://www.usgs.gov/faqs/are-there-any-costs-or-restrictions-usage-data-downloaded-national-map), with USGS and contributing-source credits retained in the pack.

**Verification:** synthetic tile tests cover the planning API, geographic row/column order, baseline JPEG encoding, preview, ZIP layout, progress and failed-tile handling. December 30, 2026 — Aaron confirmed a live topographic download through the desktop exporter and began copying the pack to the SD card. Physical verification of zoom, layer switching and GPS alignment on both screen sizes remains pending.

## Export e-ink maps

Switch **Target device** to **Pocket E-Ink**. E-ink and color selections are saved separately in the browser.


Use the Map Exporter in a desktop browser. It saves your selections on that browser and builds one ZIP with the folders the PrepperCache Pocket expects.

1. Pick **Street maps** or **US Topo**. Pan and zoom to a region, then click **Draw area** and select two opposite corners. You can also use the visible map or enter four coordinates. Saving a street map without a drawn area uses the current view.
2. Name the region. For street maps, choose how many scales to carry. Every export includes the highest zoom that fits the selection. For US Topo, click **Find topographic sheets** and choose the USGS quadrangles to include.
3. Click **Save street map** or **Save selected sheets**. Use **Preview** to view the center of a street map at its finest zoom, or the first selected topo sheet.
4. Click **Download SD-card ZIP**. Extract the ZIP and merge its **PrepperCache** folder into the folder on the microSD card. When updating a street map, replace that map's folder with the freshly exported one. In the reader's **Maps** menu, choose **Regional Street Maps** or **Topographical Maps**.

Each street selection becomes one map with up to eight zoom levels. The exporter shows the planned display zooms before you save. Smaller selections can reach more detailed scales. The public street archive supplies data through source zoom 15, and the exporter can redraw those vectors up to display zoom 17. Major road names appear from display zoom 13 and local street names from display zoom 15 when the source includes the name and the label fits. For trips covering a wide area, you can save the region and separate neighborhood maps in the same ZIP.

The Pocket shows the current step and number of steps in the pack. For example, `8/8` means the map is at its last saved step. Check the saved map’s **map zoom** range in the exporter for its geographic scale. Changing **Zoom steps on device** changes how many scales are saved. Drawing a smaller area can raise the highest available map zoom.

Topographic selections export each checked USGS PDF as its own full-sheet map. An export can contain up to 16 individual maps or sheets. Your saved list is tied to the browser and local address you use.

## Start the local service

Install Python 3.11 or newer and **Poppler** with `pdftoppm` on `PATH` for US Topo conversion. The exporter reads only the data it needs for the selected street region from the public Protomaps archive. E-ink US Topo uses the live USGS catalog and PDF downloads; color topo uses the National Map basemap tile service and needs no Poppler. A connection is needed for the online map and map sources. [PMTiles CLI releases](https://github.com/protomaps/go-pmtiles/releases) · [Public vector data](https://source.coop/protomaps/openstreetmap) · [USGS topographic sources](https://www.usgs.gov/the-national-map-data-delivery/topographic-map-access-points)

On a Mac with Homebrew, install Poppler with `brew install poppler` if `pdftoppm` is missing. [Homebrew Poppler formula](https://formulae.brew.sh/formula/poppler)

From the PrepperCache Pocket project folder:

```sh
python3 -m venv .venv-map-export
.venv-map-export/bin/python -m pip install -r tools/map_tool/requirements.txt
.venv-map-export/bin/python tools/map_tool/app.py
```

Open **http://127.0.0.1:8765/** for Map Exporter or **http://127.0.0.1:8765/sd-card** for SD Card Setup while the service is running. Both tools run on this computer's loopback interface. On Windows, use `.venv-map-export\Scripts\python.exe` in place of `.venv-map-export/bin/python`.

If installed, the optional PMTiles CLI can extract street regions. Use `--pmtiles-cli /path/to/pmtiles` to point to a specific executable. To export street maps from an existing regional Protomaps archive, use `--street-source /path/to/region.pmtiles`. In local-archive mode the browser marks the archive boundary, and street conversion reads that file directly.

E-ink exports use the same monochrome `PCMAP1` format as [the command-line converter](custom-firmware.md#build-maps-for-a-region). Raster color exports use standard XYZ JPEG tiles. Experimental vector color exports use PCV3 per-zoom indexed archives of bounded PCV1 geometry by default; the Individual tiles option retains PCV1/PCV2. PCV3 requires updated modular firmware. All map ZIP types include map attribution and source details.
