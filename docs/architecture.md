# Pocket architecture

This describes the current edition foundations and proposed shared components. Concrete work is tracked in the [product roadmap](product-roadmap.md).

## Ecosystem

The [PrepperCache hub](https://github.com/A2ThreeD/PrepperCache) runs the larger offline portal, maps and Kiwix library on suitable hardware. Deck is a portable deployment of that platform. Pocket and Pocket Reader are independently usable handheld companions. The hub may later curate and distribute compatible Pocket packs. Curated local references should be prominent on both platforms, with Kiwix providing additional depth on the hub. This is a proposed direction for the hub, not a description of its current implementation.

```mermaid
flowchart TD
    S["Reviewed content sources"] --> C["Shared catalog and pack tools"]
    C --> H["PrepperCache hub"]
    C --> P["Pocket touchscreen"]
    C --> R["Pocket Reader"]
    H -. "Future pack transfer" .-> P
    H -. "Future pack transfer" .-> R
```

## Layers and ownership

| Layer | Responsibility | Status |
| --- | --- | --- |
| Content and catalog | Stable IDs, topic hierarchy, source records, rights, versions and device-specific outputs | Existing Reader pilot; shared schema proposed |
| Desktop and hub tools | Prepare, validate and transfer content and map packs | Reader tooling exists; hub transfer proposed |
| Common device services | Where feasible, shared catalog access, search, settings and pack validation | To be assessed after code inventory |
| Edition applications | Color touch interface and Reader's button-driven CrossPoint interface | Reader overlay and touchscreen PlatformIO project exist |
| Hardware profiles | Display, touch or buttons, storage, battery and optional peripherals | X4 Reader and two Hosyond S3 profiles exist |

Prefer tested shared contracts and data over forcing one UI or one firmware executable across both platforms. Keep CrossPoint as the Reader foundation unless a later evaluation justifies a change. Isolate board-specific drivers and expose capabilities to the UI. Optional modules must not prevent offline reading.

Use PlatformIO as the common firmware build workflow, with separate environments and dependencies for each supported board and edition. Reader already uses a staged CrossPoint PlatformIO environment; the color build has separate named environments. See the build workflow below.

## Repository layout

The current paths remain operational:

| Path | Purpose |
| --- | --- |
| `firmware/pocket/` | Shared touchscreen PlatformIO project and board profiles |
| `sdcard/` | Touchscreen web portal and config, locally supplied wiki/library content |
| `firmware/src/` | Existing CrossPoint Reader overlay, consumed by `tools/stage_firmware.py` |
| `tools/` | Existing Reader pack builders, firmware staging and desktop map exporter |
| `docs/` | Family-wide planning and existing Reader-specific documentation |
| `assets/` | Existing branding; check suitability and rights before reuse |
| `output/` | Existing pilot artifacts and hardware prototypes |

The LCD project has a separate directory and does not move the existing Reader paths. Shared components may be factored out after their contracts are established.

## Content and rights

The target is one logical catalog with stable IDs, category hierarchy, source and attribution metadata, review state, jurisdiction where relevant, and independent pack versions. Actual LCD and Reader file formats may differ. EPUB and CrossPoint formats remain available on Reader; compare lightweight text or structured content and EPUB against real device constraints before choosing the LCD format.

DisasterReference currently supplies the Reader pilot. The touchscreen edition adapts MIT-licensed Crisis Codex software and uses its original SD-card content locally. See [third-party notices](../THIRD_PARTY_NOTICES.md); review source documents, assets and per-item terms before redistributing the pack. An MIT software license does not automatically establish rights or accuracy for all bundled content. Preserve applicable notices and perform editorial review before describing content as vetted. Credit inspiration accurately and attribute any reused material as its license requires.

The modular LCD reader and portal now share an original dependency-free Markdown block parser. The touchscreen firmware and phone portal now support a human-editable CSV catalog v1 and Markdown source records, as described in the [Markdown and catalog guide](markdown-and-catalog.md). Legacy TSV is supported as a fallback. Cross-edition adoption remains planned.

## Packs and updates

The modular builds reserve two 4 MiB application slots and a separate 6 MiB LittleFS content volume in the [16 MiB flash layout](pocket-firmware.md#16-mib-modular-flash-layout). The volume is initialized only if erased and verified, with usage shown in Info/About. It is intentionally empty until editorial and redistribution review is complete. Content resolution/import and OTA are separate planned milestones; the existing SD library remains the active reader source.

Prototype a versioned manifest containing pack ID, schema and content versions, compatible editions, relative paths, file sizes and checksums, plus provenance and license references. Validate paths, capacity and integrity before activation; preserve the last usable pack if an update fails. Content, firmware, maps, settings and personal data have separate lifecycles. Exact schema, encoding, maximum sizes and atomic replacement remain to be designed and tested.

Retain computer-to-microSD transfer for initial loads and recovery. Prioritize a shared transactional pack importer and temporary authenticated file transfer through the existing local hotspot portal; also evaluate USB mass-storage mode for bulk SD transfers and user-initiated hub-to-Pocket LAN sync. See the [content transfer and synchronization plan](content-transfer-and-sync.md). The hub and handheld should eventually use the same tested pack contract and compatibility fixtures. Define deletion, conflicts, backups and power-loss recovery before attempting two-way sync; do not assume the existing Reader pilot already implements this contract.

## Maps, location and communications

The Reader uses existing PCMAP1 monochrome map packs and the map exporter. The modular color viewer uses offline XYZ Web Mercator JPEG tiles, selectable street/topo layers and a bounded PSRAM cache. Its optional UART NMEA receiver is independent from map availability, and waypoints stay in device preferences. The desktop XYZ converter imports local raster tiles, and the desktop region exporter now renders color street tiles from Protomaps vector data with progress reporting. The 3.5″ unit has displayed an exported map, zoomed it and marked its GPS fix. Geographically aligned color topo export and shared regional metadata remain planned. The experimental [shared vector map engine](vector-maps.md) adds a compact PCV1/PCV2 compiler with bounded dense-cell chunks, bounded native line/point rendering and an offline browser Canvas viewer served by the Pocket; existing raster maps remain available. Production format selection, contour data integration, regional indexing, and hardware validation remain open. GPS and repeater directories are optional LCD capabilities; straight-line bearing is separate from routing. Repeater records need source, freshness and geographic scope.

The touchscreen hotspot and portal are implemented, user-controlled features. Nearby ESP-NOW messages and bounded relay/receipt behavior are implemented in modular firmware; manual GPS sharing sends coordinates as an ordinary public chat message. External Meshtastic and MeshCore BLE companion integration is proposed in the [external mesh integration plan](external-mesh-integration.md); automatic location sharing and voice remain separate experiments. Hardware, Wi-Fi channel coexistence, power consumption, delivery behavior and supported board audio must be tested. ESP-NOW is not automatically a multi-hop mesh, and Meshtastic requires suitable radio hardware or a compatible external node.

## Personal data and access

Keep user notes, recordings, waypoints and settings separate from replaceable packs. Define export, restore, storage limits and permissions before adding sync. Explore a UI passcode and explicit locked-mode access for public information and message leaving. A passcode does not protect removable files without encryption; encryption and recovery require a separate design. Avoid promising private storage until implemented and reviewed.

## Verification and release

Maintain edition- and board-specific build instructions, tests and release artifacts. Test content conversion with fixtures, invalid manifests and offline behavior. Test device-specific display, buttons/touch, storage, power and optional modules on actual hardware. Retain upstream notices and check combined firmware distribution terms. Version firmware and packs independently; document compatible versions and recovery paths.

## Project goals

### Purpose

PrepperCache Pocket makes practical knowledge and maps available on a portable, self-contained device without internet or a separate server. Reading trusted, locally stored information comes first. Pocket is a companion to the larger PrepperCache hub, not a replacement for its larger library or server features.

### Product family

- **PrepperCache Pocket:** custom ESP32-S3 color capacitive touchscreen devices. Start with the existing 2.8-inch and 3.5-inch boards; consider approximately 4-inch boards after hardware selection and validation.
- **PrepperCache Pocket Reader:** the XTEINK X4 Classic e-ink reader. Preserve the CrossPoint reading experience, physical buttons and existing Reader pilot.

Share naming, content organization and interaction concepts while adapting presentation and capabilities to each device. A feature is supported only when a particular board and firmware build have been tested for it.

### Goals

1. **Offline knowledge:** boot into a simple portal with reference categories, browse and search local information, and recover gracefully when content or a card is unavailable.
2. **Reliable information:** use curated, reviewed sources with provenance, dates and licensing information. Evaluate Crisis Codex as a design and content reference; do not presume all of its content is vetted or redistributable. Keep general reference material distinct from personal notes.
3. **Maps and location:** offer offline street and topographic maps. On suitable color hardware, investigate GPS, position, saved waypoints and a regional amateur radio/GMRS repeater directory. Navigation and routing are research topics, not release commitments.
4. **Useful personal tools:** provide text notes, user-selected emergency information and checklists; explore voice memos on hardware with appropriate audio. An LCD screen flashlight and SOS pattern are planned tools, not substitutes for dedicated emergency equipment.
5. **Local sharing:** explore a battery-conscious, user-controlled Wi-Fi hotspot and browser portal for reading local content and managing selected files. Make device naming, access and status understandable.
6. **Optional communications:** explore nearby messages, preset replies and keyboard entry; assess a companion connection to an existing Meshtastic or MeshCore node. Evaluate voice, relay and Bluetooth keyboard support separately. Avoid promising range, reliability or board compatibility before testing.
7. **Personal access controls:** explore optional passcode access, configurable emergency information and message leaving. A UI passcode alone does not encrypt SD-card files. Encryption, key recovery and locked-mode behavior need separate design.
8. **Serviceable devices:** support removable storage, clear setup and recovery, content versioning, backup and user-controlled updates. Keep offline functionality available when optional hardware or networking is absent.
9. **Ecosystem compatibility:** develop shared content and package interfaces with the main [PrepperCache](https://github.com/A2ThreeD/PrepperCache) project. The hub can eventually prepare and distribute content; Pocket remains usable independently.

### Boundaries and success

Kiwix remains a complementary large-library service on the main PrepperCache hub; running a full Kiwix server on ESP32 Pocket hardware is not a current goal. Planned web-only microSD collections include cataloged PDFs and an investigation into desktop/hub-converted ZIM content. The [independent full-text search plan](product-roadmap.md#planned-independent-full-text-search-index) uses reproducible catalog-derived indexes with browser-side search and bounded index shards for larger collections, with Markdown as the first format and PDF/ZIM-derived adapters following. See the [extended web-only reference library plan](product-roadmap.md#planned-web-only-extended-reference-library). Pocket should not need the hub to read installed content. It should not attempt to replace dedicated navigation, radio or emergency equipment.

Success means a user can power on a supported device, find and read useful information offline, understand its source, and restore or update its content without losing personal files. Additional capabilities require device-specific acceptance tests and evidence.

## Firmware builds

PlatformIO is the intended common build workflow for Pocket firmware. Each supported hardware profile must have an explicit build environment and documented dependencies. Sharing a build tool does not require the touchscreen and Reader editions to use the same application, framework or upstream source.

### Pocket Reader: XTEINK X4 Classic

The current firmware overlay is staged into a pinned CrossPoint source checkout and built using the `preppercache_x4c` PlatformIO environment. See [Reader firmware](custom-firmware.md#firmware-build) for source revisions, prerequisites, commands, distribution terms and recovery notes. The existing `firmware/src` and `tools/stage_firmware.py` paths remain unchanged.

### Pocket: color touchscreen

The touchscreen project uses named PlatformIO environments for the Hosyond 2.8-inch and 3.5-inch ESP32-S3 boards. Both modular profiles have been exercised on hardware. Bidirectional ESP-NOW discovery was restored after removing soft-power GPIO polling; the 3.5″ GPS receiver and downloaded street map were verified. See the roadmap for remaining per-board checks. See [touchscreen firmware](pocket-firmware.md) for build, upload and SD-card setup instructions.

### Release practices

Record PlatformIO environment, platform and library versions, source revisions, target board, firmware version and artifact checksum. Keep edition-specific artifacts distinct. Test clean builds and the relevant hardware before describing a build as supported. Follow upstream licenses and retain third-party notices.

## Hub integration handoff

The [main PrepperCache repository](https://github.com/A2ThreeD/PrepperCache) owns its hub roadmap and ecosystem documentation. Pocket owns handheld firmware, device profiles and device-side pack handling. The following is a proposed reciprocal update for the main project's `docs/ecosystem-architecture.md`; it has not been applied there.

> **PrepperCache Pocket** is an independent, offline handheld companion in two editions: Pocket for supported ESP32-S3 color touchscreens, and Pocket Reader for the XTEINK X4 Classic. The editions share product goals and aim to use compatible catalogs and content packs. A hub-to-Pocket content workflow and shared interfaces are planned; the devices remain usable without the hub.

Update the main project's capability matrix to distinguish existing hub functionality from implemented Pocket hotspot, local read-only portal and experimental ESP-NOW communications, versus planned synchronization. Link its ecosystem documentation back to the Pocket GitHub repository once the repository URL is confirmed. Do not imply that any of these planned capabilities have shipped.

### Joint work

1. Inventory existing Crisis Codex and DisasterReference content, sources, review status and redistribution terms.
2. Agree on a curated category hierarchy and source metadata usable by both projects. The hub can continue to offer Kiwix for its broader library.
3. Prototype a versioned pack manifest, conversion tools and shared test fixtures before implementing transfers.
4. Define local, user-initiated provisioning and rollback; preserve personal data. Add sync only after conflicts and failure recovery are defined.
5. Track hub and handheld implementation in their respective issue trackers, linking related issues and publishing a compatibility matrix when the contract exists.
