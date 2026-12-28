# Product roadmap and backlog

This is a planning backlog, not a list of completed features or a release schedule. Track work in GitHub Issues when the Pocket repository is available. Keep issue scope small enough for a testable outcome and link related work across repositories.

## Current baseline

- Reader: CrossPoint-based X4 Classic pilot, category navigation, search, maps and an SD-card pilot. See [firmware](custom-firmware.md) for build and device verification details.
- Tools: desktop SD setup, map exporter and Reader pack builders. Formats and workflows are Reader-specific today.
- Pocket color: the 2.8-inch board and related firmware have been explored separately; their source, hardware profile and licensing have not yet been integrated or inventoried here.
- GitHub: a public Pocket repository has been created; issue forms are ready. The initial source upload and remote issues are pending.

## Near-term priorities

| Priority | Enhancement or investigation | Outcome / acceptance |
| --- | --- | --- |
| 1 | Inventory color firmware and hardware | Identify source, board revisions, display/touch/SD/battery/audio pins, build and license; record what has been tested. |
| 1 | Establish PlatformIO builds | Preserve Reader's staged CrossPoint build; import or create a reproducible color board environment after inventory. Document toolchain, dependencies and board-specific build/upload steps. |
| 1 | Audit Crisis Codex and other candidate content | Record per-item source, rights, provenance, review status and format. No content is claimed vetted or copied without review. |
| 1 | Establish shared topic catalog and pack prototype | Define versioned IDs, metadata and source records; test one small reference on Reader and color, with device-specific output where appropriate. |
| 1 | Preserve and validate Reader pilot | Confirm its existing firmware build and SD tooling; run the remaining physical checks in [Reader roadmap](reader-guide.md). |
| 2 | Color home and offline reading | Basic category portal, settings, local storage, browsing, search and useful missing-card behavior; prove on the first board. |
| 2 | Reader and hub alignment | Agree on categories and shared pack contract with the main project; retain CrossPoint reading and Kiwix as a complementary hub library. |
| 2 | Text notes and emergency information | Add readable, exportable personal notes and explicitly public emergency information without placing them in replaceable content packs. |
| 2 | Reader and LCD map support | Preserve existing Reader street/topo viewer; evaluate color maps and shared export workflows on real hardware. |
| 3 | Local Wi-Fi portal | User-controlled hotspot, browser-based reading and access policy; measure battery and handle offline use. |
| 3 | Basic utilities | Screen flashlight and SOS on suitable LCD devices, device naming, settings and accurate battery reporting where supported. |
| 3 | Manual hub updates | User-initiated pack and map transfer with compatibility, integrity, capacity and recovery checks; preserve personal data. |

## Future investigations

| Topic | Scope to evaluate |
| --- | --- |
| GPS and navigation | GPS fix, coordinates, map position, named waypoints and distance/direction; investigate routing separately. |
| Repeater directory | Region-based amateur radio and GMRS entries, source terms, freshness, offline search and optional distance sorting. |
| Nearby messaging | Device and group names, presets, typed messages and delivery feedback; evaluate ESP-NOW range, channel coexistence and any relay behavior. |
| Meshtastic | Companion integration with an existing compatible radio/node rather than rebuilding the radio platform. |
| Voice and audio | Voice memos and playback; separately investigate push-to-talk, supported audio hardware and power/performance. |
| Personal access | Optional passcode, locked-mode information and leave-a-message; encryption, recovery and SD-card protection need separate design. |
| Input and hardware | External Bluetooth keyboard, 3.5-inch and approximately 4-inch displays, additional board profiles and tested battery monitoring. |
| Personal tools | Checklists, contact cards, logs, waypoint association, note/recording export and backup. |

## Tracking conventions

Use one issue per deliverable or investigation and describe the affected edition, dependencies and acceptance criteria. Suggested labels: `type: bug`, `type: enhancement`, `type: research`, `edition: pocket`, `edition: reader`, `area: content`, `area: maps`, `area: hardware`, `area: communications`, and `area: ecosystem`. These are proposed labels; they have not been created on GitHub. Link hub-side issues where a change requires work in both projects. Do not treat a roadmap entry as implemented until code and appropriate device tests are complete.
