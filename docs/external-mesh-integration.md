# PrepperCache Pocket — Meshtastic and MeshCore integration plan

**Author:** Aaron Morris / A2ThreeD · **Planning checkpoint:** December 30, 2026  
**Status:** Proposed; no external mesh client implemented or tested yet.  
**Scope:** Modular touchscreen firmware (`pocket-next-28`, `pocket-next-35`), not the older prototype targets or the X4 Pocket Reader.

## 1. Objective and product direction

Make Pocket a standalone, offline handheld messaging client for an external Meshtastic **or** MeshCore radio via Bluetooth Low Energy (BLE). The radio handles LoRa modulation, network routing, radio identity, channel configuration and network cryptography. Pocket handles the display, message composition, contact/channel selection, conversations and optional local message storage. No smartphone, internet service or PrepperCache hub is required during normal messaging after the radio has been provisioned.

This fits the interchangeable back-plate strategy: a removable, independently powered radio can be carried separately or attached to a future snap-on mount. An AA or Li-ion Pocket with or without its own GPS can still use the same external radio. No electrical connection to the Pocket board, onboard LoRa transceiver or additional firmware UART is required for the BLE design.

```mermaid
flowchart LR
    P["Pocket: touchscreen, keyboard, chat"] <-->|"BLE GATT, short range"| R["External LoRa radio: own power, antenna, firmware"]
    R <-->|"LoRa, matching protocol and network"| N["Remote radio(s)"]
    K["Optional BLE keyboard"] -->|"BLE HID"| P
    P <-->|"ESP-NOW (separate network)"| Q["Nearby Pocket"]
```

Meshtastic and MeshCore use different over-the-air protocols. A radio running one cannot be assumed to communicate with radios running the other, even at the same frequency. Pocket's integration is a choice of client backend, **not a bridge or network repeater**.

### Recommended first release

- One active external radio at a time; remember one trusted radio per ecosystem.
- Keep existing Pocket-to-Pocket ESP-NOW independent and functional.
- One shared Mesh entry point and common composition controls; explicitly label the selected network and destination.
- Discover, pair, connect, reconnect, disconnect and forget a radio.
- List configured channels and known contacts; send and receive ordinary text in a channel or to an individual contact.
- Reuse all current quick messages, touch keyboard and (after coexistence validation) Bluetooth keyboard.
- Show unread messages, connection/sync state, errors and protocol-appropriate send/receipt status.
- Receive while the user reads books or maps and while the LCD is blanked if the BLE session is maintained.
- Manually share a fresh Pocket GPS fix as text; no GPS required for messaging.

Prefer MeshCore as the first complete protocol adapter because its companion API is compact and the main upstream project is MIT-licensed. Run a Meshtastic connection/codec feasibility spike early in parallel in the schedule, before committing to a dependency approach. If the builder's RAK4631 is already running a working Meshtastic build, use it for the first BLE transport smoke test instead. The recommended implementation order is not a requirement to abandon either ecosystem.

### Out of initial scope

Automatic forwarding between networks, two simultaneous external radios, radio provisioning or firmware flashing, radio configuration changes, channel-key editing, automatic GPS beaconing, file and voice transfers, room-server management, remote telemetry/control, background phone portal messaging, cloud/MQTT integration and USB transport. These are optional follow-on work; do not advertise them as supported. Start with radios configured using their normal official clients, including a valid local region and suitable antenna. Disconnect the setup client before attempting Pocket pairing.

## 2. Current firmware and integration points

The existing modular firmware already supplies important building blocks:

| Existing component (under `firmware/pocket/src/modular/`) | Current role | Required change |
| --- | --- | --- |
| `services/BleKeyboard.h` | Bluedroid initialization, GAP callback, HID GATT callback, scanning, bonding, event queues, reconnect and sleep hold | Move shared controller, scanner, callback dispatch and security ownership into a BLE host; retain keyboard-specific HID reports and input |
| `services/Mesh.h`, `MeshState.h`, `MeshPreferences.h` | ESP-NOW discovery, 84-byte frames, relay, receipts, 16-entry RAM history and saved settings | Retain wire format and relay behavior; adapt native messages to common presentation without changing peer compatibility |
| `core/Application.h` | Polls services; controls navigation, redraw, radio status and power policy | Poll common messaging and BLE host independent of current screen; feed unread and availability to UI |
| `core/MeshEditor.h`, `QuickMessages.h`, `KeyboardInput.h` | ASCII text composition (63-byte native limit), 16 presets and keyboard interaction | Parameterize per-destination byte limit; reuse input and presets, with explicit destination confirmation |
| `core/Navigation.h`, `ui/Display.h`, `ui/Layout.h` | Existing six-icon dock, Mesh chat, Nearby and Radio pages | Network selector, destination list, connection/setup panel, conversation labels and delivery status |
| `services/Gps.h`, `GpsPreferences.h` | Optional UART GPS and installed/enabled settings | Keep independent; offer manual location sharing only with fresh fix and consent |
| `core/PowerSettings.h`, `hardware/Board.*` | Max battery/Balanced/Performance profiles, LCD timeout and MCU sleep | Shared BLE sleep holds, explicit offline policy, and measured profile behavior |

Both touchscreen targets use Arduino-ESP32 2.0.17 (PlatformIO Espressif32 6.9.0), ESP32-S3 and PSRAM. The existing BLE HID keyboard already exercises the BLE central role. This does **not** prove the stack can reliably sustain simultaneous keyboard and external-radio sessions on these builds: validate it before claiming coexistence.

The keyboard currently registers the only GAP and GATT client callbacks and shuts down the controller when disabled. A second independent BLE library/stack or a second callback registration would risk replacing those callbacks and disconnecting the keyboard. Resolve this first, rather than bolting a second BLE client onto the UI.

## 3. Proposed modular architecture

```mermaid
flowchart TD
    UI["Mesh UI: inbox, contacts, channels, compose"] --> MSG["Messaging service + bounded history/outbox"]
    MSG --> ESP["ESP-NOW adapter (existing Mesh)"]
    MSG --> MT["Meshtastic adapter"]
    MSG --> MC["MeshCore adapter"]
    MT --> B["Shared BLE host / GATT dispatcher"]
    MC --> B
    HID["BLE HID keyboard"] --> B
    B --> EXT["External radio (one selected)"]
    MSG --> SD["Optional local SD history"]
    PWR["Power policy"] --> B
    PWR --> ESP
```

Suggested new service files (names tentative, use project MIT headers for original code):

- `services/BleHost.h/.cpp`: own controller/host lifecycle, GAP scheduling, device registry, security events, GATT client dispatch, negotiated MTU and connection sessions.
- `services/ExternalRadio.h`: common asynchronous backend contract: discover/select/connect/stop, poll events, capabilities, channels/contacts, text submit and link status.
- `services/meshtastic/`: BLE mailbox client, bounded protobuf codec and translation to normalized events.
- `services/meshcore/`: BLE framed command queue, version-aware binary codec and translation to normalized events.
- `services/Messaging.h`, `MessageStore.h`: network-qualified conversations, bounded outbox/history, status correlation, unread tracking and optional persistence.

Keep protocol parsing testable without Arduino or BLE hardware. The application owns state and rendering; BLE callbacks only copy validated-size data into bounded queues and signal work. Drain queues in time-sliced polling, not blocking waits or SD writes in callbacks. Track connection generation and reject late responses from old sessions. Preserve separate HID events and prioritize keyboard responsiveness.

### Shared BLE host and lifecycle

1. Initialize one controller and Bluedroid instance on demand. Centralize GAP/GATT callbacks; route by GATT application interface, connection ID, address and pending pairing target. Validate how the bundled ESP-IDF HID host registers its applications and how its GATT handler must be forwarded; use a compatible dispatcher rather than assume callback fan-out is safe.
2. Serialize scans and pairing; allow an already connected keyboard to remain active if hardware tests pass. Identify expected services, not just advertising names. For MeshCore, the UART service is generic; verify a valid companion handshake before declaring it a radio.
3. Implement per-peer pairing UI (radio may require entering a PIN or confirming a passkey; existing keyboard uses a displayed passkey). Do not globally weaken keyboard security to support a particular radio.
4. Own independent enable/connection preferences for keyboard and external radio. Migrate saved `bleKeys`, `blePaired`, `bleHide` without losing bonds. Turning either client off must not shut down the other. One Bluetooth master Off action disconnects both and releases the stack; keep the status icon aligned with actual BLE activity.
5. Confirm simultaneous keyboard plus radio under the installed framework. If this fails, ship initial radio support with a clearly signaled mutually exclusive mode and touch keyboard fallback, rather than breaking the existing HID path. Expand to both connected only after a regression pass.
6. Explicit reconnect with bounded exponential backoff (initial proposal 2–60 seconds, no continuous scanning); let users cancel and forget each device individually. Support rescanning rotating/private addresses; never silently trust an identical advertised name or switch radio identities.

State flow: Off → Idle → Scanning → Connecting → Pairing (if needed) → Discovering → Syncing → Ready. Any failure enters a specific error/backoff state. No sends until ready; after a disconnect, resynchronize before enabling sends. A user disconnect or disable must cancel retries. Do not assume that a bond or BLE connection implies LoRa connectivity.

## 4. Protocol adapters

The following is a design reference, not a pinned implementation contract. Verify exact layouts, maximum lengths, response variants, security policies and ACK semantics against chosen radio firmware revisions and a reference client. Upstream links are collected in §10.

### Meshtastic

Uses a BLE mailbox carrying protobuf envelopes ([M1], [M2]).

| GATT item | UUID | Use |
| --- | --- | --- |
| Mesh service | `6ba1b218-15a8-461f-9fa8-5dcae273eafd` | Identify compatible service |
| ToRadio | `f75c76d2-129e-4dad-a1dd-7866124401e7` | Write serialized request |
| FromRadio | `2c55e69e-4993-11ed-b878-0242ac120002` | Read queued response |
| FromNum | `ed9da18c-a800-4f66-a670-aa7547e34453` | Receive queue-change notification |

- Connect and authenticate; request ATT MTU 512, check effective MTU and supported read/write behavior. Subscribe to queue notifications and handle races with initial draining.
- Request configuration with a fresh `ToRadio.want_config_id`; consume `FromRadio` records in bounded batches until a matching `config_complete_id` and drain remaining queued data. Do not assume fixed ordering of records. Cache self identity, node numbers/display names and configured channels; discard key bytes instead of persisting them.
- On a queue notification, read the mailbox until empty. Include recovery polling if a notification is missed, with a finite time/work budget and explicit overflow indication.
- Transmit a `ToRadio` envelope carrying a `MeshPacket` with decoded `Data` and the `TEXT_MESSAGE_APP` port, chosen channel, node number or broadcast destination and locally generated noncolliding packet ID. Request ACK only where appropriate; use the radio's normal routing and encryption. Correlate queue status/routing responses with the original packet ID. Ignore unsupported ports as message content (diagnostics counts only).
- Deduplicate inbound packets by local radio identity, origin and packet ID (and scope where needed), not BLE address or display name. Do not treat the local echo as another received message.
- Validate radio-side text payload limits and overhead from the pinned protocol. Do not introduce serial magic-byte framing on GATT or blindly split protobuf values into writes; test MTU/read-long/write support, or fail with an actionable compatibility message. A small initial ASCII compose limit is acceptable while interoperability is established.

### MeshCore

Use the BLE **Companion Radio** firmware, not a repeater-only or room-server image. The upstream companion guide describes v1.12.0+ and notes that the documentation is still evolving ([C1], [C2]).

| GATT item | UUID | Use |
| --- | --- | --- |
| UART service | `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | Candidate service |
| RX | `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` | Pocket writes command |
| TX | `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` | Pocket receives notification |

- Negotiate MTU (request 512, measure actual); subscribe to TX before sending app-start and device-query commands. Validate companion response and supported version. Only set the radio clock if Pocket has a reliable time source and the user approves; normally leave the configured radio clock intact.
- Fetch and paginate contact records and channel slots. Respect firmware-reported limits and distinguish direct-message-capable contacts from repeaters/sensors/rooms. Use the full public key as stored identity, the protocol's required key/prefix representation on the wire, and detect ambiguous prefixes rather than sending to the wrong contact.
- Use the companion radio's contact-text and channel-text commands. Serialize one outstanding command, with response matching, bounded timeout and async push handling. Encode documented little-endian fields and byte-length-bounded text.
- On startup, reconnect and message-waiting events, fetch pending messages until no-more-messages response; decode channel and contact messages and supported version-specific variants. Avoid clearing queues prematurely and surface overflow/replay limitations.
- Correlate the send result and expected acknowledgement tag with the relevant direct message only where the firmware exposes reliable matching. Channel sends are not proof any recipient read or even received the message.
- Treat each GATT value as a companion frame under the selected firmware contract. Do not apply serial framing or arbitrary segmentation. Validate response length before indexing, verify timestamp behavior when Pocket lacks RTC time, and use bounded replay detection where a stable message identifier is unavailable. Never discard a new message solely because its text matches a previous one.

### Dependency and licensing decision gate

Original Pocket code is currently MIT (see [LICENSE](../LICENSE) and [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md)). MeshCore's main repository identifies its license as MIT; review any specific reused source and dependencies rather than assuming every client has the same terms. The Meshtastic protobuf definitions repository identifies GPL-3.0 terms. A generated codec is not automatically exempt from the schema's license simply because the protobuf runtime has different terms.

Before incorporating code, review the exact pinned schema, generated files, runtime (e.g. nanopb), and all client dependencies for commercial redistribution compatibility. Evaluate an independently authored minimal interoperable codec using documented wire behavior and original tests instead of copying protected source; confirm applicable rights/terms before distributing. Alternatively obtain appropriate permission or explicitly review the distribution implications of a GPL-compatible build. Do not silently change Pocket's license or import GPL source into the MIT firmware. Running separately flashed radio firmware over BLE is a different architectural boundary from embedding third-party client code. This is a technical planning flag, not a legal determination.

Record source revision, license, generated artifacts, build flags, notices and compatibility fixtures. Preserve upstream notices and use the SPDX identifier that actually applies to each file.

## 5. Messaging user experience

Keep the six existing dock buttons. Mesh remains the entry point. Suggested flow:

```text
Mesh
  Network: Pocket | Meshtastic | MeshCore
  Status: Connected to RAK4631 / Syncing / Radio offline
  Conversations
    Channels
    Direct messages / contacts (external networks)
    Nearby (Pocket network)
  Chat
    Message bubbles + network / destination + delivery indicator
    Quick messages | Type | Share location
  Settings
    Native ESP-NOW | External radio type | Scan / Connect
    Saved radio / firmware / Disconnect / Forget / reconnect policy
```

- Show network and destination above compose and in the quick-send confirmation. Switch networks without mixing contacts, histories, unread counts or drafts. In particular, never silently fall back to a public channel if a private destination disappears.
- Keep network selector, connection status and unread marker compact on 240×320; test 320×480 too. Avoid adding more bottom dock icons. Distinguish Bluetooth powered (existing icon), external link ready and native mesh enabled; show exact radio state in Mesh and radio details. Green must not imply delivery.
- Reuse current presets, keyboard editor, Back/Home, and existing resend confirmation. Start with up to 63 ASCII bytes for outgoing messages on all backends; validate smaller protocol/transport limits as necessary. Extend composition later with byte counters and UTF-8-safe limits. For incoming UTF-8, retain bounded original bytes and render unsupported glyphs safely; never execute or interpret text as markup.
- Show newly received messages while reading without forcing the user out of their current screen. Use unread badge and optional notification; no assumption audio is powered on AA boards.
- GPS sharing is manual only. Display fix age and selected destination; disable when GPS absent, invalid or stale. Sending radio coordinates or importing node positions onto the map is a future extension.
- Preserve drafts on rejected sends/disconnect and warn before changing destination when text is already entered. Allow user to explicitly retry; never automatically resend an ambiguous transmission across reconnects.

### Common message and delivery model

| Record | Proposed fields |
| --- | --- |
| Session | Backend type, authenticated radio identity, generation, firmware/version, capabilities, BLE RSSI (not LoRa RSSI), MTU, sync/link status |
| Conversation | Backend + local radio identity + destination type (native/channel/direct) + stable destination ID; label is display-only |
| Contact/channel | Stable node number or public key, or channel identifier/index scoped to radio and config snapshot; label, type, optional last-seen and received RF metadata |
| Message | Local ID, backend, conversation key, origin, protocol ID/ACK token if available, bounded UTF-8 body, direction, time/value/source/validity, status |
| Outbox | Explicit selected destination, body, local ID, submission state, attempt/correlation metadata; bounded queue; no replay on reboot |

Status vocabulary: **Draft → Sending → Accepted by radio → Network acknowledged (when supported)**, or **Failed / Delivery unknown**. Local GATT write success is not radio acceptance; radio acceptance is not RF delivery; network acknowledgement is not a human read receipt. For group or broadcast traffic, show accepted/awaiting status only when supported, with no false guarantee. Preserve result details for diagnostics.

If the radio disconnects while submission is unresolved, transition to Delivery unknown and retain draft/history for user-confirmed retry. An accepted message must not be sent again automatically. Handle late correlated acknowledgements without duplicating entries.

## 6. Storage, security and resilience

Start with bounded RAM storage. Suggested initial external messaging caps: 64 cached messages, 64 contacts (paged/evicted as needed), 8 queued sends, 512-byte raw BLE frame slots (subject to verified protocol sizes), and a 32-event queue. Treat these as profiling targets, not upstream limits; every allocation must be bounded, including total UTF-8 data and queue overhead. Stream larger node/contact sync without blocking map/reader work. Keep internal BLE/DMA buffers in usable internal memory; use PSRAM for larger application caches if appropriate.

After the RAM-only path is stable, add optional, explicitly enabled SD history under `/messages/` using a versioned, length-checked record format and network/radio partitions. Limit disk usage (initial proposal 1 MiB per backend), rotate old logs, recover partial last records after power loss, and keep a volatile mode when no card is mounted. Flush asynchronously; show storage errors without breaking send/receive. Provide Clear history and export/backup behavior separately from reference-pack updates. Avoid retaining radio configuration secrets, PINs, full config dumps or raw key bytes in debug logs, SD storage, or NVS. A removable card is not encrypted; warn before storing private messages. Do not expose message history via the existing HTTP portal.

Require explicit device selection and the radio's supported authenticated/encrypted BLE pairing where available; warn or reject insecure pairing according to a documented policy. Store bonds in the platform bond store, not on SD. Keep identifiers distinct for BLE pairing vs network identity. Forgetting removes the matching saved radio and bond, without affecting keyboard or other ecosystem settings. A radio may allow only one connected client; explain how to disconnect Pocket before using a phone to configure it.

Neither ecosystem's public/default channels should be assumed private; direct-message and channel security depends on radio configuration, firmware and peer support. Pocket should not invent its own encryption layer or claim verified end-to-end protection merely because BLE is encrypted. Validate incoming data lengths, opcodes, wire types, nesting, UTF-8, identity and queue limits; ignore unknown optional protocol fields safely. No forwarding, admin commands or firmware update access from messages.

## 7. Power and offline behavior

The external radio owns its LoRa RX/TX and battery budget independently. Pocket pays for BLE connection, scans, screen and application processing. Keep external radio support off by default (especially AA); no external radio present must have no effect on offline reading or native messaging.

| Mode | Proposed Pocket behavior |
| --- | --- |
| Connected / continuous reception | Keep BLE session alive across screen navigation and LCD blanking; block explicit MCU deep sleep and currently incompatible light sleep, consistent with the existing BLE HID sleep hold |
| Disconnect to save power | Stop radio BLE session, cancel reconnect and release BLE host if keyboard is also off; normal sleep policy may resume; warn that messages will not reach Pocket while disconnected |
| Future periodic check-in | Optional scheduled wake/connect/drain/disconnect, only after assessing bounded radio-side queues and actual power costs; not a continuous listener or guaranteed backlog |

Offer a clear keep-connected setting independent of Max battery/Balanced/Performance. All three profiles honor an explicitly enabled live link; user must be able to disconnect for AA sleep. Do not quietly enable always-on radios or change the user's saved power profile. Existing BLE keyboard can independently block sleep. The external node may continue listening with Pocket off and may expose buffered messages when Pocket reconnects, but storage duration, queue capacity, concurrent clients and replay depend on firmware. Never promise that all messages will be retained. No unsolicited screen wake for routine messages in the initial release; display unread status on wake.

Measure loaded AA voltage, current and runtime with BLE off, scan, link idle, send/receive burst, LCD blanked, disconnected and deep sleep. Record independent radio draw as well. Repeat with keyboard, Wi-Fi hotspot and ESP-NOW combinations, GPS, map usage and both screens. Compare against [existing measurements](power/index.html) and measure internal free heap, minimum free heap, largest block, task stacks, queue overflow and boot/build size. Set resource and current go/no-go budgets using the baseline instead of promising a runtime improvement.

## 8. Phased implementation and acceptance

Estimates are engineering planning ranges for a single developer with hardware access, not commitments. Time excludes procurement and unresolved licensing review.

| Phase | Work | Exit gate | Estimate |
| --- | --- | --- | --- |
| 0 — feasibility | Record exact radio models, firmware versions, region and radio app connection behavior. Test official clients with two radios per ecosystem. Capture synthetic/reference protocol fixtures. Resolve codec/license plan. | Both reference setups transmit and receive; BLE services and protocol versions verified; architecture/license decision recorded | 0.5–1 day |
| 1 — BLE foundation | Extract shared host, dispatch HID/GATT and add radio scan, pairing, reconnect, MTU and diagnostics. | Both Pocket targets build; keyboard pairing, typing, reconnect and power unchanged; radio connection identified; simultaneous HID feasibility measured | 1–2 days |
| 2 — MeshCore vertical slice | Command codec, handshake, channels/contacts, send, message drain, normalized events and ACK handling; minimal common chat UI. | Bidirectional channel and direct messages with reference client and two radios; disconnect/reconnect and errors pass | 1–2 days |
| 3 — Meshtastic vertical slice | Approved protobuf implementation, config download, mailbox, node/contact and channel cache, send/read/routing status. | Same end-to-end scenario; config nonce, queue draining, unsupported fields and fixtures validated | 2–3 days |
| 4 — UX and power | Unified network switch, drafts, quick messages, GPS text, unread/status, persistence option, settings and sleep policy. | No accidental cross-network sends; no regression in native mesh, keyboard, GPS/maps or reading; clear disconnected states and measured power | 2–3 days |
| 5 — reliability and release | Expanded parser tests, repeated disconnects, overload, storage failure, coexistence and both-board field testing; support matrix and notices. | All essential acceptance checks pass and exact combinations documented; no unsupported capability claims | 2–3 days |

Total indicative effort: **8.5–14 engineering days** for both adapters, shared BLE host, integration and validation. A first one-radio text demonstration can arrive much earlier. If simultaneous BLE connections demand a framework change or the codec/license decision is unresolved, leave the dependent milestone blocked and revise the estimate; avoid a broad toolchain upgrade merely to add the first radio. Continue the existing roadmap's library and topo work independently.

### Bench acceptance matrix (each external ecosystem, both Pocket boards)

- [ ] Confirm baseline native ESP-NOW, keyboard, maps, GPS optional/no GPS and reading before changes.
- [ ] Discover correct radio in mixed advertising environment; reject generic UART peripheral/wrong firmware; handle incorrect PIN, cancellation and saved-device changes.
- [ ] Same-channel text both directions between Pocket-attached radio and a different network radio using a known-good client. Repeat by individual contact; test empty, maximum-size, over-limit, unsupported UTF-8 and preset text.
- [ ] Verify receiver identity, conversation segregation, duplicate suppression, group vs direct status, real ACK when available, no false delivery on unreachable peer, explicit retry only.
- [ ] Receive while reading, viewing map, navigating menus and LCD blanked; unread updates without losing existing scroll or draft.
- [ ] Turn radio off during handshake, idle, queue drain and send; retry after radio restart, lost BLE coverage, Pocket reboot and another client taking connection. Exercise repeated reconnect cycles and late stale events.
- [ ] Send burst/large contact list, invalid packet lengths, unknown commands/protobuf fields, timeouts, full queues and mismatched firmware versions; remain responsive and report limits.
- [ ] With absent/full/removed SD card, continue live text messaging; when history enabled, verify restart, partial record recovery, rotation and explicit clear without touching reference packs.
- [ ] Verify paired keyboard during external send/receive and scan; test both radio-off and keyboard-off transitions. If concurrency unsupported, verify clear fallback and touch input.
- [ ] Native ESP-NOW and hotspot coexistence with BLE, both on/off orders; run simultaneous map tile loading, GPS and external receive. Native receivers never see LoRa traffic unless users send separately.
- [ ] Verify master Bluetooth Off, per-client Off, AA sleep recovery, fresh GPS confirmation and no-GPS unit behavior; record power/heap and long-duration responsiveness for each profile.
- [ ] Verify operations fully offline after radio provisioning (no internet/Wi-Fi network), with separately powered radios and Pocket.

For repeatability, record Pocket environment/build commit, radio firmware/version/board and configuration (without secrets), peer app/version, power source, negotiated MTU, RSSI type, exact operation, result and observed failure. Use the RAK4631 already in the project as a candidate; a second compatible radio is needed for actual end-to-end LoRa testing. Verify RAK hardware/firmware combinations in the official flashers instead of assuming a UF2 flash succeeded or BLE is enabled.

### Automated test plan

Use the existing native C++ tests in `firmware/pocket/tests/` for codec fixtures, length bounds, state machine transitions, session event filtering, duplicate/ACK correlation, routing to the selected backend, draft retention, preference migration, history recovery and sleep holds with fake BLE transport/time/store. Add negative tests for malformed frames, truncated protobufs, max-size inputs and unknown versions. Test all four existing PlatformIO environments for build isolation; feature development and hardware qualification are on the two modular targets:

```sh
cd firmware/pocket
pio run -e pocket-next-28 -e pocket-next-35
```

Freeze dependency versions and include checks in CI before release. Use offline golden frames with invented identities and payloads, not private captures. Do not mark roadmap items hardware-verified from native or build-only checks.

## 9. Decision log and next actions

| Decision | Recommendation | Status |
| --- | --- | --- |
| Hardware | External, independently powered BLE companion radio; optional snap mount | Proposed |
| Backend active at once | One external radio, selected at Mesh settings; native ESP-NOW separate | Proposed |
| Order | BLE shared foundation; MeshCore vertical slice first unless Meshtastic hardware is ready sooner | Proposed |
| Messaging UI | Reuse Mesh dock, compose and quick messages with clearly qualified conversations | Proposed |
| Security and licensing | Pin and review every dependency; no silent GPL import or insecure pairing | Required gate |
| Power | BLE off by default; explicit continuous monitoring vs disconnect; preserve AA sleep | Proposed |
| Storage | RAM first; opt-in bounded SD history later | Proposed |

Next implementation task: capture the working RAK4631 firmware and BLE behavior, select two test radios for each ecosystem, and introduce a shared BLE lifecycle abstraction with a keyboard regression test before adding either protocol codec. The [roadmap](product-roadmap.md#mesh-communications) tracks this as future work rather than an implemented feature.

## 10. Technical references

Reviewed December 30, 2026. These upstream pages are living documents, not pinned compatibility guarantees. Before coding, record the exact source commits, chosen firmware releases and independently verified fixtures.

- [M1] [Meshtastic Client API — BLE mailbox and transport](https://meshtastic.org/docs/development/device/client-api/)
- [M2] [Meshtastic protobuf definitions](https://github.com/meshtastic/protobufs), [mesh.proto](https://github.com/meshtastic/protobufs/blob/master/meshtastic/mesh.proto) and [repository license](https://github.com/meshtastic/protobufs/blob/master/LICENSE)
- [C1] [MeshCore companion protocol](https://github.com/meshcore-dev/MeshCore/blob/main/docs/companion_protocol.md)
- [C2] [MeshCore source, firmware roles and license](https://github.com/meshcore-dev/MeshCore)
- [C3] [MeshCore Python reference client](https://github.com/meshcore-dev/meshcore_py) (bench tooling candidate, not approved embedded dependency)
- [B1] [ESP-IDF GATT client reference, v4.4 ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32s3/api-reference/bluetooth/esp_gattc.html)
- [P1] [Pocket architecture](architecture.md), [firmware guide](pocket-firmware.md), [roadmap](product-roadmap.md) and [third-party notices](../THIRD_PARTY_NOTICES.md).
