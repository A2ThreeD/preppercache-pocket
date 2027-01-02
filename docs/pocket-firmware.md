# PrepperCache Pocket touchscreen firmware

Use the [feature tracker and roadmap](product-roadmap.md) to compare features and record [hardware verification](product-roadmap.md#hardware-verification). This guide covers setup and operation for both Hosyond ESP32-S3 boards. The default prototype adapts the A2ThreeD-modified Crisis Codex project. The modular preview has separate application code. The e-ink Pocket Reader uses a separate CrossPoint build. See the [hardware reference and next-revision roadmap](hardware.md) for physical parts, interfaces and proposed additions.

## Power usage measurements

Open the [interactive power performance dashboard](power/index.html) for measured current, profile comparisons, USB versus battery scenarios, estimated runtime, test coverage and the complete historical measurement log. The report is available offline from a local checkout.

The [measurement CSV](power/measurements.csv) is the canonical data source. Record new observations there and regenerate the dashboard with `python3 tools/build_power_dashboard.py`. See the [power testing methodology](power/README.md) for measurement setup, required conditions, interpretation and update instructions.

On December 30, 2026, initial 2.8″ GPS power-switch behavior, Max battery timed deep sleep and touchscreen wake were verified on hardware. Remaining tests include actual loaded supply voltage, GPS reacquisition, light-sleep draw, other profiles and comparable measurements on the 3.5″ hardware. See the [power issues](product-roadmap.md#aa-prototype-power-issues) for verification status.

## Modular reader preview (0.2.0-dev)

The opt-in targets run a new Pocket application in `firmware/pocket/src/modular`. Build from the repository root with the command for your display.

```sh
pio run -d firmware/pocket -e pocket-next-28
pio run -d firmware/pocket -e pocket-next-35
```

**Before uploading firmware, disable GPS on the Pocket.** Open Map → GPS, turn GPS off, and confirm the GPS status icon is gray. On December 30, 2026, Aaron reported that uploads fail while the GPS receiver is enabled. The issue is associated with the UART connection; the 2.8″ P2 connector shares the physical UART0 pins used for serial programming, even though application reception is remapped to UART2. The exact upload failure mechanism and coverage on other wiring configurations have not been independently verified. If an upload still fails, especially with an unswitched GPS receiver, turn the device off and disconnect the GPS serial connection before retrying. Re-enable GPS after the upload and successful boot.

Append `-t upload` to the matching command to flash a connected board. The default prototype targets do **not** include the latest modular waypoint editor or other modular UI changes. If Name / rename is missing after building, upload the matching `pocket-next-*` target and check Info / About for 0.2.0-dev; the version alone cannot distinguish multiple development builds. To return to the prototype, upload the matching `preppercache-pocket-28` or `preppercache-pocket-35` environment. A build without an explicit environment still builds both prototypes.

Use the existing SD card with `wiki/` and `library/` at its root, or copy the independent [catalog v1 sample](../examples/catalog-v1/PrepperCache/) as `/PrepperCache/`. A valid v1 pack takes precedence for categories and articles; legacy split books remain available. See [catalog v1 installation](markdown-and-catalog.md#install-or-edit-a-pack). Open a category and article, or tap Library and choose a book and part (or My notes). Drag vertically to scroll, flick to coast, or swipe left or right to change pages. Check that Back restores the exact scroll position after opening an item. Test the flashlight from Applications on the home dock, brightness in Settings and SD reload in Info / About. Use Settings → Power / sleep to choose inactivity timeouts; the first touch wakes the screen without activating the underlying control.

In legacy catalog mode and in the migrated `legacy-local` CSV catalog with all required Markdown guide IDs, **Triage** opens the original Crisis Codex question tree above the SD categories. Other v1 packs do not display that fixed tree. The modular web portal follows the same compatibility rule. Each answer leads to another question or a guide. Back retraces the questions. The “I am lost” choice opens *Travel and Staying Found* directly while GPS tools are pending. The category count in About covers SD categories only.

**Illustrations** appear at standalone Markdown image references such as `![Caption](img/example.jpg)`. Keep the baseline JPEGs in `/wiki/img/`. Tap a picture to fit it above the footer. Tap the enlarged picture again (or Back) to return to the same page; Home goes to the first category page. Missing images keep their captions. Try **First Steps → The Rule of 3s** on the device and in the phone portal.

Text and catalogs are limited to 32 KiB per file. The device supports up to 2,048 layout rows and 64 illustrations per document. Device JPEGs can be up to 1 MiB and 4096 pixels on either side. The phone portal serves referenced JPEGs up to 32 KiB each. The modular map viewer uses separately prepared offline tile packs.

### 16 MiB modular flash layout

Both `pocket-next-28` and `pocket-next-35` now use
[`partitions-16mb.csv`](../firmware/pocket/partitions-16mb.csv).
The prototype targets retain the original `huge_app.csv`.

| Partition | Offset | Size |
| --- | --- | --- |
| NVS (unchanged) | 0x9000 | 20 KiB |
| OTA metadata (unchanged) | 0xe000 | 8 KiB |
| Application slot 0 | 0x10000 | 4 MiB |
| Application slot 1 | 0x410000 | 4 MiB |
| Internal content LittleFS | 0x810000 | 6 MiB |
| Unallocated reserve | 0xe10000 | 1.875 MiB |
| Core dump | 0xff0000 | 64 KiB |

The normal USB upload continues to install firmware in slot 0. The second slot
is reserved for future OTA/recovery development; OTA updates and automatic
rollback are not implemented. The content filesystem is independent of NVS,
SD files and the application. No reference documents have been bundled.

**First upload with the new partition table:** the ESP32-S3 board must physically
have at least 16 MiB flash; the build configuration alone does not prove that.
Verify each board separately. Disable GPS, use stable power and back up the
microSD card and the device flash before proceeding. With esptool v4 available
on the computer, select the actual device port (do not guess):

```sh
# Substitute your actual USB serial port and a unique board-specific backup ID.
PORT=/dev/cu.usbmodemEXAMPLE
python3 -m esptool --chip esp32s3 --port "$PORT" flash_id
# Continue only if the detected flash capacity is at least 16 MB.
mkdir -p .device-recovery
umask 077
BACKUP=.device-recovery/pocket-before-partition-$(date +%Y%m%d-%H%M%S).bin
python3 -m esptool --chip esp32s3 --port "$PORT" read_flash 0x0 0x1000000 "$BACKUP"
# For a 16 MiB device, the backup must be exactly 16777216 bytes.
wc -c "$BACKUP"
shasum -a 256 "$BACKUP" > "$BACKUP.sha256"
# Only after checking the detected size and verified backup:
pio run -d firmware/pocket -e pocket-next-28 -t upload --upload-port "$PORT"
# Use pocket-next-35 instead for the 3.5-inch board.
```

The example is for a verified 16 MiB board; for a larger detected flash,
back up the full detected capacity, not just the first 16 MiB. A full flash
backup can contain private settings and credentials; keep it local, protected
and out of Git. Do not erase all flash or restore an image to a different
board. If the read fails, flash size is uncertain, or the backup is incomplete,
stop before uploading. The NVS and OTA metadata addresses and the first app
offset are unchanged to preserve existing settings, but a backup is still
necessary because partition geometry changes. Reverting to the original layout
requires uploading the matching old firmware/partition table and restoring
appropriate data from the verified same-device backup if needed.

On first boot the firmware checks the detected physical flash capacity and
the content partition label/address/size. It tries to mount LittleFS without
formatting; if that fails, it only provisions a completely erased partition.
Nonblank or unreadable content is never automatically formatted. Initialization
may take longer on the first boot; do not interrupt power. **Info / About →
Internal used** displays filesystem usage and total capacity, or a diagnostic
status if the volume could not mount. The screen timeout remains in Power /
sleep settings. The serial boot log also reports flash size and content status.
If mounting fails, existing SD reading should still work; stop and investigate
rather than erasing content. Do not use `uploadfs` or `erase` to initialize
the library, because these can overwrite filesystem data or NVS. No content
import, internal document browsing or SD-independent Triage is enabled yet.

**Acceptance:** confirm both boards report about 6 MiB internal capacity, reboot
without formatting again, confirm power and radio settings/waypoints persist,
test SD library/search and maps with and without the card, and confirm malformed
or foreign content is preserved on mount failure. Record actual board flash
size and first boot result. The partition change has been build-tested only.

### On-device library search

On Main, tap **Search library** (below Triage when available), enter one or more
terms with the touchscreen or paired BLE keyboard, then tap **Search** or press
Enter. Clear removes the query. Matches require each term to appear in the
title or tags, with title matches ranked ahead of tag-only matches. Results
include the category icon and category name and open the selected Markdown or
TXT article, including cataloged book sections. Swipe or use the result pager;
BLE Page Up/Down also turns result pages. Back from a document restores the
result page, Back again returns to the query, and Home returns to Main.
The search is ASCII case-insensitive (like the existing keyboards), requires a
mounted catalog and does not search article bodies, unsupported EPUBs, notes or
the separate legacy book folders. The legacy article catalog is also supported.
No document edits or search index files are required.

### Markdown presentation

Settings → Touch / display → **Reader view** selects Rich (default) or Plain text. The offline portal includes the same two presentation modes, based on the project-owned Markdown parser. Rich mode provides styled headings, callouts, code blocks, graphical tables, local JPEGs and a bounded Mermaid flowchart subset. See [Markdown authoring and catalog v1](markdown-and-catalog.md) for supported syntax, limitations, and a sample article. The legacy card layout remains supported unchanged.

### BLE keyboard (modular firmware)

Open **Settings → Radios / GPS → keyboard icon** (right middle footer button) on either modular build. Bluetooth is off by default, including on the AA model.

1. Turn **Bluetooth** on and put the mini keyboard into BLE pairing mode (not its USB-dongle or Classic Bluetooth mode).
2. Tap **Pair keyboard**, wait for the six-second scan, and tap the matching HID device. Its address suffix helps distinguish similar names. If necessary, tap **Scan again**.
3. If a six-digit pairing code appears, type it on the physical keyboard and press Enter. Wait for **Connected**.
4. Open any existing text editor: mesh chat composition, mesh device name, waypoint name, or Notes. Type normally; Backspace erases, Enter sends/saves single-line fields (in note bodies it inserts a newline), and Escape goes back and asks before discarding changes. On a blank display, a text key wakes and types; Enter/Escape only wake on that initial key batch.
5. **Hide touch keys** defaults to on. It hides the touchscreen key rows only while a keyboard is connected, leaving the text and footer controls visible. Turn it off to use both keyboards together. Touch keys return automatically on disconnect.

Pocket remembers one keyboard and attempts reconnection when Bluetooth is enabled. **Reconnect saved** retries manually; **Forget keyboard** removes the stored keyboard and bond while Bluetooth is on. A keyboard with a changing private address may need to be selected again. Bluetooth and the touch-key preference persist across restarts. Color inversion is now under **Settings → Touch / display**.

The initial implementation uses the ESP-IDF BLE HID host already supplied by Arduino-ESP32. It accepts standard eight-byte keyboard reports with US ASCII mapping, Shift, Caps Lock, printable punctuation and basic editing; nonstandard report layouts, international input, key auto-repeat, Classic Bluetooth and USB/2.4 GHz receivers are not supported. The scan lists up to five advertising HID candidates; a mouse or unsupported report layout cannot become an active keyboard. Explicit MCU light/deep sleep is paused while Bluetooth is active so the keyboard can remain connected and wake a blank display. Turn Bluetooth off to restore normal AA sleep behavior.

**Bench tests pending:** pair the actual mini keyboard, including its PIN if requested; type and edit in all text fields, including notes; test both touch-key modes, battery/timeout wake, keyboard off/on, reboot and reconnect, forget/re-pair, and mesh/phone hotspot coexistence on both screen sizes. Measure runtime heap and current with Bluetooth off, scanning, connected, and screen blanked.

### Applications and personal notes

The home dock still has six icons: Library, Wi-Fi, Applications (four tiles), Mesh, Map and Settings. Applications contains Notes, Flashlight, Mine Finder and Snake; it is the launcher for future tools. **Library → My notes** opens the same list, even when the reference book catalog is absent. The note app does not depend on the wiki catalog.

- Select **+ New note**, enter its name and Save, then write the body. The default name for a blank new title is Untitled note.
- Tap a saved note to read it. Use Page up/down to browse longer notes, Edit to change its body, Rename to change its title, or Delete and confirm to remove it.
- In the editor, tap within the text to place the cursor. Use the touchscreen keys or a paired BLE keyboard. The on-screen Enter inserts a newline in the body and saves the name in the title editor. BLE arrows, Home/End (start/end of the text), Page Up/Down, Backspace and Delete support navigation and editing. Show/Hide keys expands the editor when desired.
- **Save** keeps the current edit. Back, Home, and BLE Escape ask before discarding unsaved changes; the Discard button also asks for confirmation. Failed saves retain the draft on screen; retry or explicitly discard. Save before switching off power; drafts are not periodically autosaved. MCU deep sleep is paused while editing or confirming discard.
- Notes are stored as plain ASCII text in the SD card's /notes directory, created on first use. Each stable note-xxxxxxxx.txt file has the note title on its first line and the body on the following lines. The current limits are 128 notes, 48 characters per title, and 8,192 bytes per body. Back up the notes folder separately from the static wiki and library. Desktop editing is possible with the same format and CRLF or LF line endings; unsupported files are left untouched and do not appear in the list. The editor is plain text, not rich text.
- Saving stages and checks a temporary file before replacing the old note; an interrupted replacement can read the prior backup if the primary file is missing. This is best-effort recovery, not a substitute for separate backups. Notes are not added to the reference catalog, shared by the phone portal, encrypted, or synchronized between devices.

**Bench tests pending:** check notes through both routes, without the book catalog, with both display sizes and all UI font settings; create blank and multiline notes; place the cursor mid-text; test BLE/touch editing, rename, discard, delete, paging and restart. Test a failed card write with a disposable SD card, then retry without losing the draft. Confirm flashlight operation from Applications.

### Games and modular applications

The built-in games are original, offline Pocket applications. They need no SD
card or network services and work on both modular display targets.

| App | Touch controls | BLE keyboard controls |
| --- | --- | --- |
| **Mine Finder** | Tap to reveal; toggle Reveal/Mark in the footer to flag suspected mines. Tap an already revealed number to reveal its unmarked neighbors if the adjacent flag count matches. Tap difficulty to cycle Easy, Normal and Hard; New resets the board. | Arrow keys move the cursor; Enter or Space reveals; F marks/unmarks; D changes difficulty; N starts a new board; Escape returns to Applications. |
| **Snake** | Start/Pause/Resume in the footer; four direction buttons; New resets. Eat food, grow and avoid walls and the snake's own body. | Arrow keys or WASD steer; Space or Enter starts/pauses/resumes; N resets; Escape returns to Applications. |

Mine Finder has 8×8/8, 9×9/14 and 10×10/22 board/mine configurations, first-click
safety including adjacent cells, flood reveal, flags, a counter, and elapsed
time. Snake speeds up as food is collected. Game state is kept in RAM within
the current engine instance; leaving either app pauses it, but switching
between configurations of the same engine or restarting the Pocket can reset
the game. Mine Finder pauses its timer when the display blanks. Snake keeps
the screen on while playing; pause or exit it to restore the normal timeout.
Neither game saves scores or progress to the SD card.

#### Install an SD app package

The launcher discovers packages in individual directories under /apps each
time Applications opens. Copy an example folder from [examples/apps](../examples/apps/)
to /apps on the card, then open Applications. For example,
apps/mine-finder-expert/manifest.ini contains:

```ini
api=1
name=Mine Finder Expert
engine=mine-finder
option=hard
icon=mine-finder
```

Folder IDs must be unique, lowercase letters/digits/hyphens, 1–32 characters
(no leading/trailing hyphens). Manifests are ASCII, at most 1 KiB, with one
key=value per line and optional # comments. Required keys are api (currently
1), name (1–36 printable characters), and engine. Option and icon are optional.
The launcher uses colored category-sized glyphs. Named icons are notes, flashlight,
mine-finder and snake. A missing or unrecognized icon uses the first letter of
the app title on its engine-colored tile. Supported
engines are mine-finder (easy, normal, hard) and snake (slow, normal, fast).
Invalid packages, duplicate IDs (including built-ins), and unknown engines are
ignored. Discovery examines up to 128 directory entries and adds at most 24
valid packages. The examples are optional rather than extra default menu items.

#### Develop a native app

Native modules live in firmware/pocket/src/modular/apps. Each module owns its
logic, state, renderer, and touch controls. Implement PocketApp from PocketApp.h,
then register one static app with RegisterApp using its stable ID, title,
accent color and menu order. The optional final registration field selects a
named launcher glyph; omit it for an initial icon. The existing PlatformIO modular source filter
compiles new .cpp files in this tree. There is no need to change the main
application for a new module. Flashlight uses this interface too; Notes remains
a built-in navigation shortcut because it shares the Library workflow.

The host calls begin/draw/tap/key/tick/visibility/end on the UI loop, presents
frames, and manages sleep. Return AppAction to request a redraw or navigation.
Keep callbacks short, validate every package option through accepts(), and
avoid blocking loops or modifying shared hardware without restoring it in end().
Use the pure game model headers for native tests. See the bundled game source
for an example.

SD manifests do not load arbitrary firmware binaries or executable code.
A new native engine needs a firmware build/flash first. A sandboxed interpreter
for independently installed scripts is a future option, not implemented.

**December 30 checkpoint:** Aaron reported successful gameplay in the current build; exact title and board were not specified. Full bench verification remains pending: verify all built-in apps and optional SD variants on
both displays, touch and BLE input, game over/win/restart, blank/wake behavior,
flashlight restoration and launcher scrolling. Verify malformed and duplicate
manifests are omitted and ensure games do not interrupt enabled mesh/GPS/hotspot.

### Flashlight

Tap **Applications → Flashlight** on the home dock to start with steady white light. The bottom icons, from left to right, select **White**, **Red**, **SOS** and **Home**. A blue line marks the selected mode. The rest of the display is the light source. Tapping it has no effect.

SOS repeats three short, three long and three short white flashes with a pause between repetitions. Tap either steady mode to stop flashing or Home to exit. The toolbar stays visible throughout. All three modes keep the backlight at 100%, suspend the screen timeout and temporarily disable color inversion. Home restores the previous brightness and inversion settings.

### Display settings

The 2.8″ ES3C28P/ES3N28P ILI9341V panel uses the LCDWiki Arduino-specific initialization profile in `firmware/pocket/src/ili9341v_init.h` for both prototype and modular builds. It replaces the generic TFT_eSPI panel register values with the vendor's power, VCOM, gamma, frame rate, display-function and interface settings while preserving RGB565 and the application's rotation and inversion controls. Modular screen wake reapplies the profile before turning the display on. The 3.5″ ST77922 driver is unchanged.

**December 29, 2026 bench result:** Aaron reported that the 2.8″ display looks much better following the vendor initialization update and confirmed that both the washed-out colors and previous-image ghosting are resolved. The sleep/wake calibration check remains separate.

**Display bench check:** Compare both 2.8″ screens at the same brightness and viewing angle before/after flashing. Check black level, gray gradients, primary colors, image retention after navigating between different screens, orientation and touch alignment. Repeat after screen blank/wake, deep-sleep reboot and with both inversion choices. If retention persists, compare against the manufacturer's demo under the same conditions; panel optics and response time may also limit contrast or cause ghosting.

Tap the gear to open Settings. Changes persist across restarts in the modular firmware’s own preferences.

- **Brightness** responds as you drag or tap the slider and saves on release. The minimum is about 12% to keep the controls visible.
- **UI font** defaults to Large unless a previous selection is saved. Tap to cycle through Normal, Large and XL. Note text and message input follow this selection; compact areas such as triage, diagnostics, and navigation may use a smaller font where necessary to fit the display.
- **Reader font** defaults to Normal and cycles through Large and XL independently. Documents repaginate when opened.
- **Touch controls** has three saved switches. New devices start with all three enabled. Upgrading a device with swipes disabled keeps arrow-only navigation.
  - **Smooth scroll** follows vertical finger movement in category, article, book and part lists, the reader, mesh chat and nearby devices. Begin in the content area. Headers and footer controls stay in place.
  - **Momentum** lets a flick coast after release when smooth scrolling is enabled. Touch the moving list once to stop it without opening an item.
  - **Swipe pages** turns one page per horizontal swipe. Swipe left for the next page and right for the previous page. Chat starts with the newest messages, so the next page shows older messages. A short final page retains some preceding rows to fill the screen.
  - Turn off Smooth scroll and Swipe pages for arrow-only navigation. The brightness slider remains draggable.
- **Invert colors** reverses the LCD palette. The default preserves the original display colors.
- **Info / About** shows the firmware version, board and display, article and category counts, books, available and total SD space, battery voltage (Lithium Ion only), free heap and idle timeout. Storage is sampled on entry. Reloading the SD card stops sharing and returns to the main screen. The Info / About page displays PrepperCache Pocket and 2026 - A2ThreeD / Aaron Morris. Tap **www.a2threed.com** to display an offline-generated QR code linking to the project website (the phone needs internet access; the Pocket does not need Wi-Fi). Back returns to Info / About. Tap **Credits** in the footer for offline firmware attribution including Crisis Codex, Project Nayuki, Bodmer, Adafruit, ChaN and Espressif. The credit summary is not a substitute for the full license notices; include LICENSE, THIRD_PARTY_NOTICES.md, licenses/ and applicable framework/dependency notices with binary distributions. Map-specific attribution is available separately in Map → Setup → Map attribution. Before distributing OSM-based map packs, also verify that source-aware OpenStreetMap credit is visible on the map or on first opening it, as described in the [OSMF attribution guidelines](https://osmfoundation.org/wiki/Licence/Attribution_Guidelines); the existing information page alone is not a complete attribution review.

On subpages, **Back** at the left of the footer restores the previous view. **Home** at the right opens the first category page. The centre controls change pages, open QR codes or resend a message, depending on the screen. Footer labels use a compact font so they fit regardless of the UI font setting. Striped rows indicate actions or selections; outlined information panels without a stripe display status or guidance and are not buttons.

The main header uses the PrepperCache shield mark and **Main**. Standard screen headers show four status icons, from left to right: Wi-Fi sharing, GPS, Bluetooth keyboard, and mesh. Green means the service is enabled/active; dark gray means off. Wi-Fi represents the hotspot, not the shared ESP-NOW radio used by mesh. GPS reflects its enable setting, not fix quality or whether a power-saving profile has temporarily paused reception. Bluetooth stays green while its service is running, even without a connected keyboard or during shutdown. A gray GPS icon does not guarantee zero draw on hardware without a GPS power switch. The radio indicators remain visible in AA mode even though the battery gauge is hidden. Full-screen flashlight and enlarged pictures retain their uncluttered display.

A physical power switch remains the design; no soft-power GPIO polling has been reintroduced. The December 28 investigation found one-way or absent mesh reception with soft-power handling and restored discovery when it was removed.

### Radio indicators and editing

The header icons indicate the enabled Wi-Fi sharing, GPS, Bluetooth keyboard service and mesh functions. Tap the radio icons on the main screen for a status page with switches for Wi-Fi sharing, GPS, Bluetooth and mesh. The Bluetooth switch shows the requested enabled state; the header may remain green while the service shuts down. It retains a notice when an enabled GPS receiver is paused. Use the GPS crosshair and keyboard icon buttons in the bottom bar to open their settings. Wi-Fi sharing, GPS receiver, Follow GPS, mesh, sleep and other editable binary preferences use the same tap-to-toggle switch (green/right when enabled, gray/left when disabled; unavailable switches are dimmed). The header icons remain passive radio indicators. Mesh also uses Wi-Fi hardware. GPS power switching depends on the board and whether the optional external switch is actually installed; on an unswitched unit, disabling reception does not necessarily remove receiver power.

Sending your GPS position from the GPS page opens a broadcast review screen first. The displayed coordinates are the snapshot that will be sent to all mesh participants; choose Send or Back. In notes, message composition and name editors, Back, Home and the Bluetooth keyboard Escape key ask before discarding changed text. In a note, use Save to keep changes or Discard to remove them.

### Power / sleep (modular firmware)

**Touch-controller deep-sleep test (2.8-inch only):** Under Settings → Power / sleep, turn **Touch in deep** off and accept the warning. During the next deep sleep the firmware holds the FT6336G reset pin low and disables touch wake. Restart the Pocket with its hardware reset or power switch; touch alone cannot wake it. The choice persists across restarts and power-profile changes, so turn it back on after the test to restore touch wake. Light sleep still uses touch normally. The 3.5-inch build does not offer this setting because it does not support MCU deep sleep.

Holding reset does **not** disconnect the touch controller's power, and its current in reset is not established. Compare steady current at the same supply point after deep sleep with Touch in deep on and off, using identical hardware, batteries and other settings. A difference is a system-level measurement, not a definitive unpowered-controller current measurement. Physical current and wake testing is pending.


Open **Settings → Profile** (gauge icon) in the bottom bar or **Settings → Power / sleep → Profile**. Tap a profile to apply it immediately. Existing devices start in Custom with their saved brightness and sleep settings. The battery type and GPS, mesh, hotspot and keyboard switches are independent of the profile.

| Profile | CPU | Brightness | Dim after | Screen off | 2.8″ light sleep | 2.8″ deep after blanking | GPS reception when enabled |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Max battery | 80 MHz | 25% | 10 s | 30 s | On | 30 s | Location screens only |
| Balanced | 160 MHz | 45% | 30 s | 1 min | On | 2 min | 2.8″: while the display is awake; 3.5″: location screens plus 10 s per minute while awake |
| Performance | 240 MHz | 100% | Never | 5 min | Off | Off | Continuous |
| Custom | 240 MHz | Saved | Never | Saved | Saved | Saved | Continuous |

Dimming reduces the current brightness to about one quarter until the next touch or keystroke. Screen off is measured from the last activity. Never disables dimming and automatic sleep. The 3.5″ supports dimming and blanking only. The two saving profiles pause GPS reception when blanked, allowing sleep. Opening the map, GPS status, waypoint list or waypoint detail resumes reception while visible. Wait for a fresh fix before sharing coordinates. On the switched 2.8″ prototype these pauses also turn off the receiver. Balanced keeps it powered throughout the awake period to avoid restarting acquisition every minute.

Adjust brightness in Settings or tap timeouts and sleep switches under Power / sleep. Adjustments survive reboot in the active profile. Switching away from a named preset discards its adjustments. Reselect it to reset it. Custom retains its own manual settings across profile changes.

Choose **Settings → Reboot** (circular arrow icon) **→ Reboot now** to restart. Cancel or Back returns to Settings. Restart clears in-memory mesh history and other temporary state.

**Custom defaults and options**

| Setting | 2.8″ factory default | 3.5″ factory default | Choices |
| --- | --- | --- | --- |
| Brightness (main Settings page) | 35% | 78% | Existing slider; saved levels are respected |
| Battery type | Lithium Ion | Lithium Ion | Alkaline AA, NiMH AA, Lithium AA, Lithium Ion |
| Screen off | 30 sec | 2 min | 15 sec, 30 sec, 1, 2, 5, 10 min, Never |
| Light sleep | On | Not available | On / Off on 2.8″ |
| Deep sleep | On | Not available | On / Off on 2.8″ |
| Deep after off | 1 min | Not available | 30 sec, 1, 2, 5, 10, 30 min |

**Battery type:** Select the actual power source under Settings → Power / sleep. The three AA choices disable ADC sampling and hide the battery icon/percentage in the header; Info / About reports `Disabled (AA)`. This avoids a false reading when an AA buck-boost converter feeds the board's regulated rail. Selecting Lithium Ion immediately restores the on-board battery voltage and estimated percentage (if a valid reading is available). The selection persists across power cycles and defaults to Lithium Ion for existing installations. It is a display/monitoring preference only; it cannot change charger circuitry. Do not connect AA cells to the board's Li-ion charging terminal. The AA prototype feeds one onboard 3.3 V regulator output from a TPS buck-boost module; the usual 5 V functions and other power domains cannot be assumed available. Aaron reports that onboard RGB and audio are unpowered. The optional GPIO2-controlled switch can disconnect GPS power on the 2.8″ prototype. Rail isolation, GPS power switching and disabling unneeded peripheral signaling are tracked in the [AA prototype power issues](product-roadmap.md#aa-prototype-power-issues).

On the 2.8″, screen blanking shuts off the backlight and sends the ILI9341 display sleep command. If mesh, hotspot and GPS are off, light sleep suspends the ESP32 until touch or the deep-sleep deadline. Deep sleep starts after the configured period **with the screen already off** (90 seconds total by default). The first touch restores the display; light sleep preserves the current screen, while deep sleep boots back to Home and restores saved settings and waypoints. Volatile state such as message history and the current reading position is not retained. Deep sleep is deferred in the message/name editors; flashlight/SOS prevents all idle sleep. Never prevents both screen blanking and automatic MCU sleep. With mesh, hotspot, active BLE keyboard service or continuous GPS enabled, the CPU stays awake to preserve those services even with the screen blank. Turning GPS off in software also cuts physical power on the 2.8″ prototype if the optional switch is installed; otherwise it only stops reception.

Hardware basis: the supplied ES3C28P schematic routes FT6336G `CTP_INT` to RTC-capable GPIO17. Light sleep uses active-low GPIO wake; deep sleep uses RTC EXT0 active-low wake, retaining the touch controller's reset-high state and holding the backlight off. The touch controller remains powered and uses its automatic monitor mode. This is not ESP32 integrated capacitive-touch wake. The 3.5″ schematic routes touch IRQ to GPIO33 (not an RTC IO); its configurable screen blanking is supported, but MCU sleep is deliberately not enabled on that profile in this revision.

**Profile bench test pending** — On both boards verify profile switching, saved overrides, Custom restoration, dim and wake, full-brightness flashlight, GPS reacquisition, BLE and mesh operation at each CPU frequency, and Reboot cancellation and confirmation. Measure current at the same supply point. On the 2.8″ verify Max battery deep sleep at 60 seconds total and Balanced at 3 minutes with no blockers.

**Bench test pending:** Flash `pocket-next-28`, disable GPS, mesh and Wi-Fi, and set the shortest timeout options. Test a normal tap after screen blanking, after light sleep (deep disabled), and after deep sleep (including light disabled). Check that a waking tap never activates a control, that light sleep returns to the same page, and that deep sleep reboots with settings intact. Repeat with each active service and flashlight/SOS; ensure both mesh nodes still discover and receive messages while blank. If touch wake fails, use the physical switch to restart and turn MCU sleep off or use a longer screen timeout; disable sleep during repeated USB development if needed. Measure both average and peak current at the actual AA regulator input for display-on, display-off with MCU running, light sleep, and deep sleep. External components, including SD, touch, LEDs, GPS and the board regulator, may dominate sleep current; MCU datasheet figures are not whole-board figures. The existing battery percentage curve is for Li-ion, not AA, and will need adaptation to the final AA supply circuit.

On the referenced 2.8-inch and 3.5-inch schematics, the charger status output and USB VBUS are not routed to an ESP32 input; the ADC measures battery voltage only (GPIO9 and GPIO8 respectively). Consequently, firmware cannot reliably indicate charging or USB power without additional hardware. Battery voltage alone is not a charging-status signal.

In Lithium Ion mode, the battery gauge displays a voltage-based estimate. Amber starts at 30%, red at 15%, and a dash means no usable reading. Category badges use the SD catalog colors. Unknown category IDs use a folder. The green line below Wi-Fi or mesh means that service is active. The Map icon opens the offline map viewer even when no map pack or GPS module is installed.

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

December 28 bench observations: initially discovery/reception was absent or one-way; after removing soft-power handling on both boards, both nodes saw each other again. On December 30 Aaron confirmed mesh communications work well in normal use. Exact firmware revisions, receipt results and sustained coexistence tests were not recorded. Keep the radio probe as a diagnostic, not a normal application.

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
c++ -std=c++17 firmware/pocket/tests/keyboard_input_test.cpp -o /tmp/pocket-keyboard-test
/tmp/pocket-keyboard-test
c++ -std=c++17 firmware/pocket/tests/notes_test.cpp -o /tmp/pocket-notes-test
/tmp/pocket-notes-test
c++ -std=c++17 firmware/pocket/tests/apps_test.cpp -o /tmp/pocket-apps-test
/tmp/pocket-apps-test
c++ -std=c++17 firmware/pocket/tests/modular_test.cpp -o /tmp/pocket-reader-test
/tmp/pocket-reader-test sdcard
c++ -std=c++17 firmware/pocket/tests/portal_test.cpp -o /tmp/pocket-portal-test
/tmp/pocket-portal-test
/tmp/pocket-portal-test sdcard
```

## Offline maps and GPS

An experimental [shared vector map engine](vector-maps.md) is available alongside the existing raster map viewer. Install `maps/vector` from the desktop exporter; the Map Setup mode row cycles available vector and raster modes. PCV3 indexed map packs are supported alongside PCV1/PCV2 and raster. The map extends to the bottom dock; immersive mode hides the title/radio header by default. Setup → Overlays / attribution provides independently saved immersive mode, GPS status, battery level (where monitored), zoom, center-coordinate and distance scale controls. Map Setup → Vector thickness cycles persistent 1/2/3 px road and trail strokes (default 2); street labels use directional/suffix abbreviations, earlier zoom eligibility, and collision-aware placement. Existing vector packs with names need no re-export. The Wi-Fi portal includes an **Offline maps** browser viewer for the same vector package; it does not expose GPS or personal waypoints.

Tap the existing Map icon on Home. The viewer opens north-up with the last saved view and the chosen map layer. Drag with one finger to pan. Spread two fingers to zoom in or pinch them together to zoom out; zoom advances in discrete map levels around the gesture midpoint. The larger + and − controls provide an alternative. Use the bottom toolbar:

| Control | Action |
| --- | --- |
| Home | Return to the main library screen |
| GPS | Receiver on/off, fix status, satellites used, latitude, longitude, altitude, speed, course while moving, HDOP and a manual location-sharing action |
| Center | Center on a fresh GPS fix and enable following. Without a fix, opens GPS status. Dragging or pinching the map disables following. |
| Points | Mark GPS position or map center, browse eight saved waypoints, name or rename them using a keyboard and quick presets, see distance and true bearing, show a target on the map or delete it with confirmation |
| Rotate | Toggle between portrait and landscape map layout (saved). North stays up; other screens remain portrait. |
| Setup | Street/topographic layer, follow GPS, metric/imperial units, reset view, immersive mode, overlays and attribution |

The red crosshair is the map center. A blue dot indicates a fresh GPS position, green dots are saved waypoints and amber marks the selected target. Distances are straight-line distances and bearings are relative to true north; turn-by-turn routing, electronic compass, tracks, and POI search are future enhancements. GPS course is only shown while moving at 2 km/h or more. Positions and motion data expire after five seconds without fresh updates. Waypoints stay on the Pocket. To send a current GPS fix once, enable mesh, open Map > GPS and tap **Send my location to mesh**. The coordinates appear as a normal mesh chat message and can be relayed; recipients can read them even without GPS. A fresh fix is required. Sending is manual, and the phone portal does not publish location. Mesh messages are neither encrypted nor authenticated; anyone receiving them can read or impersonate a location. A queued message is not proof of delivery; check its receipt in chat.

**Map responsiveness:** the viewer renders cached tiles immediately and loads missing tiles one at a time, starting near the center, after touch input settles. The zoom number updates even while new tiles load; the buttons dim at the pack's zoom limits. Zoom changes are saved after about 500 ms of inactivity or when leaving the map. Rapid zoom taps can skip loading intermediate levels. Until the new tiles arrive the map may be partially blank. Zoom controls are now 56 pixels square on the 2.8″ and 64 pixels square on the 3.5″, with forgiving touch targets. Panning uses a 5-pixel start threshold and a 40 ms minimum redraw interval; actual speed depends on tile density. Cached vector coordinates use integer projection, line clipping skips fully visible/offscreen segments, and dense chunks have a larger bounded cache. The Max Battery CPU remains at 80 MHz. Compare cold/cached pan and zoom near the same 5,000 ft scale in Max Battery and Performance, and verify both touch controllers on hardware.

### Waypoint naming

Open **Map → Points**, mark the GPS fix or the map center, then select the saved waypoint and tap **Name / rename**. Choose Custom name or a preset, edit it if desired, and save using the keyboard. Presets group camps/shelter (CMP), water (WTR), trails (TRL), hazards (HAZ), vehicle access (VEH), emergency locations (EMG), and points of interest (POI); HOME is also available. The saved point remains local and can be renamed without changing its coordinates. This implementation is in the current modular source; confirm the workflow and persistence on both physical devices after flashing.

### Optional GPS-equipped back plate

Set **Settings → Radios / GPS → GPS crosshair icon → GPS installed** to match the back plate. The same radio page is available by tapping the status icons on the main screen. This selection persists across restarts. Existing installations default to installed for compatibility; configure it off when building a Pocket without GPS. Turning it off stops GPS reception and, if the optional switch is fitted, requests receiver power off. Turning it back on leaves GPS disabled until you enable it on the radio or GPS status page.

With GPS marked absent, the GPS switch and the map's GPS and Center shortcuts are gray and inactive. Marking a GPS position and following GPS are also unavailable; maps and map-center waypoints still work. A gray header icon alone can mean either disabled or not installed; the radio page identifies the difference.

When GPS is enabled, the GPS status page waits for valid NMEA sentences and then reports **No valid data** if none arrive. That is a diagnostic, not automatic proof that the receiver is absent: power, wiring, baud rate or receiver startup can also explain it. Receiving sentences without a position fix is shown separately as acquiring a fix. The installed setting must be changed manually when swapping back plates.

### GPS wiring (modular firmware)

The modular firmware console uses native USB CDC. GPS reception uses a board-specific UART2 input. Confirm connector markings against the board schematics in the vendor documentation for your exact board (local copies may be kept in the ignored `reference/` folder).

| Board | GPS module TX connects to | GPS module RX connects to |
| --- | --- | --- |
| 3.5″ Hosyond | IO46 on the expanded IO connector | Not connected |
| 2.8″ Hosyond | RXD0 (GPIO44) on the P2 UART connector | TXD0 (GPIO43) on the P2 UART connector |

- Connect receiver serial TX to the pin in the table, and GND to GND. Use 3.3 V-compatible UART logic and a supply voltage confirmed for the specific module and breakout. Do not infer the VCC voltage from the pin name.
- On the 2.8″ both UART wires may be connected as shown; firmware currently only consumes NMEA data and does not send GPS configuration commands. PPS is unused. The serial port listens at 9600 baud, 8N1, via UART2 remapped to the selected board pins. With an external 3.3 V supply feeding the regulated rail, the P2 5 V supply pin may not be powered; verify receiver supply separately. GPS defaults off and the selected state is saved across boots.
- Disable GPS before flashing firmware; see the upload precaution at the top of this guide. A powered receiver on the P2 UART may continue transmitting if its supply is not switched.
- Disabling GPS stops UART reception and removes the location marker. The 2.8″ modular firmware also drives GPIO2 low whenever GPS reception is stopped, including blanking in the saving profiles. GPIO2 is high while GPS reception is active. The 3.5″ uses GPIO2 for SD data and has no GPS power control.

**2.8″ GPS power switch (verified operation; likely production design):** Repurpose a BSS138 four-channel level shifter as a low-side switch. Connect LV to IO2, LV1 to system GND, and HV1 to GPS GND (remove the direct GPS ground connection). Leave HV and other channels disconnected. GPS VCC stays connected to 3.3 V and GPS TX goes to P2 GPIO44. The working build was confirmed to use no series resistor; a 4.7 kΩ resistor was previously suggested as a possible protection measure, not installed hardware. Leave GPS RX and PPS disconnected. The LV1 pull-up becomes a gate pull-down; confirm the board follows the standard circuit before use. The firmware sets GPIO2 low at boot and releases UART pins into input mode without pulls before switching off. Bench-test the GPS supply voltage, off-state current, repeated fixes and sleep/wake. The external pull-down is required for reset/deep sleep. The builder intends to retain this working BSS138 design for production, pending remaining electrical and reliability checks. A high-side switch remains an alternative if these checks identify a need.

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

Use the [desktop Map Exporter](map-exporter.md#export-color-street-maps-28-and-35-pocket) in Pocket Color mode to select a region, choose zoom levels, preview the map, and download an SD-ready street map ZIP. For topographic coverage, choose [US Topo in Pocket Color mode](map-exporter.md#export-color-topographic-maps-28-and-35-pocket) and install the exported `maps/topo` folder alongside `maps/street`. Live topo download confirmed by Aaron on December 30; hardware verification remains pending. For an alternative source, use the local map exporter environment to import an existing XYZ raster directory (PNG, JPEG or WebP, 256×256). The converter preserves data-source attribution, validates tile coordinates and converts to baseline JPEG. It does not download map data:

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

Disable GPS on the device before uploading (see the upload precaution at the top of this guide). Connect **only the intended board**, select its matching environment, and upload:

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
