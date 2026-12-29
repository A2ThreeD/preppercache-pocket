# PrepperCache Pocket feature tracker and roadmap

**Last reviewed December 28, 2026 · Modular firmware 0.2.0-dev**

**Next up** — Phase 1 color street-map export is verified on the 3.5″ Pocket. Next: reflash and verify the waypoint editor, recheck mesh/hotspot reliability, then implement Phase 2 geographically aligned color topographic exports. See [next-session priorities](#next-session-priorities).

[Interface](#interface-and-power) · [Reading](#library-and-triage) · [Wi-Fi](#wi-fi-and-phone-portal) · [Mesh](#mesh-communications) · [Maps](#maps-and-location) · [Personal tools](#personal-tools) · [Release](#content-and-release) · [Other editions](#other-editions-and-shared-tools)

## How to read the tracker

The columns track `pocket-next-28`, `pocket-next-35` and their phone portal. Web describes what someone can do in a browser. Test the portal with both boards before marking it verified. See the [firmware guide](pocket-firmware.md) for build, upload and operating instructions.

| Status | Meaning |
| --- | --- |
| 🟢 Verified | Passed the relevant physical checks on this target, with evidence recorded below |
| 🔵 Implemented | Code is present and builds. Hardware or live phone checks remain |
| 🟡 Partial | A usable subset exists. The last column identifies the gap |
| ⚪ Planned | Agreed direction or backlog item awaiting implementation |
| 🟣 Considering | Needs a decision, hardware evaluation or feasibility work |
| — | Outside the current scope for this target |

**P1** covers current validation, release prerequisites and the next development step. **P2** covers follow-on work. **P3** covers later improvements and research. For implemented features the priority applies to verification or remaining work. **0.2** means the current development build. **0.3** and **0.4** are proposed milestones. **TBD** means no version has been assigned.

## Interface and power

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| Boot logo and Pocket branding | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Check splash on both panels and the portal header on a phone |
| Single-line categories and color icons | 🔵 | 🔵 | — | 0.2 | P1 | Check long names, counts and folder fallback |
| Six-icon dock | 🔵 | 🔵 | — | 0.2 | P1 | Check touch targets, active radios, unread dot and the active Map icon |
| Back, Home and page arrows | 🔵 | 🔵 | — | 0.2 | P1 | Back restores the parent page. Home opens the first category page |
| Brightness slider and color inversion | 🔵 | 🔵 | — | 0.2 | P1 | Drag, release and restart to confirm both settings persist |
| Independent UI and reader fonts | 🔵 | 🔵 | — | 0.2 | P1 | Large UI and Normal reader defaults. Both offer Normal, Large and XL. Check all sizes after restart |
| Horizontal page swipes | 🔵 | [🟢](#hardware-verification) | — | 0.2 | P1 | Check left/right paging on 2.8″ |
| Touch preferences and arrow-only navigation | 🔵 | 🔵 | — | 0.2 | P1 | Check saved switches and brightness dragging with gestures off |
| Info / About and SD reload | 🔵 | 🔵 | — | 0.2 | P1 | Compare version, counts, free space, voltage and heap. Reload stops sharing |
| Charging indicator / USB detection | 🟣 | 🟣 | — | TBD | P2 | Board schematics expose battery ADC only; do not infer charging from voltage. Evaluate a safe hardware status signal before implementing an icon |
| Physical switch / idle blanking | 🟡 | 🟡 | — | 0.2 | P1 | Soft-power GPIO handling removed on both boards; discovery restored. Verify wake, screen-blank reception and current draw |
| Battery percentage and voltage | 🔵 | 🔵 | — | 0.2 | P1 | Compare voltage estimates against a meter under load and while charging |
| Two-minute blanking and tap to wake | 🔵 | 🔵 | — | 0.2 | P1 | First touch wakes only. Confirm radios remain available |
| White and red flashlight | 🔵 | 🔵 | — | 0.2 | P1 | Starts white at full brightness. Home restores brightness and inversion |
| Configurable timeout and battery calibration | ⚪ | ⚪ | — | TBD | P2 | Save timeout choices and validate the battery curve per board |
| SOS light mode | 🔵 | 🔵 | — | 0.2 | P1 | Repeats white Morse SOS. Toolbar stays visible. Verify timing and exit on both boards |
| Additional displays and Bluetooth keyboard | 🟣 | 🟣 | — | TBD | P3 | Assess input support and separate profiles for larger panels |

## Library and Triage

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| SD categories, articles and book parts | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Compare both readers against the same local pack |
| Triage question tree | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Check the first entry, nested answers and guide links. “I am lost” opens the guide directly |
| Inline JPEGs and enlarged view | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Open The Rule of 3s, enlarge the picture and return to the original position |
| Missing card and image recovery | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Check device retry, retained captions and browser errors during interrupted reads |
| Title search | ⚪ | ⚪ | 🔵 | Web 0.2, device TBD | P2 | Phone searches article and book titles. Add on-device input and results |
| Reading progress and resume | 🟡 | 🟡 | — | 0.2 / TBD | P2 | Device shows page counts. Save and restore positions across sessions |
| Vertical scrolling and optional momentum | 🔵 | [🟢](#hardware-verification) | — | 0.2 | P1 | Test flick and stop, partial rows, inline picture taps, Back position, chat and nearby lists |
| Bookmarks, favorites and recent documents | ⚪ | ⚪ | — | TBD | P2 | Preserve personal lists across content updates |

## Wi-Fi and phone portal

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| Wi-Fi toggle, inline join QR, connection details, live client count and web QR | 🔵 | 🔵 | — | 0.2 | P1 | Join PrepperCachePocket, open the portal and confirm a new key after restart |
| Read-only offline portal | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Test two phones and touchscreen use at once. Local HTTP, up to two phones |
| Restricted file access and request limits | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Only cataloged documents and referenced images. Verify responsiveness during interrupted requests |

## Mesh communications

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| ESP-NOW discovery and automatic names | 🔵 | 🔵 | — | 0.2 | P1 | Both boards saw each other after soft-power polling was removed; confirm sustained two-way messages and expiry after two minutes |
| Conversation view, quick messages and resend | 🔵 | 🔵 | — | 0.2 | P1 | 16 presets with a Send confirmation and 16 messages in RAM. Verify receipts separately from radio sends |
| Relay and duplicate suppression | 🔵 | 🔵 | — | 0.2 | P1 | Use a third device to check forwarding and the four-hop limit |
| Hotspot and mesh coexistence | 🔵 | 🔵 | — | 0.2 | P1 | Start and stop each service in both orders while sending messages |
| Saved mesh state and device name | 🔵 | 🔵 | — | 0.2 | P1 | Verify on and off across reboots, rename while active and check peer identity |
| Custom presets and signal strength | ⚪ | ⚪ | — | TBD | P2 | Edit quick messages and display received signal strength |
| On-screen keyboard and free-form messages | 🔵 | 🔵 | — | 0.2 | P1 | Verify input up to 63 characters and retry after a rejected send |
| Phone chat | — | — | ⚪ | TBD | P2 | Define who may read and send from a phone |
| Authenticated private groups | 🟣 | 🟣 | 🟣 | TBD | P2 | Current broadcasts and receipts are public and unauthenticated. Define pairing and recovery |
| Meshtastic companion integration | 🟣 | 🟣 | — | TBD | P3 | Evaluate connection to an external node |

## Maps and location

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| Offline street map display and zoom | 🔵 | [🟢](#hardware-verification) | — | 0.3 | P1 | Downloaded regional street map displayed and zoomed in/out on 3.5″. Verify panning, saved views and 2.8″ hardware |
| Offline topographic map viewer | 🔵 | 🔵 | — | 0.3 | P1 | Viewer supports XYZ tiles and layer switching; validate with geographically aligned color topo packs |
| Desktop color street map export | 🔵 | [🟢](#hardware-verification) | — | 0.3 | P1 | Phase 1 region selection, zoom presets, storage estimate, preview, progress and SD-ready export. Download and installation confirmed on 3.5″ |
| Desktop color topographic map export | ⚪ | ⚪ | — | 0.3 | P1 | Phase 2: georeference and render USGS topo maps as color XYZ tiles |
| Multiple map regions and catalog | ⚪ | ⚪ | — | TBD | P2 | Phase 3: installed coverage, storage and region management |
| Wi-Fi network join and downloads | ⚪ | ⚪ | — | TBD | P2 | Future phases: join an existing network, restore mesh after disconnect, download maps from a local or internet service |
| ATGM336H GPS reception, fix and position readout | 🔵 | [🟢](#hardware-verification) | — | 0.4 | P2 | GPIO46 on 3.5″ confirmed. Check 2.8″ UART wiring and reception |
| Live GPS marker on offline street map | 🔵 | [🟢](#hardware-verification) | — | 0.4 | P2 | GPS location marker confirmed on downloaded 3.5″ street map |
| GPS settings and motion | 🔵 | 🔵 | — | 0.4 | P2 | Check saved receiver toggle, speed, course, fix loss and map centering |
| Waypoints and return to start | 🟡 | 🟡 | — | 0.4 | P2 | Eight persistent GPS/map-center waypoints, distance and true bearing, map target. Name editing and quick presets are in modular source; latest device flash and name persistence not yet verified. Return-to-start flow and Triage integration remain |
| POI overlays and search | ⚪ | ⚪ | — | TBD | P2 | Add offline sources, filter categories and navigate to selected POIs |
| Breadcrumb trails and GPX exchange | ⚪ | ⚪ | — | TBD | P2 | Check import, export and recovery after interrupted writes |
| Browser maps and phone GPS | ⚪ | ⚪ | ⚪ | TBD | P2 | Require device approval and revocation. Keep private tracks outside served tiles |
| Send my location in mesh chat | 🔵 | 🔵 | — | 0.4 | P2 | Manual GPS screen action sends a fresh fix as a chat message; verify across both boards. Attaching it to quick messages remains future work. |
| Optional mesh position sharing | ⚪ | ⚪ | — | TBD | P2 | Require explicit consent and expiry before broadcasting |
| Routing and offline repeater directory | 🟣 | 🟣 | 🟣 | TBD | P3 | Assess routing separately from bearing guidance. Review directory rights and freshness |

## Personal tools

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| Notes, emergency contacts and information | ⚪ | ⚪ | — | TBD | P2 | Separate private notes from explicitly public emergency information and replaceable packs |
| Checklists, logs, backup and export | 🟣 | 🟣 | — | TBD | P3 | Evaluate waypoint links and recovery after restoring a backup |
| Voice memos and playback | 🟣 | 🟣 | — | TBD | P3 | Confirm microphone, audio output and battery requirements on each board |
| Push-to-talk | 🟣 | 🟣 | — | TBD | P3 | Evaluate latency and power separately from recording |
| Passcode and locked-mode tools | 🟣 | 🟣 | — | TBD | P3 | Define recovery, emergency access, leave-a-message and protection for removable storage |

## Content and release

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| PlatformIO profiles and automated checks | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Build both modular and prototype profiles. Run host tests and confirm boot after upload |
| Content provenance and distribution review | 🟡 | 🟡 | 🟡 | TBD | P1 | MIT software notices exist; vendor reference bundles and local content remain excluded. Audit each content source and redistribution rights before publishing packs |
| Crisis Codex issue #41 review | 🟡 | 🟡 | 🟡 | 0.2 / TBD | P1 | Review and selected mitigations exist. Track open items and device checks in the [finding register](upstream-review-41.md) |
| Resource and reliability testing | 🟡 | 🟡 | 🟡 | 0.2 / TBD | P1 | Host regression tests exist. Measure heap, runtime and recovery on both devices |
| Firmware updates and downloadable releases | ⚪ | ⚪ | — | TBD | P2 | Publish per-board artifacts, install instructions and a tested rollback path |
| Manual pack and map updates from the hub | ⚪ | ⚪ | 🟣 | TBD | P3 | Check compatibility, integrity, capacity and recovery while preserving personal data |

## Next-session priorities

Track these tasks in [GitHub issue #1](https://github.com/A2ThreeD/preppercache-pocket/issues/1).

1. **P1 — Firmware and hardware regression:** flash both modular targets, verify waypoint creation/rename/preset persistence, two-way messaging/receipts with hotspot on/off and screen blanked, and check the power switch, battery gauge and wake behavior. Check all UI sizes and the phone portal.
2. **P1 — Color topo export (Phase 2):** render geographically aligned offline topo XYZ tiles, support region/zoom selection, preview, attribution, progress and ZIP packaging; compare GPS positioning with street maps on both screens.
3. **P1 — Release readiness:** validate fresh checkout/CI, document known limitations and recovery, audit reference content licensing and preserve locally supplied files outside public Git.
4. **P2 — Location and maps:** validate manual GPS sharing, map panning and fix loss, add return-to-start/Triage integration, regional map catalog, and eventually network downloads.
5. **P2 — Hardware and power:** controlled current measurements on both sizes, investigate a real charge-status input and GPS power control; complete and fit-test rugged enclosures.
6. **P2/P3 — Product improvements:** notes, search/bookmarks, configurable timeout, saved messaging presets, then voice memo, access control, shared catalog/hub integration and optional external radios.

## Hardware verification

**Local checks on December 28, 2026** — All four touchscreen PlatformIO builds and the original nine native test suites passed. Both modular builds and all ten suites passed after the gesture update. The reader checked 190 text files at both screen widths. The portal returned all 22 referenced JPEGs byte for byte. Later wrap-up reran all 11 native test suites, verified the portal gzip matches its HTML, and passed the synthetic color street exporter test. The latest hardware binaries were not rebuilt during the wrap-up.

**December 28, 2026** — Aaron reported that the current hardware checks are good. Individual test details, board coverage and build identifiers were not provided, so the checklist remains available for recording those specifics. The subsequent font and messaging changes still need device testing.

**December 28, 2026 — later bench session:** After soft-power GPIO polling was removed from both devices, both nodes were visible in Nearby. Earlier tests showed one-way or absent reception. No exact build ID or completed receipt/relay matrix was recorded. The latest waypoint editor is present in code but Aaron reported not seeing it on-device; reflash the modular environment before recording a pass. Charging detection was investigated: there is no firmware-visible charger status or VBUS signal on either referenced schematic.

Mark a box only after the corresponding check passes. Record the date, build or commit, board, pack, phone if applicable and result in the evidence column or a linked issue.

| Check | 2.8″ | 3.5″ | Evidence or next action |
| --- | --- | --- | --- |
| Boot, panel colors, touch and artwork | ☐ | ☐ | Check all six dock targets and the longest category names |
| Smooth scrolling and page swipes | ☐ | ☑ | December 28, 2026 — Aaron confirmed the gesture update looked good and worked well on the 3.5″ board (`pocket-next-35`). Exact revision and SD pack unspecified. |
| Settings, battery and wake | ☐ | ☐ | Restart with changed settings and compare readings |
| [Flashlight](pocket-firmware.md#flashlight) | ☐ | ☐ | Start dim with inversion on. Check white, red, two SOS cycles, timeout override and restoration on Home |
| Library, Triage, images and recovery | ☐ | ☐ | Check every font size, Back and Home, then retry without the card |
| GPS reception and position readout | ☐ | ☑ | December 28, 2026 — Aaron confirmed eight satellites, latitude, longitude and altitude on the 3.5″ board after changing GPS RX to GPIO46. |
| Desktop street map download, SD installation, zoom and GPS marker | ☐ | ☑ | December 28, 2026 — Aaron confirmed the downloaded street map works on the 3.5″ Pocket, the GPS location is marked, and zoom in/out works. Exact map region and build revision unspecified. |
| Remaining maps, GPS settings and waypoints | ☐ | ☐ | Open without a card or module, pan both layers, zoom topo, test fix loss, motion and centering, reboot with saved settings and waypoints |
| Phone portal | ☐ | ☐ | Scan inline and enlarged join codes, tap Address for web QR, verify counts as two phones join and leave, test search and enlarged pictures |
| Mesh discovery | ☑ | ☑ | December 28, 2026 — both nodes saw one another after removing soft-power GPIO polling. Revision unspecified; sustained discovery and expiry still need testing. |
| Mesh controls and chat | ☐ | ☐ | Check saved state, names, draft recovery and typed messages across both boards |
| Mesh and hotspot coexistence | ☐ | ☐ | Test each direction with hotspot on and off, then with the screen blank |
| Relay and prototype interoperability | ☐ | ☐ | Check a mixed pair and a three-device relay independently |

Use the [hardware test sequence](pocket-firmware.md#hardware-checks-still-needed) and [native checks](pocket-firmware.md#native-tests). The reference pack contains 15 SD categories, 118 articles, 72 sections across two books and 22 JPEGs. Triage is built into the firmware and is excluded from the SD category count.

## Other editions and shared tools

| Edition or tool | Status | Scope and follow-up |
| --- | --- | --- |
| Touchscreen prototype 0.1.0-dev | 🔵 Implemented | Default PlatformIO targets `preppercache-pocket-28` and `preppercache-pocket-35`. Retains legacy map, SOS, GPS and phone tools. GPS pins are unconfigured. See [prototype details](pocket-firmware.md#prototype-features-in-010-dev) |
| X4 Classic Pocket Reader | 🟡 Partial | CrossPoint pilot includes categories, EPUB library, search, maps and file transfer. Preserve its [build](custom-firmware.md) and complete [field tests](reader-guide.md#roadmap-and-acceptance-tests) |
| Reader desktop tools | 🟡 Partial | [SD setup and map exporter](map-exporter.md) support e-ink and color street exports. Live color street export and device use verified on 3.5″; color topo export remains planned |
| Rugged LCD enclosures | 🟡 Partial | Fusion 360 designs for 2.8″ and 3.5″ are in development; hard power switch, 3000 mAh battery and revised 3.5″ speaker/GPS mount require physical fit and assembly testing. Latest Fusion design exports are not present in this checkout. |
| Shared catalog and hub alignment | ⚪ Planned | P1, version TBD. Define stable IDs, source records and versioned metadata. Test one reference on both editions. Keep Kiwix on the hub and device-specific output where needed |

## Tracking conventions

Update this file in the same change as a feature or verification result. Change only the applicable target cells. Split rows when targets diverge, retain the remaining gap for partial work and link evidence before using 🟢. Reopen a status if a regression appears. Keep setup instructions in the [firmware guide](pocket-firmware.md) and architecture decisions in the [architecture guide](architecture.md).

Use one GitHub issue per testable deliverable or investigation. Include the edition, dependencies, acceptance criteria and related hub issues. Suggested labels include `type: bug`, `type: enhancement`, `type: research`, `edition: pocket`, `edition: reader`, `area: content`, `area: maps`, `area: hardware`, `area: communications` and `area: ecosystem`.
