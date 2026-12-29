# Upstream issue #41 — Pocket firmware review

Review target: PrepperCache Pocket 0.1.0-dev, both Hosyond ESP32-S3 PlatformIO profiles, local working tree. Upstream reference: [Crisis Codex issue #41](https://github.com/everyday3d/esp32-cyd-survival-wiki/issues/41), which reviews upstream commit `41ce99a`. The proposed fixes live on the reporter's refactor branch and are not present wholesale in our baseline.

This is a source review, not a penetration test or a board test. The original report also did not test on a physical device. Code references below are relative to `firmware/pocket/src/` unless indicated otherwise. Severity and IDs follow the original report; Pocket priorities are independent.

**Status:** Open = code path still present; Partial = existing changes reduce impact; Deferred = not exercised by the current profiles or feature set (may still exist in source); Addressed = original symptom no longer apparent in the inspected implementation; Verify = hardware/dependency behavior or exact visual symptom needs testing.

## Modular portal follow-up (0.2.0-dev)

The findings below still describe the prototype. The `pocket-next-*` application has a separate read-only portal.

- **N03 and F18** — `modular/services/Portal.h` uses two nonblocking connections with fixed 2 KiB request buffers, 128-byte route limits, three seconds for headers and ten seconds total. The UI loop owns the sockets and closes them before SD reload. Check responsiveness and heap use with two physical clients.
- **F02, N04 and F07** — Only the embedded page, generated catalog and cataloged text documents are available. No directory server, phone GPS, maps, tracks or write API is included. Reassess access controls when maps are added.
- **F51 and F52** — `Hotspot.h` generates a session password and checks the configured WPA2 mode, SSID and key before opening the listener. The local HTTP service has no TLS identity. Test startup failures and reconnection on hardware.
- **Tests** — `tests/portal_test.cpp` exercises the HTTP handler through socket pairs, including timeouts, header bounds, unavailable documents and route restrictions. The optional SD pack run reads every listed article and book part. This does not exercise the ESP32 TCP stack or radio.

## Modular mesh follow-up (0.2.0-dev)

- **N02, N05** — The modular receiver checks packet sizes, versions, kinds, names and hop budgets. Only new messages and receipts with hops remaining are relayed. Direct beacons never relay.
- **F09, F31** — Direct neighbours use the source MAC and refresh their ages every two seconds on screen. The legacy wire format still matches receipts by message ID and reports the first responder by name.
- **F23** — The UI reports local send failures separately from a remote receipt. Rejected typed messages retain their draft. Accepted messages remain available for resend in the conversation history. A successful radio callback alone cannot produce an acknowledgement.
- **F46** — Stopping one service requests the Wi-Fi mode needed by the other. With both off, firmware requests radio shutdown. Verify channel continuity, reconnects and current draw on both boards.
- **N01, F16 remain open** — Broadcasts lack authentication and encryption. The preview accepts printable ASCII. It does not publish or retain peer GPS data.
- **Coverage** — `tests/mesh_state_test.cpp` exercises packet layout, filtering, expiry, duplicate suppression, history bounds and a simulated relay and receipt. `tests/mesh_controls_test.cpp` covers the keyboard and simulated settings persistence, including failed writes. Physical interoperability remains unverified.

## High findings

All five need attention.

| ID | Pocket status | Local evidence / proposed treatment |
| --- | --- | --- |
| F01 | Open | `main.cpp:1423–1430, 1453–1471, 1948–1960`: save routines assume /maps exists and report success regardless of write result. Create a private data directory on demand, propagate checked persistence results. |
| F02 | Open | `web.cpp:247–268, 295–296, 371`: HTTP and HTTPS currently expose the entire map directory. Separate personal points and tracks from map assets and explicitly allow only intended map files. Migrate existing data without losing it. |
| F07 | Open | `web.cpp:230–245`, `gps.cpp:14–28`: phone fixes have no device-side authorization or exclusive owner. Require on-device approval, a single revocable location-sharing session, validated coordinates and freshness. |
| N03 | Open / verify runtime impact | Pinned Arduino-ESP32 2.0.17 `libraries/WebServer/src/Parsing.cpp:76–104, 276–321`: no request/argument bounds before the parser allocates. Enforce limits before parsing or use a bounded server; route-level validation alone is too late. Test heap stability, no resets. |
| F11 | Open | `mappage.h:103–124`: an error stops the watch without clearing the periodic refresh; stale fixes can be resubmitted. Clear timer, cached fix and wake lock; reject stale samples on board. |

## Medium findings

| ID | Pocket status | Local evidence / treatment |
| --- | --- | --- |
| N01 | Open | `mesh.cpp:273–279, 420–458`: no authentication of message, location or acknowledgement. Plan optional authenticated groups, with explicit protocol compatibility and provisioning. |
| N02 | Open | `mesh.cpp:371–379, 420–458`: forwarded packets do not validate the incoming hop budget. Enforce protocol limits. |
| F51 | Open | `web.cpp:346–351, 412–415`: a short non-empty password silently selects an open hotspot. Fail closed and show the actual hotspot status. |
| N11 | Verify | `web.cpp:271–285`: three TLS sockets, LRU purge, no free-heap admission check. Measure internal heap on both devices under concurrent portal/map/chat load. |
| F18 | Open / verify runtime impact | `web.cpp:319–326, 379–396`: shutdown waits 1 s before stopping the server regardless of worker exit. Use acknowledged task lifecycle and bounded I/O. |
| F26 | Deferred | `gps.cpp:129–134` copies stale module motion fields during phone fallback; both current GPS RX pins are -1. Fix before enabling UART GPS. |
| F14 | Open | `gps.cpp:14–28`: accuracy stored but not returned with fix; report uncertainty, avoid treating coarse fixes as precise. |
| F09 | Partial | `main.cpp:2584, 2613` exports/restores nicknames; `mesh.cpp:184–185, 448–452` now accepts same-name messages using packet identity; `mesh.cpp:135–166` still identifies peers/ACKs by display name. Keep stable node identity separate from nickname and portable settings. |
| F10 | Deferred | `main.cpp:2253–2273, 2586–2592`: capacitive panels do not rely on resistive calibration. Legacy import still lacks board identity. |
| F23 | Open | `mesh.cpp:326–346`, `main.cpp:2675–2679, 2806–2816`: failed sends are ignored by UI. Queue or retain text for retry and display truthful send state. |
| F28 | Open | `main.cpp:1404–1429`: loading stops at screen capacity; rewrite can lose extra saved points (including when switching screen sizes). Decouple storage count from pagination. |
| F24 | Open | `main.cpp:1465–1468`: silent track storage cap. Make logging limits visible, with a documented rotation/stop policy. |
| F25 | Open | `gps.cpp:14–28, 45–51, 143–144`: phone-only profiles receive no UTC or motion fields. Carry available timestamp/course/speed and label unavailable values. |
| F04 | Open | `main.cpp:2095–2114`: fixed calculation interval regardless of new fixes; use actual elapsed time between distinct samples. |
| F05 | Open | `main.cpp:1885–1925`: on 240x320 the readout's time line overlaps the first GPS hub button by geometry. Allocate nonoverlapping areas. |
| F33 | Deferred | `main.cpp:1862–1876, 2065–2071, 2194–2205`: local-day-only sunset search can miss the next event; clock unavailable on current phone-only profiles. Fix before enabling clock/alarm. |
| F27 | Open (larger custom documents) | `doc.h:14–19`: signed 16-bit y; widen coordinates and test long layouts. |
| F15 | Deferred | `main.cpp:2253–2273, 2300–2355`: resistive calibration timeout not used by capacitive boards. |
| F16 | Open / localization deferred | `mesh.cpp:209–212`, `web.cpp:149–159`: non-ASCII messaging is replaced with question marks. Thai builds not currently offered, but other Unicode input also affected. |
| F22 | Partial / verify | `main.cpp:3175–3185` consumes change counter while asleep; existing peer-count refresh resets its sentinel when asleep and redraws after wake, which should also refresh messages. Make wake redraw explicit and test. |

## Low findings

| ID | Pocket status | Local evidence / treatment |
| --- | --- | --- |
| N04 | Open / defense in depth | `web.cpp:374–376`: framework static handlers have no app-level canonical-path allowlist. No traversal outside permitted folders established. |
| N05 | Open | `mesh.cpp:162–180, 441–445`: empty-name hello can occupy a full table entry. |
| N07 | Open | `main.cpp:3186–3194`: incoming messages wake display and reset idle timer. Make notification wake optional/bounded. |
| F52 | Open / documented | `httpscert.h`: shared self-signed certificate/private key remains public by design. Not device identity assurance; per-device certificates/pairing if required. |
| N06 | Deferred | `gps.cpp:89–95`: UART date/time parser lacks full digit validation; UART GPS disabled in current profiles. |
| N08 | Open | `main.cpp:1360–1364`, `mappage.h:44`: Web Mercator latitude not clamped. |
| N09 | Open | `main.cpp:1423–1430`: old waypoint file removed before new write. Use recoverable replacement and check writes. |
| N10 | Verify | `web.cpp:280`: TLS task stack margin unmeasured under chat snapshots; instrument high-water marks. |
| F03 | Deferred | `main.cpp:2505–2509, 3086–3089`: night dim not restored by these paths, but both profiles disable LDR. |
| F06 | Open | `main.cpp:1791–1797, 1989–2026`: small-screen north label uses full-width text padding near waypoint name. |
| F08 | Open | `main.cpp:1123–1131`: two-line cap without truncation notice on small screen. |
| F12 | Open | `mappage.h:48–66`: concurrent tile count resets on redraw while previous fetches/retries can still run. |
| F13 | Open | `mappage.h:72–87`: pinch gesture and subsequent release reuse old pan origin. |
| F40 | Open | `mappage.h:117–121`: location update redraws all tiles during drag. |
| F17 | Deferred | Thai triage layout/translation order; English builds only. |
| F43 | Deferred | Thai reader font positioning; English builds only. |
| F44 | Deferred | Thai label assembly; English builds only. |
| F45 | Deferred | Thai small-screen readout clipping; English builds only. |
| F19 | Open | `main.cpp:1704, 1724–1728, 2460, 2773, 2791`: go/delete modes not consistently mutually exclusive or reset. |
| F20 | Open | `main.cpp:1733–1736, 3150–3160`: choosing waypoint does not cancel follow. |
| F21 | Open | `main.cpp:1590–1595, 3150–3160`: first-fix arrival doesn't refresh disabled Me control. |
| F29 | Deferred | `main.cpp:2212–2249`: generic redraw lacks SC_LIGHT branch after alarm. Requires working GPS time/alarm. |
| F30 | Open | `main.cpp:2129–2137`: no-fix readout returns without clearing prior trip values. |
| F31 | Open | `main.cpp:1133`, `meshpage.h:49–75`: ages only refreshed when rows redraw or are inserted. |
| F32 | Open | `main.cpp:2571–2626, 2958–2960`: backup excludes timezone, alarm, GPS sharing. Decide which privacy-sensitive settings should travel. |
| F34 | Open | `gps.cpp:17, 26`: OR-ing sample time with 1 can create a one-tick future stamp. |
| F35 | Open | `main.cpp:2749, 2804, 2889–2893`: pressed style sometimes not redrawn. |
| F36 | Open | `main.cpp:1473–1499, 1542–1555`: overlay lines not fully clipped to content viewport. |
| F37 | Open | `main.cpp:597–601`: compact GPS tile subtitle exceeds tile width by geometry. |
| F38 | Verify | Various inherited small-screen text strings; check actual glyph widths on 2.8-inch and all current page layouts. |
| F39 | Open | `main.cpp:1162–1165, 1183–1203`: up to eight peer rows regardless of screen space. |
| F41 | Open | `main.cpp:3082–3089`: map gesture processed before sleep/wake decision. |
| F42 | Open | `main.cpp:684, 3139–3160`: GPS tile content depends on phone fix, but home is not automatically refreshed for availability change (both boards). |
| F47 | Open | `main.cpp:2483–2494, 2519–2525`: strobe replaces exit hint on first update. |
| F46 | Open / verify power draw | `mesh.cpp:299–312`, `main.cpp:2728–2733`: ESP-NOW deinit does not shut down STA Wi-Fi when hotspot is already off. Preserve coexistence logic. |
| F48 | Open | `main.cpp:188–192`: Stream readStringUntil can wait on a missing final newline. |
| F49 | Open | `doc.cpp:71–105, 149–151`: BOM removal only in Thai branch; English header parse can fail. |
| F50 | Addressed | `mesh.cpp:443–445`: latitude/longitude initialized before parsing a hello. |
| R01 | Open (larger custom documents) | `doc.cpp:136–152`: English input silently limited to 24 KB, while Thai rejects oversized files. Prefer checked chunking or explicit warning. |
| R02 | Open | `main.cpp:2462–2465`: Quick Back goes to Nearby. |
| R03 | Deferred | `main.cpp:104, 2529–2556, 2835`: night palette never enabled and LDR disabled on both profiles. |
| R04 | Open | `web.cpp:257–268`: allocation/read failure can finish successful cacheable empty/partial tile reply. |
| R05 | Deferred | `main.cpp:2065–2071`: stale daylight calculation near sunset; clock not currently available without module. |
| R06 | Deferred | Thai label fitting; English builds only. |
| R07 | Addressed in current profiles | `gps.cpp:143–144` sets sentences to one for valid phone fix; `main.cpp:1034–1038` then selects phone location text. Verify on hardware. |
| R08 | Open | `main.cpp:2571–2575, 2839`: save confirmation ignores failure; also protect against interrupted writes. |
| R09 | Open | `main.cpp:188–192, 233–268`: first-line BOM not stripped for config/catalog. |
| R10 | Verify | `main.cpp:1465–1468`: original first-append implementation unchanged; reported behavior depends on SD library. Test first point and restart on SD_MMC. |

## Recommended implementation order

1. **Pre-release reliability/privacy:** F01, F02, F07, N03, F11; F51, F18, F23, N02, F14, F28, F24, N09, R08. Keep a private location-data namespace distinct from web-served tiles; ensure track logging/sharing are user-controlled. Test power interruption, storage failures, reboots and multiple phones. Never label a failed save or send as successful.
2. **Current hardware UX:** F05/F06/F08/F19–F21/F30/F35–F42/F47/R02 and related wake, stale data, GPS accuracy and mobile map behavior. Test on both display sizes with and without swipe enabled; use native fixtures where possible.
3. **Communications/privacy protocol:** N01, remaining F09, N05, N07 and F52; preserve known working bidirectional ESP-NOW behavior. Use stable node IDs and authenticated messages as a separate versioned protocol change, not a wholesale upstream merge.
4. **Resource and content hardening:** N11/N10/R04/N04/R10, F27/R01/F48/F49/R09. Measure TLS internal heap and stack on hardware, test malformed/oversized input and long documents.
5. **Future GPS/locale profiles:** enable UART GPS only after F26/N06 and time/course/fix handling tests; address clock, sunset, alarm and night-mode issues when relevant; add localization checks before enabling Thai/Unicode firmware.

## Verification performed

- Compared issue #41 and the current local firmware, including the pinned Arduino WebServer implementation.
- Ran four existing native C++ checks: battery, Hosyond 3.5 board profile, mesh packet identity, swipe. All pass; only mesh packet identity directly covers an item here.
- Examined the local document pack; largest current Markdown/text file is 8,997 bytes, well below the 24 KiB English load cap. This does not rule out long-line-layout overflow on custom content.
- No exploit requests, physical device tests, firmware edits or upstream changes performed. Neither remote refactor branch nor reported fixes were merged. Retest both PlatformIO environments after each fix group.
