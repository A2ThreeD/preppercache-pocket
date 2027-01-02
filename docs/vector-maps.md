# Shared vector maps (experimental)

PrepperCache Pocket — Aaron Morris / A2ThreeD

## Goal

Make the LCD Pocket useful as a hiking GPS, rather than requiring every display scale to be pre-rendered as a JPEG. The native LCD and local Wi-Fi portal should share the same geographic data, with street, topographic and outdoor presentation presets. Existing raster street and USGS topo maps remain supported. This is an early, bounded proof of concept, not a production navigation or routing engine.

## Try the initial implementation

1. Start the desktop [Map Exporter](map-exporter.md#start-the-local-service).
2. Select **Pocket Color**, draw a small region (for example, a few miles around a Columbia River Gorge trail system), and expand **Experimental vector maps (Pocket Color)**. Select source zooms; initially use 8–15 for the public Protomaps basemap.
3. Choose **Download vector ZIP** (Indexed PCV3 is the default for the current exporter; select Individual tiles for earlier firmware). This compiles geometry, rather than rendering JPEGs. Source data may still take time to download. The existing source byte limit applies, and the web export has a provisional 25,000-source-tile guard; it is separate from the raster limits.
4. Extract the ZIP's `maps/vector` folder into the SD card's existing `maps` directory. Back up a previous vector directory and replace it as a unit; do not remove `maps/street` or `maps/topo`.
5. Build and flash the modular `pocket-next-28` or `pocket-next-35` firmware. With a valid vector pack and the default vector preference, Map opens the vector view. **Map → Setup → source/mode row** cycles available Vector Street, Vector Topographic, Vector Outdoor, Raster Street and Raster Topographic modes. Unavailable sources are skipped. The Map Setup status strip reports PCV1/PCV2/PCV3 readiness, missing or misplaced manifest, unreadable or invalid manifest, or missing SD card. If only Raster Street and Raster Topographic cycle, confirm the latest PCV3-capable firmware, reload the SD card or reboot, and check that the manifest is exactly at the SD root-relative path `maps/vector/manifest.txt` (not `maps/maps/vector/manifest.txt` or `PrepperCache/maps/vector/manifest.txt`). The same manifest can be checked at `/map/manifest` on the Pocket Wi-Fi portal. Use **Reset map view** if a previous region's coordinates put you outside the new pack.
6. Enable Wi-Fi and open the normal Pocket portal; **Offline maps** opens `/maps`. Drag to pan, use +/− or the mouse wheel to zoom, choose a mode or customize visible layers. The web viewer executes entirely on the client, with no CDN, internet, or additional assets. Its map center and mode are independent of the native view; no live location or personal waypoint data is served.

The existing CLI can compile from a local Protomaps-schema vector PMTiles archive without the desktop web export's 25,000-tile guard:

```sh
.venv-map-export/bin/python tools/map_tool/vector_pack.py /path/to/region.pmtiles \
  --bounds -122.10 45.56 -121.91 45.68 \
  --min-zoom 8 --source-zoom 15 --indexed --output gorge-vector.zip
```

The selected bounds and zoom range must be within the source archive. Choose a fresh filename. The CLI writes a staged ZIP and publishes it only after successful compilation.

To test real vector contours, supply local WGS84 (EPSG:4326) GeoJSON LineString/MultiLineString features, for example contours converted from an authorized USGS dataset. The compiler spatially indexes and clips them to source tiles at zoom 12 and higher. Supply a source/license credit; contour labels use the name, ele, or elevation property as supplied. This does not generate contours from a DEM.

```sh
.venv-map-export/bin/python tools/map_tool/vector_pack.py /path/to/region.pmtiles \
  --bounds -122.10 45.56 -121.91 45.68 --min-zoom 8 --source-zoom 15 \
  --contours /path/to/contours.geojson --contours-credit "Source and license" \
  --output gorge-topo-vector.zip
```


## Format and design

The experimental PCV1/PCV2/PCV3 format is a compact, bounded, display-only intermediate compiled from the existing Protomaps vector source. It is **not** a commitment to a final proprietary format; we will compare direct vector PMTiles / MVT rendering and indexed archives before stabilizing the format.

```
maps/vector/
  manifest.txt        PCV1 or PCV2 <lat> <lon> <start zoom> <min source zoom> <max source zoom>
  attribution.txt
  <source z>/<x>/<y>.pcv       # PCV1 geometry or PCV2 chunk index
  <source z>/<x>/<y>.<part>.pcv # dense tiles only; zero-based PCV1 chunks
```

- XYZ Web Mercator alignment matches the existing GPS marker and raster projection.
- Each source cell is stored once per source zoom. Display zoom up to 20 reuses its highest available source geometry; no zoom-16–20 image pyramid is required. Higher display scales do not create new underlying detail.
- Each geometry file begins with ASCII `PCV1`, followed by records: kind (u8), UTF-8 label length (u8, up to 80 bytes), vertex count (little-endian u16), coordinate pairs (little-endian u16, 0–4096 in each axis, y down), then label bytes. Kind IDs 1–8 are land boundary, building outline, water, major road, road, trail, contour and point of interest. Point records contain one vertex; lines contain two or more.
- Native uses bounded PSRAM tile caching and progressive loading; the browser uses a bounded client-side decoded tile cache. Browser access is limited to manifest, attribution and canonical map tile coordinates. No general SD access or GPS data is exposed.
- Dense source cells now use an 8-byte `PCV2` index (ASCII magic followed by little-endian u32 chunk count, 2–1024). Each zero-based chunk is a standalone PCV1 file up to 32 KiB. Feature order is preserved; exceptionally long lines are split with a shared endpoint so no compiled segment disappears. Packs containing dense cells use the PCV2 manifest; smaller packs remain PCV1. **Update firmware before installing a PCV2 pack**, and restart the desktop exporter before recompiling. Existing PCV1 packs are still supported.
- The native viewer reuses a 32-slot dense-chunk PSRAM cache (up to 1 MiB) and reads additional chunks as needed. The browser requests chunks sequentially with canonical `/map/tile/z/x/y/part` URLs. Missing or malformed chunks show incomplete/partial coverage instead of silently claiming a full map. Native rendering uses integer coordinate scaling, fast segment rejection and validated cached geometry. Dense-tile drawing speed still needs on-device benchmarking; the current format retains a 1024-chunk safety ceiling per source tile.
- Polygon geometries are drawn as **outlines** initially, not filled areas; text labels are sparse on the LCD. The browser allows independent layer switches.
- Contour layers are recognized if already present in the source archive or supplied via the local GeoJSON CLI option. Standard Protomaps basemaps do not guarantee contours, so **vector Topographic is not yet a substitute for USGS topo** without supplemental data. Use existing raster Topographic when contours are absent; automatic elevation download and DEM processing remain planned.
- Source attribution is retained. Additional data sources require provenance, coverage and applicable license handling.

## Indexed PCV3 archive (experimental)

PCV3 retains the PCV1 geometry, but replaces separate tile/chunk files with a seekable archive per source zoom. The exporter creates these by default for Pocket Color vector exports; select **Individual tiles (PCV1/PCV2)** to use older firmware or for an A/B comparison. The CLI uses `--indexed` to enable PCV3.

```
maps/vector/
  manifest.txt      PCV3 <lat> <lon> <start zoom> <min source zoom> <max source zoom>
  attribution.txt
  z8.pva
  z9.pva
  ...
```

PVA1 layout, all integers little-endian u32:

- 20-byte header: magic `PVA1`, minimum x, minimum y, width, height. The direct index follows with one eight-byte entry (absolute cell offset, cell byte length) per rectangle position in x-major/y-minor order. Zero offset/length means missing coverage; a PCV1 header-only chunk is a valid empty cell.
- At the cell offset: chunk count (1–1024), then one eight-byte directory entry per chunk (relative offset from cell start, length). Geometry is the same bounded 4–32768 byte PCV1 record stream as before. Each file must fit FAT32's 32-bit size limit; reduce the region if it exceeds that limit. Index access requires only bounded seeks, not the full index in RAM.
- Native firmware and portal validate archive and directory bounds. Native opens one archive lazily for uncached dense chunks within a tile draw. The portal synthesizes the same PCV2 root/chunk responses for the existing browser renderer; no arbitrary archive access is exposed.
- Existing PCV1/PCV2 and raster packages remain supported. Back up and replace `maps/vector` as a unit; flash the latest modular firmware first. Reopen exporter after updating its code. PCV3 keeps the same geometry (not yet a routing graph, a new source or a compressed geometry format).

Native rendering now keeps a raw undecorated vector viewport in bounded PSRAM (at most one additional full LCD framebuffer, 150 KiB on 2.8″ or 300 KiB on 3.5″). Once visible tiles are loaded, it reuses exact stationary map pixels and, below label zoom 13, copies overlapping pixels while drawing only exposed strips if the visible tile set is unchanged. Changes in zoom, map mode, vector thickness, visible tile set, new tile loads and incomplete data trigger a full redraw. GPS, scale, zoom buttons and status overlays are redrawn separately. Off-strip segments are rejected early. Directional prefetch tries an adjacent tile only when there is a free cache slot and touch has settled; it does not evict visible tiles. Actual LCD latency and battery impact need measurement.

For optional render diagnostics, add `-DPOCKET_MAP_PROFILE` to the chosen modular target's build flags; the serial monitor prints mean/max render time, reused-frame count, foreground tile-load time and free PSRAM every 20 vector draws. Render time excludes the LCD transfer and does not represent whole-device input latency; compare identical maps and CPU profiles. Further level-of-detail tuning, dense-part frame budgeting and PMTiles comparison remain open.

### Map display options

The map extends down to the bottom navigation dock. **Immersive mode** (on by default) also removes the standard title/radio header. Open **Map → Setup → Overlays / attribution** to restore the header or independently toggle GPS status, battery level, zoom, map-center coordinates and distance scale. The battery overlay is only displayed when battery monitoring is available (no inferred AA charge level); GPS status is hidden when no receiver is installed. All switches persist. They are overlays, not touch controls.

| Board | Previous portrait map (without either change) | Immersive portrait | Immersive landscape |
| --- | --- | --- | --- |
| 2.8″ | 240 × 196 | 240 × 276 | 320 × 196 |
| 3.5″ | 320 × 334 | 320 × 426 | 480 × 266 |

### Road visibility and street labels

**Map → Setup → Vector thickness** cycles 1, 2 (default), and 3 px. The saved setting applies to vector roads and trails on the native display in both orientations; contours, water/land and building outlines retain a 1 px stroke to preserve detail. Raster images and the browser viewer are unchanged. Changing thickness invalidates the pixel cache, not the stored map geometry.

Named major roads are eligible for labels from zoom 13, other streets from 14, trails and points of interest from 15, and contours from 16. Directional words (including Northeast / North East → NE) and common street suffixes are shortened at display time; the original source names remain in the PCV pack. A bounded viewport-wide candidate pass prioritizes roads, uses visible segments instead of only feature midpoints, suppresses duplicate names, and places high-contrast labels with collision and overlay avoidance. Actual names depend on the source zoom and metadata included in the pack. Existing PCV1–3 maps need no re-export if they already contain names. At label zooms, changing the view requires full geometry/label redraw, while stationary reuse remains active; verify panning speed at zoom 13+ on Max Battery and legibility at all three thicknesses.

### Portrait/landscape display

Tap **Rotate** in the six-action map dock to toggle portrait/landscape. The last map orientation is saved independently of the map location/zoom and immersive setting. The map remains north-up and recalculates coverage and center for the new viewport. GPS, Points, Setup and other screens return to portrait; when returning to Map, the saved map orientation is restored.

Both LCDs continue receiving their native portrait RGB565 framebuffer. Map-only landscape renders into a separate, lazily allocated 16-bit PSRAM sprite, then transposes it into the physical framebuffer at presentation. This avoids relying on unverified ST77922/ILI9341 hardware axis-swap commands and preserves the normal UI framebuffer geometry. A landscape sprite adds up to 150 KiB (2.8″) or 300 KiB (3.5″) plus the sprite guard pixel; it is released on exit or portrait toggle. If it cannot be allocated, the device falls back to an available portrait map and reports the error. Portrait map rendering does not pay the transpose cost. Changing orientation invalidates framebuffer reuse without discarding loaded map geometry; the map's own logical dimensions also drive both transformed touch contacts, pinch midpoint, buttons, dock, overlays, and crosshair. The physical touch controller remains in its original orientation.

Host regression tests cover every logical/physical pixel mapping on both LCD sizes, RGB565 transpose, both header modes, dock hit targets and pinch zoom through the same touch transform. Both modular builds compile. Verify on both physical devices: portrait and landscape panning/pinch/buttons; north-up and GPS/waypoint alignment; overlays/readability; rotate repeatedly; exit to portrait GPS/settings/Home and return; reboot persistence; sleep/wake; dense map responsiveness in Max Battery mode; and memory/transfer/current overhead. Landscape speed and display orientation have not been hardware-verified. The rest of the application remains portrait.

## Next development stages

| Stage | Work |
| --- | --- |
| Initial implementation | Desktop vector compiler (online range reader or local archive), native line/point renderer, zoom 20, scale bar, optional CLI GeoJSON contours, shared browser viewer and native raster compatibility |
| Hardware benchmark | Real Columbia Gorge and dense Vancouver-area samples: cold/warm pan/zoom, GPS alignment, tile byte distribution, PSRAM, battery profiles, hotspot concurrency |
| Production storage | Evaluate direct PMTiles/MVT and indexed, chunked PCV packages; benchmark and optimize dense chunk reads, multiple managed regions, source metadata and resumable installation |
| Topographic data | Compile separately sourced USGS 3DEP contours/DEM, filled polygons, contour labels, optional shaded relief; worldwide sources separately |
| Cartography | Native per-layer settings, feature visibility by scale, label collision and road styles, browser pinch zoom, raster browser mode |
| Navigation | GPX import/export, SD-backed tracks, breadcrumb, return-to-start, outdoor POI search, route planning; no automatic routing until tested |
| Shared portal | Explicit GPS/waypoint sharing opt-in, revocation, browser geolocation with secure-context constraints, personal track privacy, reusable packages for Deck/Portable |

## Indexed storage and rendering milestone

**Approved January 1, 2027 — next mapping work after the separate native touch/zoom fix is complete.** Do not make competing changes to the in-flight touch implementation. Start from the accepted touch build and retain its gesture behavior, enlarged controls and CPU profile settings. IceNav v3 is a useful architectural benchmark for indexed regional archives and incremental rendering; do not import its GPL-covered code into our MIT firmware as part of this work.

1. **Baseline:** use identical suburban Vancouver and Columbia Gorge vector packs on both LCD boards. Record cold and warm pan/zoom latency, worst-case dense-cell latency, SD file opens/bytes read, draw time, PSRAM/heap use and current at Max Battery (including the reported 5,000 ft scale), Balanced and Performance. Record hotspot coexistence separately.
2. **Indexed storage:** evaluate a versioned regional archive containing the existing bounded PCV geometry chunks, with canonical XYZ/part lookup to validated offsets and lengths. Compare a compact index against direct PMTiles/MVT access before stabilizing the format. Avoid opening a file per chunk or loading the entire map index into RAM; retain source zoom overzoom, coverage, metadata and attribution. Bound all reads, reject invalid offsets, truncation and unsupported versions, and distinguish missing/corrupt tiles from known empty ones.
3. **Exporter and compatibility:** add indexed export to Pocket Toolkit using the same geometry inputs and preview/selection workflow. Keep existing PCV1/PCV2 SD packs and raster maps readable; no mandatory re-export for existing users. Keep canonical browser tile and chunk endpoints compatible by resolving indexed reads in the firmware, without exposing arbitrary SD paths or personal data.
4. **Rendering:** profile the bottleneck before changing drawing code. Evaluate viewport/feature bounding-box culling, zoom-aware level of detail, bounded cache and directional prefetch, pixel/geometry reuse during panning, incremental redraw of newly exposed strips, and frame-budgeted progressive loading. Preserve map continuity at boundaries, GPS alignment, scale, mode styling and touch responsiveness. Prioritize measurable improvement in Max Battery mode without increasing the default CPU frequency or cache without evidence.
5. **Acceptance:** compare old and new packages generated from the same geometry for size, file count, render equivalence and latency. Test index bounds, dense chunks, missing/corrupt archives, map reload and fallback, overzoom, portal reads, and both firmware builds. On hardware, repeat the baseline tests and verify no material regression in battery current, heap, hotspot responsiveness, pinch or zoom. Publish measured results and keep legacy support until the indexed path is proven.

The archive layout and performance targets are intentionally provisional until the baseline is measured. This is display-storage work, not an offline routing engine or a change to the current map source data.

## Verification

Host tests cover PCV1 and PCV2 manifests, bounded dense chunks, long-feature continuity, bounds, overzoom, malformed cell rejection, canonical portal routes, HTTP binary response, and a synthetic PMTiles compiler/API export with a clipped trail, contour and campsite, plus geographic contour overlay clipping. The browser script has a headless test for loading, drawing, mode selection, malformed input and overzoom without requesting higher source zooms. Both modular LCD targets built successfully. Build them again after subsequent edits before hardware testing. Real source downloads and physical rendering, including power/performance, still require user validation. Carry an independent map/navigation method when hiking; this prototype is not proven for safety-critical navigation.

Native touch follow-up (January 1, 2027): Aaron reports vector maps render decently, but the zoom targets are difficult to hit, pinch is missing, and panning is sluggish in Max Battery near a 5,000 ft scale. Native multi-contact drivers now support midpoint-anchored discrete pinch zoom; larger buttons, tighter pan timing and renderer optimizations retain the 80 MHz profile. Hardware retest is pending on both displays.

**Indexed PCV3 functional acceptance (January 1, 2027):** Aaron reports good perceived performance with the new indexed maps even in Max Battery mode (80 MHz). This is a qualitative hardware result and resolves the initial responsiveness concern for the tested configuration; board, region, scale and quantitative latency/current measurements were not specified. Keep the existing renderer and profile settings as the baseline for further mapping work. Both-board validation, dense-region benchmarks and portal checks remain open.

**Display feedback (January 1, 2027):** Aaron reports the mapping and interface look good on the tested device (model unspecified). Requested better street-name visibility, abbreviated compass directions, and adjustable line thickness. Both-board hardware verification of the new label and stroke choices remains pending.
