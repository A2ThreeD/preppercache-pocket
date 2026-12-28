# Pocket Reader guide

This guide preserves the X4 Classic pilot plans, design details, content notes, and field tests. For build instructions, see [Reader firmware](custom-firmware.md).

## Roadmap and acceptance tests

This document records the existing X4 Classic **Pocket Reader** pilot and its field tests. For the full Pocket product family and new enhancements, see the [product roadmap](product-roadmap.md).

### Product goals

- Find a relevant, source-attributed reference with physical buttons and no network.
- Carry a useful library on a replaceable microSD card. Keep installation, updates, and rollback possible from a computer and a spare card.
- Make short instructions, warnings, and diagrams readable on the 4.3-inch screen. Preserve the publisher, edition and jurisdiction so readers can judge whether a reference applies.
- Improve field protection and runtime where the measurements justify the additional size, weight, and complexity.

### Milestones

| Milestone | Deliverable | Acceptance |
| --- | --- | --- |
| M0 · Unit intake | Baseline for the first X4 Classic | Record hardware and firmware identifiers, charge adapter, original card contents and backup, key behavior, and stock reading behavior. Verify that a separate card can be read. |
| M1 · Card-only pilot | Four existing DisasterReference EPUBs on a spare card | Open every title offline, reach the relevant section in each, turn pages, and confirm the files remain available after a cold boot. Check larger text and daylight and lamp readability. Record elapsed times, button presses, and failures. |
| M2 · Reader firmware evaluation | Compare stock navigation with an unmodified CrossPoint build if the unit has a verified install and rollback path | Run the same tasks and test resume, missing-card handling, and restoration. Compare actual lookup times, setup burden, and battery behavior. Capture the firmware tag and the card pack version in each run. |
| M3 · Category launcher spike | Original button-driven launcher in the simulator, then on a recoverable X4 Classic if justified | Reuse the reading engine. Pass the route, missing-card, corrupt-manifest, and update cases below. Keep the card readable with ordinary browsing. |
| M4 · Case and power prototypes | Measured removable shell, stock battery baseline, external charging trial | Compare fit, controls, screen clearance, mass, pocketability, and measured runtime. Evaluate an internal cell only after the electrical and mechanical checks in the hardware design. |
| M5 · Field kit | Reviewed card image or copyable bundle, source inventory, setup and recovery instructions, and bench results | Restore a spare card from the release bundle and rerun the offline field tasks. Include a firmware build or CAD files when those options pass their own tests. |

M1 can start on stock firmware. Take the stock power baseline during M0–M1 and gather enclosure measurements while the content pilot is in progress. Restrict the first pack to a small U.S. pilot. Choose the target region, map area, runtime, and finished carry size before expanding the field kit.

### Field tests

Run with Wi-Fi off and no connected phone. Start each lookup from Home after wake and use the earliest point where the instruction is readable as the stop time. Record the category, elapsed time, number of button presses, wrong turns, and whether the user had to zoom or change font size. A proposed launcher goal is a typical lookup in **15 seconds and five presses or fewer** for a featured title, measured after one familiarization run. Record the stock result even if it exceeds the goal. Include a second person unfamiliar with the pack if available.

| Scenario | Expected outcome |
| --- | --- |
| Find emergency water storage, immediate flood guidance, outage guidance, and the preparedness checklist | Each test lands on the right title and section. Warnings, units, and ordered steps are legible. |
| Repeat in bright daylight and in a dark room using a headlamp | Text is readable, controls can be found by feel, and page turns leave critical text legible. Document any loss of visibility or unintended presses. |
| Exit a title, reopen it, then sleep and wake | Reopen or Resume returns to the expected position. Back returns to the originating list in the custom launcher. |
| Cold boot with a missing card, then with a spare card | The device remains responsive and shows useful recovery guidance. The spare card restores the library. |
| Introduce an incomplete pack, malformed manifest, or missing title | The custom launcher shows a clear error or offers ordinary file browsing. Valid EPUBs remain accessible. |
| Replace the pack and roll back to the previous card | Unchanged titles are still identifiable, invalid resume entries are recoverable, and the previous card restores the earlier library. |
| Try a synthetic diagram and a synthetic table with long labels | Review at normal reading size. Every symbol, column label and important value remains legible. |

Record date, tester, device revision, firmware, microSD, pack version, lighting, and pass or fail. Capture photos for display and fit checks. Track host inspection, simulator results, and physical results independently.

## Reader navigation and CrossPoint design

The [custom firmware pilot](custom-firmware.md) documents the implemented menu, map viewer, and build. The design below records the initial comparison and launcher proposal.

### Navigation goals

Get from wake to a useful heading in a few button presses. Make topics visible at Home, provide a consistent route back, and keep the last open book easy to resume. The Survival Codex's public preview shows topic-based entry points, maps, and bookmarks. Treat those as product cues and design the menu around PrepperCache's own library and X4 Classic controls. [Survival Codex public preview](https://survivalcodex.com/pages/whats-inside)

Proposed Home with a full pack:

```text
PrepperCache Pocket
Resume: [last title, when available]
First Aid
Water and Food
Weather and Shelter
Power and Utilities
Prepare
Communications
Maps and Navigation
Browse Files
Settings
```

Show only populated categories and place the most urgent topics toward the top. Use a marked selection with high contrast and a visible scroll cue. Reuse native input mapping so the case and firmware can share the same labels. Confirm and Back work the same way on every list. Within a title, use CrossPoint's normal page turns, chapter navigation, and reader menu. Back restores selection and scroll position to the list that launched the title. Keep the pack version and source details accessible from the library or the title.

### Compare three entry points

| Approach | Use it to learn |
| --- | --- |
| Stock firmware with sorted folders | Whether the current hardware and buttons are good enough to field a first pack. |
| Unmodified CrossPoint with the same microSD layout | Whether upstream file browsing, favorites or recent titles, chapter navigation, and reading settings already meet the lookup goal. Try upstream configuration with the same task set. |
| Thin CrossPoint fork | Whether direct category routes materially improve speed or reduce wrong turns. Measure the gain against the ongoing cost of maintaining firmware and recovery. |

CrossPoint's SD plugins are aimed at catalogs and integrations. Verify a documented offline Home hook before treating plugins as an alternative to a launcher patch. [CrossPoint 2.0 release overview](https://crosspointreader.com/blog/release-2.0.0) · [CrossPoint user guide](https://github.com/crosspoint-reader/crosspoint-reader/blob/2.0.0/USER_GUIDE.md)

### Upstream baseline and recovery

- Candidate baseline is [CrossPoint 2.0.0](https://github.com/crosspoint-reader/crosspoint-reader/releases/tag/2.0.0), commit `42d58da`, with the Classic-specific `crosspoint-2.0.0-x4c.bin` asset. Check its published digest and current model guidance before use.
- Identify the actual unit's sales region and installed firmware. Verify that the supported X4 Classic install path and a usable rollback path apply to that unit. The pogo-pin interface and regional firmware can affect available methods. Preserve SD contents and factory calibration through any approved recovery procedure. Keep the stock card-only pilot available if recovery cannot be established. [CrossPoint installer](https://crosspointreader.com/install) · [Device comparison](https://crosspointreader.com/device-comparison) · [X4 Classic installation discussion](https://github.com/crosspoint-reader/crosspoint-reader/discussions/3769)
- For a fork, pin the upstream commit and SDK submodule. Build an unmodified baseline first using the Classic's PlatformIO `x4c` environment. Record the toolchain, build environment, firmware hash, and packaging used. Confirm the simulator workflow against the corresponding firmware and X4 Classic profile. Different display controller variants need separate physical evidence where available. [Tagged PlatformIO configuration](https://github.com/crosspoint-reader/crosspoint-reader/blob/2.0.0/platformio.ini) · [CrossPoint simulator](https://github.com/crosspoint-reader/crosspoint-simulator) · [Free-Ink X4 Classic support](https://github.com/Free-Ink/freeink-sdk/blob/main/docs/xteink-x4c-support.md)
- Preserve upstream MIT notices. Before distributing a forked binary, audit the exact pinned dependency and asset licenses and meet their source, license, and notice requirements. Current upstream documents that its combined executable includes wolfSSL under GPLv3. Apply the project header to original code with the correct per-file license. [Tagged CrossPoint license](https://github.com/crosspoint-reader/crosspoint-reader/blob/2.0.0/LICENSE) · [Current upstream license notes](https://github.com/crosspoint-reader/crosspoint-reader/blob/develop/LICENSE)

### Launcher implementation proposal

Load a bounded, versioned manifest from the card. Keep category and title order in the pack and open files using existing CrossPoint reader entry points. Reuse upstream reader state where practical. Tie any launcher-specific resume or favorites metadata to stable resource IDs and handle a title whose path or content changed.

Validate relative paths, reject unsupported schema versions, and handle unavailable files without trapping the user. Show a short explanation and expose Browse Files and Settings when a pack is missing or unreadable. Keep navigation and reading usable with Wi-Fi disabled. Preserve upstream power management and library tools. Defer title search until the curated library grows enough to need it, then evaluate upstream search before adding a new index.

Explore the launcher in the simulator first with valid, missing, truncated, and oversized manifests and a mix of EPUB sizes. Physical acceptance covers Classic button behavior, sleep and wake, e-ink refresh, readability, card recovery, and any impact on runtime. Use the [same lookup protocol](reader-guide.md#field-tests) for every firmware.

### Boot and sleep artwork

The custom firmware embeds the [480 × 800 monochrome logo](../assets/branding/preppercache-pocket-eink.png) in its boot screen and [Light and Dark sleep screens](custom-firmware.md#sleep-screen). The [shield mark](../assets/branding/preppercache-pocket-mark.svg) is also used in the File Transfer web interface and the Map Exporter.

To preview the artwork on upstream CrossPoint 2.0.0, place the [uncompressed 24-bit BMP](../assets/branding/sleep.bmp) at the microSD root as `sleep.bmp` and set Sleep Screen to **Custom**. The BMP and PNG contain identical black-and-white pixels. [CrossPoint custom sleep images](https://github.com/crosspoint-reader/crosspoint-reader/blob/2.0.0/USER_GUIDE.md#custom-images)

## Rugged case and power design

### X4 Classic baseline

The X4 Classic is a 4.3-inch, button-operated reader with no frontlight or touchscreen. XTEINK lists a 114 × 69 × 4.9 mm body, 68 g mass, a 920 mAh battery, microSD, and pogo-pin charging. The Free-Ink SDK documents the 800 × 480 display and several controller variants. Use these values for initial planning and measure the actual unit for CAD and power tests. [XTEINK specifications](https://www.xteink.com/products/xteink-x4-classic-pocket-ereader) · [Free-Ink X4 Classic support](https://github.com/Free-Ink/freeink-sdk/blob/main/docs/xteink-x4c-support.md)

During intake, take front, back, and edge photos alongside a scale. Record stock firmware, model and regional markings, adapter style, and stock mass. Use the bottom-left corner of the front face as the CAD datum, with the device upright. Record which features are visible and which require later inspection.

| Measure | Needed for |
| --- | --- |
| Overall envelope, taper, and corner radii | Case pocket and print tolerance coupons |
| Active display edges, surrounding bezel, and safe support surfaces | Bezel opening, raised rim, cover clearance, and retention |
| Button position, protrusion, travel, and finger access | Recesses or external actuators, including use with light gloves |
| microSD insertion and removal envelope, reset access if present | Service openings and card recovery |
| Pogo contacts, adapter footprint, cable exit, and magnet location | Docking and charging clearance |
| Center of mass and grip areas | Lanyard anchor and one-handed operation |

### Enclosure concept

Start with a removable bumper and rigid face cover around the intact reader. Use compliant pads at measured frame contact points. Transfer retention and cover loads through the body perimeter. Keep a clearance gap over the display and leave adequate space for cable insertion, button travel, and microSD removal. Add a lanyard attachment to the outer shell as an optional feature. Compare access with the face cover on and removed.

Create parametric CAD from the measured unit, with independent controls for wall thickness, print clearance, display opening, and control cutouts. Print a corner coupon and a button or charge-adapter coupon before printing the full shell. Record material, print orientation, tolerance, added mass, and any fit changes.

Test fit without forcing the device into the case. Check for bezel deflection, display contact, false button presses, grip with light gloves, adapter seating, card removal, and pocket carry. Use a dummy of the reader's size and mass for early drop trials. Define any drop or ingress target before claiming protection. Carry a headlamp or other external light for night reading.

### Power options

| Option | Prototype intent | Evidence to collect |
| --- | --- | --- |
| Stock internal cell | Establish the baseline with the original adapter | Idle or sleep drain, representative reading sessions, recharge time, and low-battery behavior |
| Detachable USB power bank through the factory charging adapter | Extend field runtime without opening the device | Adapter retention, power-bank low-current cutoff, recharge time, runtime gain, and total carried mass |
| Larger internal cell in a replacement rear housing | Explore only if baseline and external power miss the agreed carry or runtime targets | Exact cell chemistry and voltage limits, connector polarity, protection and sensor arrangement, charge IC behavior, gauge compatibility, available volume and swelling clearance, thermal margin, and strain relief |

Measure per firmware with Wi-Fi off, the same pack, the same starting charge criteria, and the same read/sleep routine. A proposed first comparison is seven days of observation with one 15-minute daily session and a repeatable page-turn count. Record gauge readings, elapsed time, and any shutdowns. Record recharge energy at the adapter if a suitable meter is available. Report meter location and keep input energy distinct from cell capacity or estimated reader consumption.

Use the stock adapter for external power trials. Evaluate any internal replacement as its own electrical and mechanical design, with the charger and gauge verified for the specific cell and a protected, serviceable mount. The case and the battery experiment can proceed independently once stock measurements are available.

## DisasterReference integration

DisasterReference owns source selection, editorial review, extraction, and reusable formats. PrepperCache Pocket owns the subset carried on the reader, card layout, topic order, and device acceptance. Send extraction fixes and reusable e-ink layout changes upstream. Keep one stable DisasterReference resource ID for each title, even when the device uses a shorter label.

The DisasterReference catalog and export folders follow the Pocket menu. Use its `catalog/pocket-categories.csv` for exact labels and SD paths. Use `published/publication-review.csv` for the resource ID, category, subcategory, cleared EPUB path, and EPUB checksum. Copy the reading file directly into the matching folder under `PrepperCache/` and keep its provenance under `PrepperCache/Sources/`. The Pocket's Maps menu opens map packs. Map-reading guides live under Prepare.

### Six-title pilot

The [content pack builder](custom-firmware.md#microsd-pilot) stages these DisasterReference EPUBs. The source library uses a resource-ID folder for each EPUB and its provenance.

| Resource ID | Path under `PrepperCache/` |
| --- | --- |
| `ready-gov-build-a-kit` | `Prepare/Build a Kit.epub` |
| `cdc-power-outage` | `Prepare/Power Outage.epub` |
| `nps-shelter-site-selection` | `Survival/Shelter/Shelter Site Selection.epub` |
| `nws-during-a-flood` | `Survival/Shelter/During a Flood.epub` |
| `cdc-emergency-water-supply` | `Survival/Water/Emergency Water Supply.epub` |
| `epa-flooded-homes` | `Rebuild and Repair/Flooded Homes.epub` |

Use a spare card already readable by the unit. Keep a host-side record of the source IDs, source snapshot, and copied checksums. Eject the card, open the library through the installed firmware, and run the [lookup checks](reader-guide.md#field-tests). Verify safety-critical adaptations against their originals before field use.

### Layout for the X4 Classic

Use **reflowable EPUB** for most titles. TXT is a recovery format for appropriate text-only references. Use a **480 × 800 px portrait design grid** for illustration and fixed-page evaluation. Preview the usable area on-device with the selected font, margins, and status bars. CrossPoint's documented native formats include EPUB, TXT, XTC/XTCH and BMP. XTEINK also describes stock PDF support as limited. [Free-Ink device profile](https://github.com/Free-Ink/freeink-sdk/blob/main/docs/xteink-x4c-support.md) · [CrossPoint formats](https://github.com/crosspoint-reader/crosspoint-reader) · [XTEINK formats FAQ](https://www.xteink.com/products/xteink-x4-classic-pocket-ereader)

- Prefer one column, short headings, selectable font size, lists, and chapter navigation. Put the first actionable section near the front. Confirm that users can reach it using buttons and the chapter menu.
- Keep each warning with its related step. Preserve units, thresholds, exceptions, and the order of instructions. Review the rendered adaptation side by side with the original.
- Use high-contrast grayscale diagrams and give symbols text labels. Replace dense tables with labeled rows or split comparable columns across pages while repeating headers.
- Evaluate XTC/XTCH for drawings, map sheets, and other material that depends on exact placement. Test fixed pages at actual pixel dimensions and at normal viewing distance. Split crowded sheets into adjacent pages with a legend, area name, date, and page or grid references.

### Pack format proposal

Stage each release on the host with all books and a versioned manifest under `PrepperCache/`. Validate it before writing the spare card. Keep the previous verified release on a separate card or in a complete host backup.

| Scope | Required metadata |
| --- | --- |
| Pack | Manifest schema version, pack version, build date, region and language, DisasterReference revision, ordered category IDs and labels |
| Title | Stable resource ID, category ID, list order, display title, relative file path, format, file SHA-256, publisher, source URL, edition or retrieval date, jurisdiction, and rights or attribution reference |

Require unique IDs, valid relative paths rooted in the pack, visible source credit, and agreement between manifest and staged file hashes. Preserve source notices and record meaningful conversion changes. Include publicly cleared derivatives in public packs after checking terms for the chosen output and audience. Keep personal copies, household information, and restricted derivatives outside public builds. Use distinct content pack versions independently of firmware versions.

Curate reading files within Prepare, Survival, Rebuild and Repair, and Wikipedia. Keep the Survival topics in the firmware menu order, including Defense. Curated map sheets and navigation references are candidates after a region is chosen. Include source attribution and sheet dates, and test symbols and labels on the panel.
