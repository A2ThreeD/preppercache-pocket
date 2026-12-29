# PrepperCache Pocket touchscreen firmware

Use the [feature tracker and roadmap](product-roadmap.md) to compare features and record [hardware verification](product-roadmap.md#hardware-verification). This guide covers setup and operation for both Hosyond ESP32-S3 boards. The default prototype adapts the A2ThreeD-modified Crisis Codex project. The modular preview has separate application code. The e-ink Pocket Reader uses a separate CrossPoint build.

## Power usage measurements

These are observed current readings, not guaranteed specifications. Brightness, supply voltage, attached hardware and active features can affect consumption. The supply voltage and measurement point were not recorded for the readings below, so they should not be used directly to calculate battery runtime.

Subsequent tests will use 100% display brightness to maximize draw.

| Model | Conditions | Current |
| --- | --- | --- |
| 3.5″ Hosyond ESP32-S3 | Idle on the home screen; display on at 55% brightness; mesh, Wi-Fi and GPS disabled | 161 mA |
| 3.5″ Hosyond ESP32-S3 | Idle on the home screen; display on at 100% brightness; mesh, Wi-Fi and GPS disabled | 218 mA |
| 3.5″ Hosyond ESP32-S3 | Idle on the home screen; display on at 100% brightness; Wi-Fi enabled; mesh and GPS disabled | 300 mA |
| 3.5″ Hosyond ESP32-S3 | Idle on the home screen; display on at 100% brightness; Wi-Fi and mesh enabled; GPS disabled | 295 mA |
| 3.5″ Hosyond ESP32-S3 | Idle on the home screen; display on at 100% brightness; Wi-Fi, mesh and GPS enabled | 300 mA; peaks at 313 mA |
| 3.5″ Hosyond ESP32-S3 | White flashlight screen at 100% brightness; Wi-Fi, mesh and GPS enabled | Peaks above 300 mA |
| 2.8″ Hosyond ESP32-S3 | Earlier USB-C meter observation, display on during use; brightness and radio settings not recorded | 165–167 mA |
| 2.8″ Hosyond ESP32-S3 | Earlier USB-C meter observation, display blanked; brightness and radio settings not recorded | 125 mA |

The earlier 2.8″ measurements were taken during the soft-power experiment and are not a controlled comparison with the current firmware. Deep sleep readings were below the meter’s useful resolution; soft power and MCU sleep were subsequently removed because of mesh trouble. Repeat the tests on both boards using the current firmware, recorded voltage and measurement point, with identical radio/GPS settings.

GPS disabled in firmware stops serial reception; it does not necessarily remove power from an attached GPS receiver. The receiver's power state during these measurements was not recorded.

## Modular reader preview (0.2.0-dev)

The opt-in targets run a new Pocket application in `firmware/pocket/src/modular`. Build from the repository root with the command for your display.

```sh
pio run -d firmware/pocket -e pocket-next-28
pio run -d firmware/pocket -e pocket-next-35
```

Append `-t upload` to the matching command to flash a connected board. The default prototype targets do **not** include the latest modular waypoint editor or other modular UI changes. If Name / rename is missing after building, upload the matching `pocket-next-*` target and check Info / About for 0.2.0-dev; the version alone cannot distinguish multiple development builds. To return to the prototype, upload the matching `preppercache-pocket-28` or `preppercache-pocket-35` environment. A build without an explicit environment still builds both prototypes.

Use the same SD card with `wiki/` and `library/` at its root. Open a category and article, or tap Books and choose a book and part. Drag vertically to scroll, flick to coast, or swipe left or right to change pages. Check that Back restores the exact scroll position after opening an item. Test the light from the home dock, brightness in Settings and SD reload in Info / About. After two minutes of inactivity the first touch wakes the screen.

**Triage** opens the original Crisis Codex question tree above the SD categories. Each answer leads to another question or a guide. Back retraces the questions. The “I am lost” choice opens *Travel and Staying Found* directly while GPS tools are pending. The category count in About covers SD categories only.

**Illustrations** appear at standalone Markdown image references such as `![Caption](img/example.jpg)`. Keep the baseline JPEGs in `/wiki/img/`. Tap a picture to fit it above the footer. Back returns to the same page and Home goes to the first category page. Missing images keep their captions. Try **First Steps → The Rule of 3s** on the device and in the phone portal.

Text and catalogs are limited to 32 KiB per file. The device supports up to 2,048 layout rows and 64 illustrations per document. Device JPEGs can be up to 1 MiB and 4096 pixels on either side. The phone portal serves referenced JPEGs up to 32 KiB each. The modular map viewer uses separately prepared offline tile packs.

### Flashlight

Tap the bulb on the home dock to start with steady white light. The bottom icons, from left to right, select **White**, **Red**, **SOS** and **Home**. A blue line marks the selected mode. The rest of the display is the light source. Tapping it has no effect.

SOS repeats three short, three long and three short white flashes with a pause between repetitions. Tap either steady mode to stop flashing or Home to exit. The toolbar stays visible throughout. All three modes keep the backlight at 100%, suspend the screen timeout and temporarily disable color inversion. Home restores the previous brightness and inversion settings.

### Display settings

Tap the gear to open Settings. Changes persist across restarts in the modular firmware’s own preferences.

- **Brightness** responds as you drag or tap the slider and saves on release. The minimum is about 12% to keep the controls visible.
- **UI font** defaults to Large unless a previous selection is saved. Tap to cycle through Normal, Large and XL. Labels can use Normal to fit a single line.
- **Reader font** defaults to Normal and cycles through Large and XL independently. Documents repaginate when opened.
- **Touch controls** has three saved switches. New devices start with all three enabled. Upgrading a device with swipes disabled keeps arrow-only navigation.
  - **Smooth scroll** follows vertical finger movement in category, article, book and part lists, the reader, mesh chat and nearby devices. Begin in the content area. Headers and footer controls stay in place.
  - **Momentum** lets a flick coast after release when smooth scrolling is enabled. Touch the moving list once to stop it without opening an item.
  - **Swipe pages** turns one page per horizontal swipe. Swipe left for the next page and right for the previous page. Chat starts with the newest messages, so the next page shows older messages. A short final page retains some preceding rows to fill the screen.
  - Turn off Smooth scroll and Swipe pages for arrow-only navigation. The brightness slider remains draggable.
- **Invert colors** reverses the LCD palette. The default preserves the original display colors.
- **Info / About** shows the firmware version, board and display, article and category counts, books, available and total SD space, battery voltage, free heap and idle timeout. Storage is sampled on entry. Reloading the SD card stops sharing and returns to the main screen.

On subpages, **Back** at the left of the footer restores the previous view. **Home** at the right opens the first category page. The centre controls change pages, open QR codes or resend a message, depending on the screen.

A physical power switch is the current design. Idle blanking turns off the display backlight, not the ESP32 or the radios. Do not reintroduce soft-power GPIO polling without a separate regression test: the December 28 investigation found one-way or absent mesh reception when it was enabled, and both nodes saw each other again after removal.

On the referenced 2.8-inch and 3.5-inch schematics, the charger status output and USB VBUS are not routed to an ESP32 input; the ADC measures battery voltage only (GPIO9 and GPIO8 respectively). Consequently, firmware cannot reliably indicate charging or USB power without additional hardware. Battery voltage alone is not a charging-status signal.

The battery gauge displays a voltage-based estimate. Amber starts at 30%, red at 15%, and a dash means no usable reading. Category badges use the SD catalog colors. Unknown category IDs use a folder. The green line below Wi-Fi or mesh means that service is active. The Map icon opens the offline map viewer even when no map pack or GPS module is installed.

The artwork is compiled into both firmware targets. To regenerate it after changing the drawings, run the following on a Mac with Homebrew Cairo installed. Normal PlatformIO builds use the checked-in header directly.

```sh
c++ -std=c++17 -I/opt/homebrew/include -L/opt/homebrew/lib tools/pocket_icons.cpp -lcairo -o /tmp/pocket-icons
/tmp/pocket-icons > firmware/pocket/src/modular/ui/IconData.h
```

### Share the library with a phone

1. Open Wi-Fi from Home. Tap the Wi-Fi icon between **Back** and **Home** to turn sharing on.
2. Scan the code under **Scan to Connect**. Tap it to enlarge it, or join `PrepperCachePocket` manually using the displayed password. Stay connected if your phone warns that there is no internet.
3. Tap **Address** to display the web QR code, or type the displayed HTTP address into your browser. The **Connected** count updates about once a second and shows how many of the two available connections are in use.
4. Tap the center Wi-Fi icon again to stop sharing. Leaving the screen or blanking the display keeps sharing active. Reloading the SD card or restarting stops sharing. Each new session gets a new password.

Each session uses a fresh 12-character WPA2 key on channel 6 and accepts up to two phones. The portal uses local HTTP without TLS. Anyone with the current key can read all cataloged material. A saved network may require forgetting the previous password before reconnecting.

On both boards, check QR scanning, touch response during downloads, sharing after screen timeout, simultaneous reading from two phones, and repeated stop/start with a changed key. These physical checks are pending.

### Exchange messages between Pocket devices

Tap the tower to open **Mesh chat**. The latest message appears at the bottom. Tap a bubble to read the whole message or check its receipt. Use Older and Newer to browse the 16 most recent messages. Chat history and unsent drafts are held in RAM until reboot.

The bottom icons run from left to right.

| Icon | Action |
| --- | --- |
| Back arrow | Return to the previous view |
| Gear | Toggle **Mesh radio** or tap **Name** to edit the public device name. Use Clear to replace the existing name, then Save |
| Radar | Show up to 12 directly heard devices, address suffixes and beacon ages |
| Lightning bubble | Choose a preset, review it and press the blue Send button |
| Keyboard | Type up to 63 characters. Use ABC for uppercase, 123 for numbers and punctuation, and Send to broadcast |
| House | Return to the first home page |

The six most frequently used quick messages appear first. Browse the remaining presets by scrolling or paging. Preset and typed messages are sent only after pressing the blue paper-plane button. Presets use ASCII punctuation for compatibility with existing mesh devices.

Mesh defaults to off on first use. The device restores the saved radio choice on startup, even without an SD card. When mesh is off, the radar, quick message and keyboard icons lead to Mesh settings. A saved name can contain up to 11 printable ASCII characters. Changing it updates the next announcement and leaves the underlying station address and hotspot SSID unchanged.

The radio uses channel 6 with or without the hotspot. A green line appears below the active tower and an orange dot indicates unread messages. Beacons go out every 15–17 seconds and nearby entries expire after two minutes.

**No receipt** means no device has acknowledged the message yet. **Acknowledged** indicates a claimed receipt. **Failed** indicates a local transmission failure. Tap an outgoing message for details or to resend with a fresh ID. If the radio cannot queue a typed message, go Back to retry with the draft intact.

Messages, device names and receipts are public and unauthenticated. Other boards can relay messages and receipts up to four hops. Keep sensitive information out of chat. The phone portal remains read-only.

December 28 bench observations: initially discovery/reception was absent or one-way; after removing soft-power handling on both boards, both nodes saw each other again. Exact firmware revisions, receipt results and sustained coexistence tests were not recorded. Keep the radio probe as a diagnostic, not a normal application.

#### Hardware checks still needed

Save a name on each modular device and reboot once with mesh enabled and once with it disabled. Check that the name and radio state persist and that the other device sees a rename without a duplicate entry. Test typed messages in both directions, including a 63-character message.

Start one modular board and one prototype with mesh on channel 6. Allow 35 seconds for discovery. Send both ways and check the inbox and acknowledgement on each. Repeat with both modular builds. Start the hotspot before mesh on one board and after mesh on the other. Check phone reading while messaging, stop each service separately and verify the other stays usable. Check reception while the display is blank, then stop a node and verify expiry after two minutes. Use a third board for a relay test.

### Native tests

Run the native checks against a local content pack with the following commands. CI runs the synthetic tests without the locally supplied content.

```sh
c++ -std=c++17 firmware/pocket/tests/mesh_state_test.cpp -o /tmp/pocket-mesh-test
/tmp/pocket-mesh-test
c++ -std=c++17 firmware/pocket/tests/mesh_controls_test.cpp -o /tmp/pocket-mesh-controls
/tmp/pocket-mesh-controls
c++ -std=c++17 firmware/pocket/tests/modular_test.cpp -o /tmp/pocket-reader-test
/tmp/pocket-reader-test sdcard
c++ -std=c++17 firmware/pocket/tests/portal_test.cpp -o /tmp/pocket-portal-test
/tmp/pocket-portal-test
/tmp/pocket-portal-test sdcard
```

## Offline maps and GPS

Tap the existing Map icon on Home. The viewer opens north-up with the last saved view and the chosen map layer. Drag the map to pan, use + and − to zoom, and use the bottom toolbar:

| Control | Action |
| --- | --- |
| Home | Return to the main library screen |
| GPS | Receiver on/off, fix status, satellites used, latitude, longitude, altitude, speed, course while moving, HDOP and a manual location-sharing action |
| Center | Center on a fresh GPS fix and enable following. Without a fix, opens GPS status. Dragging the map disables following. |
| Points | Mark GPS position or map center, browse eight saved waypoints, name or rename them using a keyboard and quick presets, see distance and true bearing, show a target on the map or delete it with confirmation |
| Setup | Street/topographic layer, follow GPS, metric/imperial units, reset map view and map attribution |

The red crosshair is the map center. A blue dot indicates a fresh GPS position, green dots are saved waypoints and amber marks the selected target. Distances are straight-line distances and bearings are relative to true north; turn-by-turn routing, electronic compass, tracks, and POI search are future enhancements. GPS course is only shown while moving at 2 km/h or more. Positions and motion data expire after five seconds without fresh updates. Waypoints stay on the Pocket. To send a current GPS fix once, enable mesh, open Map > GPS and tap **Send my location to mesh**. The coordinates appear as a normal mesh chat message and can be relayed; recipients can read them even without GPS. A fresh fix is required. Sending is manual, and the phone portal does not publish location. Mesh messages are neither encrypted nor authenticated; anyone receiving them can read or impersonate a location. A queued message is not proof of delivery; check its receipt in chat.

### Waypoint naming

Open **Map → Points**, mark the GPS fix or the map center, then select the saved waypoint and tap **Name / rename**. Choose Custom name or a preset, edit it if desired, and save using the keyboard. Presets group camps/shelter (CMP), water (WTR), trails (TRL), hazards (HAZ), vehicle access (VEH), emergency locations (EMG), and points of interest (POI); HOME is also available. The saved point remains local and can be renamed without changing its coordinates. This implementation is in the current modular source; confirm the workflow and persistence on both physical devices after flashing.

### GPS wiring (modular firmware)

The modular firmware console uses native USB CDC. GPS reception uses a board-specific UART2 input. Confirm connector markings against the board schematics in the vendor documentation for your exact board (local copies may be kept in the ignored `reference/` folder).

| Board | GPS module TX connects to |
| --- | --- |
| 3.5″ Hosyond | IO46 on the expanded IO connector |
| 2.8″ Hosyond | RXD0 (GPIO44) on the P2 UART connector |

- Connect receiver serial TX to the pin in the table, and GND to GND. Use 3.3 V-compatible UART logic and a supply voltage confirmed for the specific module and breakout. Do not infer the VCC voltage from the pin name.
- Module RX and PPS are unused. The serial port listens at 9600 baud, 8N1, via UART2 remapped to the selected board pin. GPS defaults off and the selected state is saved across boots.
- Disabling GPS stops UART reception and removes the location marker. To switch off the physical receiver's supply, a separate hardware power switch or load switch is required.

Check for GPS data, then acquire a fix outdoors with a clear view of the sky. The GPS status page works without maps and the offline map viewer works without GPS.

### Color map packs

The viewer supports standard 256×256 baseline JPEG tiles in XYZ Web Mercator format. It does not use the Reader's monochrome PCMAP1 sheets. Keep a separate folder per layer, for example:

```text
maps/
  street/
    center.txt
    attribution.txt
    13/1310/2860.jpg
  topo/
    center.txt
    attribution.txt
    13/1310/2860.jpg
```

Each center file contains five space-separated values: latitude, longitude, starting zoom, minimum zoom and maximum zoom. For example, `45.5 -122.6 13 10 16` describes the intended center and zooms. Each listed zoom should contain tiles covering the intended region. Legacy prototype packs using `/maps/center.txt` and `/maps/z/x/y.jpg` work as the street layer. Empty regions show a missing-tile message. The supplied SD reference library does not contain actual map tiles yet.

Use the [desktop Map Exporter](map-exporter.md#export-color-street-maps-28-and-35-pocket) in Pocket Color mode to select a region, choose zoom levels, preview the map, and download an SD-ready street map ZIP. For an alternative source, use the local map exporter environment to import an existing XYZ raster directory (PNG, JPEG or WebP, 256×256). The converter preserves data-source attribution, validates tile coordinates and converts to baseline JPEG. It does not download map data:

```sh
.venv-map-export/bin/python tools/build_color_map_pack.py /path/to/local/tiles /path/to/output/maps/street \
  --lat 45.5 --lon -122.6 --zoom 13 --attribution "Map source and license"
```

Copy the prepared `maps` folder to the SD card alongside `wiki` and `library`. Reload the card from Info / About or restart. Use a new destination folder for each conversion. The desktop region selector generates color street maps directly from Protomaps vector data. On December 28, 2026, Aaron verified a downloaded street map on the 3.5″ board with working zoom in/out and GPS position marking. Color US Topo export and validation on the 2.8″ board are still pending.

## Prototype features in 0.1.0-dev

- PrepperCache Pocket boot logo and charcoal/blue interface; existing color-coded document category tiles.
- Icon-only home navigation, left to right: Books, Wi-Fi, Light, Mesh (unread dot), Map, Settings.
- Existing SD-card reference and book readers, swipe-scroll option, flashlight/SOS, battery indicator, Wi-Fi QR setup and ESP-NOW messaging.
- Existing phone portal with PrepperCache colors and name; mesh, map and phone tools pages use the same palette.
- Hardware power switch assumed; no momentary power input, GPIO polling or MCU sleep added. Idle timeout blanks the backlight (default 2 minutes); radio remains available.
- GPS tools and map viewer retained, but usable maps require a separately prepared tile pack. External GPS pins are not configured on these profiles.

## Build with PlatformIO

Install PlatformIO Core (tested with 6.2.0), using a supported Python version. Run from the repo root:

```sh
# Build both supported boards
pio run -d firmware/pocket

# Build one board
pio run -d firmware/pocket -e preppercache-pocket-28
pio run -d firmware/pocket -e preppercache-pocket-35
```

| Environment | Hardware | Display/touch |
| --- | --- | --- |
| `preppercache-pocket-28` | Hosyond ES3C28P | 240 × 320 ILI9341 SPI / FT6336G |
| `preppercache-pocket-35` | Hosyond ES3C35P | 320 × 480 ST77922 QSPI / ST7123 |
| `preppercache-pocket-radio-probe` | Either S3 board | Optional serial-only ESP-NOW diagnostic |

Board pin assignments are in `firmware/pocket/src/config.h`. The PlatformIO project pins Espressif32 6.9.0 (Arduino 2.0.17), TFT_eSPI 2.5.43 and TJpg_Decoder 1.1.0. Firmware version, product name and default SSID are centralized in `firmware/pocket/src/project_info.h`.

Connect **only the intended board**, select its matching environment, and upload:

```sh
pio device list
pio run -d firmware/pocket -e preppercache-pocket-28 -t upload
# Or:
pio run -d firmware/pocket -e preppercache-pocket-35 -t upload
pio device monitor -b 115200
```

If more than one serial port is connected, use `--upload-port PORT`. Builds are kept under `firmware/pocket/.pio/build/<environment>/`. The app binary `firmware.bin` is not a complete flash image; PlatformIO upload handles the bootloader and partition layout. No board is automatically flashed.

## SD card

The original Crisis Codex wiki/library content is copied locally, not converted. The tracked Pocket portal and config live under `sdcard/`. On a fresh checkout, import a locally available copy of the upstream SD pack:

```sh
python3 tools/import_pocket_content.py /path/to/esp32-cyd-survival-wiki/sdcard
```

The importer copies only wiki/library material and does not overwrite an existing pack. Copy the **contents** of `sdcard/` to the root of a FAT32 microSD card. Back up existing card data first, and do not erase maps, notes or device settings.

```text
/config.txt
/web/index.html
/web/index.html.gz
/web/manifest.json
/web/icon-192.png
/web/icon-512.png
/web/LICENSE.txt
/wiki/categories.tsv
/wiki/catalog.tsv
/wiki/articles/...
/wiki/img/...
/library/catalog.tsv
/library/...
/maps/...                Optional; separately supplied
```

After editing portal HTML, regenerate the compressed version (the firmware prefers it when present):

```sh
python3 -c "import gzip,pathlib; p=pathlib.Path('sdcard/web/index.html'); p.with_suffix('.html.gz').write_bytes(gzip.compress(p.read_bytes(),mtime=0))"
```

## Hotspot and settings

Default SSID: **PrepperCachePocket**. The included `config.txt` keeps the upstream default of an open network; add a password of at least eight characters on your actual card if desired. A custom SSID remains supported. The old default `SurvivalWiki` is migrated to the new default in memory.

Connect to the hotspot and visit **http://192.168.4.1/** if the captive portal does not appear. Separate browser tools can use HTTPS; as with the upstream implementation, the shared self-signed certificate will show a browser warning and does not establish trusted device identity. Mesh chat is not private or authenticated.

The existing NVS namespace and SD settings backup filename remain compatible with the modified baseline to avoid resetting settings.

## Verification and release

Build both environments on every firmware change. The GitHub Actions workflow compiles both prototype and both modular profiles and runs the native checks when firmware changes; it has not yet run remotely. Run the native unit checks locally:

```sh
for test in firmware/pocket/tests/*_test.cpp; do
  c++ -std=c++17 "$test" -o "/tmp/$(basename "$test" .cpp)" &&
    "/tmp/$(basename "$test" .cpp)" || exit 1
done
```

Physical acceptance tests are required on both displays: boot logo, touch targets, category scroll and scroll toggle, book and article reading, battery/idle wake, Wi-Fi QR and portal, phone search/reading, map handling, and bidirectional mesh with both hotspots enabled and disabled. Also test a missing SD card and retry. Firmware changes are not hardware-verified merely because they compile.

Keep firmware versions in `project_info.h`; record the selected PlatformIO environment and checksum for future release binaries. See [third-party notices](../THIRD_PARTY_NOTICES.md) before distributing firmware or content.
