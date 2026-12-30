# PrepperCache Pocket feature tracker and roadmap

**Last reviewed December 30, 2026 · Modular firmware 0.2.0-dev**

**Next up** — The Applications launcher, notes, BLE keyboard support and two native games are implemented; Aaron reported successful gameplay at the end of the session. Next: validate the keyboard and notes on hardware, finish AA power investigations and regression checks, then resume Phase 2 color topographic exports. See [next-session priorities](#next-session-priorities).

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
| Six-icon dock | 🔵 | 🔵 | — | 0.2 | P1 | Applications replaces the flashlight dock icon; verify six touch targets, active radios and unread dot |
| Back, Home and page arrows | 🔵 | 🔵 | — | 0.2 | P1 | Back restores the parent page. Home opens the first category page |
| Manufacturer ILI9341V panel calibration | 🟡 | — | — | 0.2 | P1 | December 29, 2026: Aaron confirmed improved display appearance and resolved image retention after vendor calibration; sleep/wake remains to be checked |
| Brightness slider and color inversion | 🔵 | 🔵 | — | 0.2 | P1 | Drag, release and restart to confirm both settings persist |
| Independent UI and reader fonts | 🔵 | 🔵 | — | 0.2 | P1 | Large UI and Normal reader defaults. Both offer Normal, Large and XL. Check all sizes after restart |
| Horizontal page swipes | 🔵 | [🟢](#hardware-verification) | — | 0.2 | P1 | Check left/right paging on 2.8″ |
| Touch preferences and arrow-only navigation | 🔵 | 🔵 | — | 0.2 | P1 | Check saved switches and brightness dragging with gestures off |
| Info / About and SD reload | 🔵 | 🔵 | — | 0.2 | P1 | Compare version, counts, free space, voltage and heap. Reload stops sharing |
| Charging indicator / USB detection | 🟣 | 🟣 | — | TBD | P2 | Board schematics expose battery ADC only; do not infer charging from voltage. Evaluate a safe hardware status signal before implementing an icon |
| Physical switch / idle blanking | 🟡 | 🟡 | — | 0.2 | P1 | Soft-power GPIO handling removed on both boards; discovery restored. Verify wake, screen-blank reception and current draw |
| Battery percentage and voltage | 🔵 | 🔵 | — | 0.2 | P1 | Lithium Ion mode only; compare estimates against a meter under load and while charging |
| Configurable screen timeout and tap to wake | 🔵 | 🔵 | — | 0.2 | P1 | 15 sec through Never; factory default 30 sec on 2.8″, 2 min on 3.5″. First touch wakes only |
| Power profiles and Settings reboot | 🔵 | 🔵 | — | 0.2 | P1 | Custom, Max battery, Balanced and Performance implemented. Validate CPU speeds, dimming, GPS reception, sleep, reboot and current on hardware |
| Touch IRQ MCU sleep / AA power defaults | 🔵 | ⚪ | — | 0.2 | P1 | 2.8″ GPIO17 light and EXT0 deep sleep; saved settings; bench-check wake, service interlocks and current. 3.5″ blanking only |
| Applications launcher | 🔵 | 🔵 | — | 0.2 | P1 | Four-tile icon; native registry plus SD manifests; built-in apps available without library catalog |
| Mine Finder and Snake | 🔵 | 🔵 | — | 0.2 | P1 | Original games; touch and BLE, three mine difficulties, snake speed variants, timers and sleep; Aaron reports working gameplay (Dec. 30); specific game and board coverage not recorded. Complete both-game, both-board checks |
| SD app package discovery | 🔵 | 🔵 | — | 0.2 | P1 | Data-only manifests for registered engines; optional examples, reject invalid/unknown entries; bench-test both cards and displays |
| Independently installable scripted apps | ⚪ | ⚪ | — | TBD | P3 | Evaluate sandboxed runtime, memory limits, permissions and app API; no arbitrary binary execution |
| White and red flashlight | 🔵 | 🔵 | — | 0.2 | P1 | From Applications, starts white at full brightness. Home restores brightness and inversion |
| Battery type selection | 🔵 | 🔵 | — | 0.2 | P1 | Four saved chemistries; AA modes hide gauge and skip ADC reads. Verify persistence, immediate gauge changes and Li-ion voltage restoration |
| 2.8″ AA rail bypass and peripheral capability validation | 🟡 | — | — | 0.2 | P1 | Prototype powers one onboard 3.3 V rail via TPS buck-boost; verify unpowered rails, safe USB isolation and unavailable functions. [Details](#aa-prototype-power-issues) |
| 2.8″ AA RGB LED and audio shutdown | ⚪ | — | — | 0.2 | P1 | Avoid unnecessary GPIO signaling to unpowered onboard RGB/audio hardware; keep LCD flashlight and normal Li-ion/3.5″ behavior. [Details](#aa-prototype-power-issues) |
| AA battery calibration and power optimization | ⚪ | ⚪ | — | TBD | P2 | Add an upstream AA pack voltage measurement and chemistry-specific curves; measure whole-board sleep current |
| SOS light mode | 🔵 | 🔵 | — | 0.2 | P1 | Repeats white Morse SOS. Toolbar stays visible. Verify timing and exit on both boards |
| BLE keyboard and shared text entry | 🔵 | 🔵 | — | 0.2 | P1 | Pair, reconnect/forget, saved enable and touch-key preference, all modular text editors; verify 518BT BLE compatibility and pairing, radio coexistence, wake and current |
| Additional displays | 🟣 | 🟣 | — | TBD | P3 | Assess separate profiles for larger panels |

## Library and Triage

| Feature | 2.8″ | 3.5″ | Web | Target | Priority | Scope and next check |
| --- | --- | --- | --- | --- | --- | --- |
| SD categories, articles and book parts | 🔵 | 🔵 | 🔵 | 0.2 | P1 | Compare both readers against the same local pack |
| Personal notes | 🔵 | 🔵 | — | 0.2 | P1 | Apps and Library shortcut; SD plain text, create/edit/rename/delete, multiline cursor, touch and BLE, staged saves; verify persistence, paging and recovery on both boards |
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
| ATGM336H GPS reception, fix and position readout | [🟢](#hardware-verification) | [🟢](#hardware-verification) | — | 0.4 | P2 | GPIO46 on 3.5″ confirmed. December 29: 2.8″ P2 UART GPIO44/43 acquired a fix after a prolonged initial acquisition; check repeated starts |
| Live GPS marker on offline street map | 🔵 | [🟢](#hardware-verification) | — | 0.4 | P2 | GPS location marker confirmed on downloaded 3.5″ street map |
| GPS receiver physical power control | 🔵 | — | — | TBD | P1 | GPIO2 active-high control and BSS138 low-side switch operation verified by builder; retained as the likely production design, with remaining electrical and reliability checks pending. [Details](#aa-prototype-power-issues) |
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

## AA prototype power issues

These are separate open work items for the 2.8″ ES3C28P AA-powered prototype, recorded December 29, 2026. The configuration feeds one onboard 3.3 V regulator output from a TPS buck-boost module powered by two AA cells. The firmware battery chemistry selection already disables the onboard Li-ion voltage gauge in AA modes, but it does not switch power rails.

### AA-PWR-01 — Physical GPS power control ([#2](https://github.com/A2ThreeD/preppercache-pocket/issues/2))

**Status:** Working firmware and BSS138 switch verified by builder without a GPS TX series resistor · P1 likely production design; remaining electrical and reliability checks pending.

The original ATGM336H GPS wiring drew power continuously from the 3.3 V rail. On December 30 Aaron connected the LV gate rail of a repurposed BSS138 level shifter to the 2.8″ expansion IO2. Firmware now drives that pin active-high when reception is requested and low when disabled or suspended, with UART pins released before shutoff. The 3.5″ has no switch configured because IO2 is SD data. Typical ATGM336H-5N receiver current is under 25 mA at 3.3 V according to the vendor data sheet; the assembled module and converter input need measurement.

- [ ] Complete validation of the existing BSS138 switch (the likely production design); consider a high-side load switch only if the remaining checks identify a need.
- [ ] Review UART TX/RX states to prevent phantom powering the switched-off receiver; verify startup, shutdown and sleep states and whether a backup supply can be retained.
- [x] Integrate prototype GPIO2 power control with the saved GPS toggle and sleep policy.
- [x] Initial hardware observation: GPS red LED off at boot, on when enabled from Map → GPS (December 30, 2026). Max battery normal draw reported at 50 mA; measurement conditions need confirmation.
- [x] Max battery timed sleep and touch wake verified on the 2.8″ prototype: Makerfire USB meter displayed 0.000 A after about one minute of inactivity, then a tap rebooted the device. USB meter idle current after wake was 58 mA before dimming and 45 mA after dimming. Direct AA input measurements were 78 mA awake, 62 mA dimmed and 1–2 mA in deep sleep.
- [ ] Measure current at the AA converter input with GPS on/off, test reacquisition and verify no regression in mesh, touch or GPS navigation.

### AA-PWR-02 — Buck-boost rail bypass and peripheral availability ([#3](https://github.com/A2ThreeD/preppercache-pocket/issues/3))

**Status:** Open · P1 hardware validation.

The TPS buck-boost output powers one onboard 3.3 V domain, bypassing the ordinary 5 V supply and battery/charger path. Aaron reports the onboard RGB LED, audio circuitry and other 5 V-dependent functions are unavailable in this configuration. The P2 UART 5 V pin and the normal battery ADC/charger path must not be assumed to operate with this wiring. Actual energized rails require verification against the specific schematic and board.

- [ ] Document the precise AA regulator wiring and measure which 3.3 V and 5 V rails are powered; list supported/unavailable peripherals and connector supplies.
- [ ] Validate isolation and backfeed behavior of the external converter and onboard regulators; establish a safe USB programming/power arrangement before combining supplies.
- [ ] Complete the [power source and profile measurement dashboard](power/index.html) for both boards. Initial 2.8″ AA input Max battery readings recorded (78 mA awake, 62 mA dimmed, 1–2 mA deep sleep); loaded battery voltage, light sleep, other profiles, radios/GPS and USB/Li-ion comparisons remain to be measured.

### AA-PWR-03 — Disable onboard RGB LED and audio in AA operation ([#4](https://github.com/A2ThreeD/preppercache-pocket/issues/4))

**Status:** Open · P1 firmware/power optimization.

The modular board startup already sends an RGB-off command and drives the audio amplifier disable state, but it still accesses these GPIOs. Avoid unnecessary signaling to unpowered components and any resulting leakage or backfeed. Disabling software features alone does not physically cut power to a powered peripheral.

- [ ] Make 2.8″ AA operation capability-aware: skip RGB/audio initialization and expose no unavailable audio/LED controls; choose safe pin states after reviewing each peripheral's power rails and enable polarity.
- [ ] Verify pin states through boot, active operation, light sleep and deep sleep; investigate hardware isolation if circuitry still draws power.
- [ ] Preserve the LCD backlight, screen flashlight/SOS, touchscreen, mesh and GPS. Retain normal Li-ion and 3.5″ behavior unless a separate hardware profile is explicitly selected.
- [ ] Build and test both modular targets; measure before/after power at equal brightness, radio and GPS settings.

## Next-session priorities

Track these tasks in [GitHub issue #1](https://github.com/A2ThreeD/preppercache-pocket/issues/1).

1. **P1 — Applications and keyboard:** verify the 518BT mini keyboard advertises BLE HID (Classic-only HID is unsupported on the ESP32-S3), pairing, reconnect, forget, touch-key preference and shared text entry. Test notes via Apps and Library, SD persistence and recovery, both games, optional SD manifests and the flashlight on both displays.
2. **P1 — AA hardware and power:** address the three [AA prototype power issues](#aa-prototype-power-issues), confirm safe USB isolation, and measure actual AA input current across brightness, GPS, radio and sleep modes. Verify screen blanking and light/deep sleep wake.
3. **P1 — Firmware and hardware regression:** verify waypoint creation/rename/preset persistence, two-way mesh messaging/receipts with hotspot on/off and screen blanked, the battery gauge, UI sizes and phone portal. Record exact board/build and test results.
4. **P1 — Color topo export (Phase 2):** render geographically aligned offline topo XYZ tiles, with region/zoom selection, preview, attribution, progress and ZIP packaging; compare GPS positioning with street maps on both screens.
5. **P1 — Release readiness:** validate fresh checkout/CI, document known limitations and recovery, audit reference content licensing and preserve locally supplied files outside public Git.
6. **P2/P3 — Product improvements:** map panning/fix loss, return-to-start and Triage integration, search/bookmarks, saved message presets, real charge-status input, enclosure fit tests, and optional external radios. Explore sandboxed installable scripts only after defining resource, permission and lifecycle limits.

## Session checkpoint — December 30, 2026

- **Display and power:** vendor ILI9341V initialization improved the 2.8″ display; AA battery settings suppress the Li-ion gauge, with configurable screen timeout and MCU sleep on the 2.8″ target. The physical GPS supply, powered rail validation and RGB/audio isolation remain open.
- **Applications:** retained the six-icon dock by replacing the flashlight shortcut with Applications. Notes are accessible from both Applications and Library, stored as plain text separately from reference content. Flashlight/SOS, Mine Finder and Snake use the modular app architecture; SD manifests can expose additional variants of compiled engines. Standalone executable/script packages are not supported yet.
- **Input:** optional BLE HID keyboard integration and shared text editing are implemented; the 518BT pairing and reconnect workflow still needs a documented hardware pass.
- **Device feedback:** Aaron reported that the game is working and everything looks good. This establishes successful gameplay feedback, not a completed test matrix for both titles and both displays.
- **Release:** keep the firmware at 0.2.0-dev; this is a development checkpoint rather than a production release.

## Hardware verification

**December 30, 2026 — checkpoint regression:** all four PlatformIO environments (both modular and both prototype) built successfully and all 16 native C++ test suites passed locally. These are build/host checks, not a new physical verification of all features.

**Local checks on December 28, 2026** — All four touchscreen PlatformIO builds and the original nine native test suites passed. Both modular builds and all ten suites passed after the gesture update. The reader checked 190 text files at both screen widths. The portal returned all 22 referenced JPEGs byte for byte. Later wrap-up reran all 11 native test suites, verified the portal gzip matches its HTML, and passed the synthetic color street exporter test. The latest hardware binaries were not rebuilt during the wrap-up.

**December 28, 2026** — Aaron reported that the current hardware checks are good. Individual test details, board coverage and build identifiers were not provided, so the checklist remains available for recording those specifics. The subsequent font and messaging changes still need device testing.

**December 28, 2026 — later bench session:** After soft-power GPIO polling was removed from both devices, both nodes were visible in Nearby. Earlier tests showed one-way or absent reception. No exact build ID or completed receipt/relay matrix was recorded. The latest waypoint editor is present in code but Aaron reported not seeing it on-device; reflash the modular environment before recording a pass. Charging detection was investigated: there is no firmware-visible charger status or VBUS signal on either referenced schematic.

Mark a box only after the corresponding check passes. Record the date, build or commit, board, pack, phone if applicable and result in the evidence column or a linked issue.

| Check | 2.8″ | 3.5″ | Evidence or next action |
| --- | --- | --- | --- |
| ILI9341V panel appearance after vendor calibration | ☑ | — | December 29, 2026 — Aaron confirmed improved colors/black levels and no previous-image ghosting. Inversion and sleep/wake remain separate checks; exact firmware revision and brightness were not recorded. |
| Boot, panel colors, touch and artwork | ☐ | ☐ | Check all six dock targets and the longest category names |
| Smooth scrolling and page swipes | ☐ | ☑ | December 28, 2026 — Aaron confirmed the gesture update looked good and worked well on the 3.5″ board (`pocket-next-35`). Exact revision and SD pack unspecified. |
| Settings, battery and wake | ☐ | ☐ | Restart with changed settings and compare readings |
| Mine Finder, Snake and SD app discovery | ☐ | ☐ | Dec. 30 — Aaron reported working gameplay; title and board unspecified. Verify built-ins without SD, optional/invalid manifests, win/loss, flags, direction controls, pause, sleep and return to launcher |
| Applications and personal notes | ☐ | ☐ | Both access routes, no book catalog, touch/BLE editor, create/rename/save/reboot, discard/delete, write failure and recovery |
| [Flashlight](pocket-firmware.md#flashlight) | ☐ | ☐ | Start dim with inversion on. Check white, red, two SOS cycles, timeout override and restoration on Home |
| Library, Triage, images and recovery | ☐ | ☐ | Check every font size, Back and Home, then retry without the card |
| GPS reception and position readout | ☑ | ☑ | December 28, 2026 — Aaron confirmed eight satellites, latitude, longitude and altitude on the 3.5″ board after changing GPS RX to GPIO46. December 29 — 2.8″ P2 UART receiver acquired a position fix after an initially prolonged acquisition. |
| Desktop street map download, SD installation, zoom and GPS marker | ☐ | ☑ | December 28, 2026 — Aaron confirmed the downloaded street map works on the 3.5″ Pocket, the GPS location is marked, and zoom in/out works. Exact map region and build revision unspecified. |
| Remaining maps, GPS settings and waypoints | ☐ | ☐ | Open without a card or module, pan both layers, zoom topo, test fix loss, motion and centering, reboot with saved settings and waypoints |
| Phone portal | ☐ | ☐ | Scan inline and enlarged join codes, tap Address for web QR, verify counts as two phones join and leave, test search and enlarged pictures |
| Mesh discovery | ☑ | ☑ | December 28, 2026 — both nodes saw one another after removing soft-power GPIO polling. Revision unspecified; sustained discovery and expiry still need testing. |
| BLE keyboard | ☐ | ☐ | Pair and reconnect, PIN, all text editors, touch-key fallback, reboot/forget, mesh/hotspot coexistence, screen wake and current |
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
