<!--
PrepperCache Pocket
Copyright (c) 2027 Aaron Morris / A2ThreeD.
Version and release information: firmware/pocket/src/project_info.h
License terms: LICENSE
SPDX-License-Identifier: MIT
-->

# PrepperCache Pocket hardware reference and roadmap

**Last updated January 1, 2027 · Working hardware reference, not a production specification**

This is the central reference for the touchscreen Pocket hardware: the current
prototype configurations, component inventory, important electrical interfaces,
and proposed hardware changes. Firmware versions are tracked independently of
hardware revisions. The e-ink Pocket Reader is covered in the [Reader guide](reader-guide.md).

- [2.8-inch AA build guide and priced bill of materials](build/index.html) — purchasing, quantities, part links, printing and assembly.
- [Power measurements and test methodology](power/README.md) · [runtime dashboard](power/index.html).
- [Firmware and setup](pocket-firmware.md) · [feature tracker and verification](product-roadmap.md).
- Vendor schematics and board documentation are in the local `reference/` directory, which is not distributed in the public repository.

## Current hardware

The 2.8-inch AA configuration is the current compact, low-power prototype.
The 3.5-inch touchscreen is the larger configuration; board support exists for both.
Not every listed enclosure component has completed fit testing.

**Flash capacity verification (January 1, 2027):** Aaron identified a chip marked
`25VQ128DSJG` on a physical board (display size not specified). This matches
the Zbit ZB25VQ128D 128-Mbit serial flash family, providing 16 MiB
(16,777,216 bytes), with 4 KiB erase sectors. See the
[manufacturer datasheet](https://www.zbitsemi.com/upload/file/20220704/20220704134119_30794.pdf).
This supports the modular [16 MiB partition layout](pocket-firmware.md#16-mib-modular-flash-layout)
on that board. Confirm each other board independently, check the electronic
flash ID and back up before the first partition-changing upload. This is a
component-marking verification, not a completed flash migration or boot test.


| Subsystem | 2.8-inch Pocket | 3.5-inch Pocket |
| --- | --- | --- |
| Main board | Hosyond ES3C28P ESP32-S3 capacitive LCD, 240 × 320 | Hosyond ESP32-S3 capacitive LCD, 320 × 480 |
| Display / touch | ILI9341V / FT6336G | ST77922 / ST7123 |
| Firmware target | `pocket-next-28` | `pocket-next-35` |
| Storage | Onboard microSD slot; FAT32 content and maps | Same |
| Power | Two series AA cells and external 3.3 V buck-boost; original Li-ion configuration also supported by firmware | Onboard Li-ion power path; 3000 mAh pack planned for enclosure |
| GPS | Optional ATGM336H, P2 UART, GPIO2-controlled external switch | Optional ATGM336H, RX on GPIO46; no GPS power switch configured |
| Controls | Capacitive touchscreen, physical main power switch | Capacitive touchscreen, physical main power switch design |
| Sleep | Screen blanking, light/deep sleep and touch wake implemented | Screen blanking; MCU sleep not implemented on this profile |
| Battery indication | Onboard Li-ion ADC; hidden in AA modes | Onboard Li-ion ADC |
| Audio / RGB | Onboard circuitry; reported unavailable with AA rail bypass | Onboard circuitry; rear speaker mount in enclosure design |
| Communications | Wi-Fi, ESP-NOW mesh, optional BLE keyboard | Same |

GPS reception and mesh discovery have been observed on both boards. The builder
has confirmed satisfactory AA operation and power management, but electrical
isolation and release validation remain open. See the
[hardware verification record](product-roadmap.md#hardware-verification).

### Component inventory

Quantities refer to one unit unless noted. The priced AA BOM is the purchasing
reference; this inventory does not duplicate prices or supplier links.

| Part | Quantity | Configuration / notes |
| --- | ---: | --- |
| ESP32-S3 capacitive display board | 1 | Choose the appropriate 2.8- or 3.5-inch board |
| microSD card | 1 | Capacity based on content and maps |
| ATGM336H GPS module and ceramic antenna | 0–1 | GPS-equipped back plate; PCB approx. 14 × 16 × 5.4 mm; antenna approx. 18.9 × 6 × 6.4 mm |
| BSS138 level-shifter module | 0–1 | Repurposed GPS low-side switch on 2.8-inch AA prototype; builder verified initial operation; electrical validation pending |
| EC Buying XL63802 buck-boost module | 1 | AA configuration; 3.3 V output, module envelope 26.10 × 13 × 3.35 mm |
| AA cells and contacts | 2 cells, 1 contact set | Two matched AA cells in series; alkaline, NiMH or primary lithium supported as settings |
| MakerFocus 3000 mAh Li-ion pack (103665) | 1 | Alternative Li-ion enclosure design; nominal package 65 × 36 × 10.5 mm; fit/connector validation pending |
| SS12F15-family latching slide switch | 1 | Physical main power switch, selected form factor SS12F15VG6 |
| Rear speaker | 1 | 3.5-inch design; supplied speaker approximately 40.25 × 28 × 10 mm |
| M3 × 6 mm countersunk screws | 6 | Current 2.8-inch AA case: four display, two battery door |
| M3 socket-head screws | 4 | Current 2.8-inch AA case halves; length 12 or 20 mm still to be confirmed |
| M3 × D5 × L4 heat-set inserts | 10 | Current 2.8-inch AA case |
| Printed rigid enclosure parts | 1 set | Front/rear shells, optional GPS cover, battery door and AA holder; current AA slicer estimate 91.29 g |
| Flexible TPU port covers | 2 | USB and microSD; current AA estimate 1.28 g |
| Hookup wire, connectors, insulation and assembly consumables | As needed | Final wiring and connector specification pending |

The AA enclosure uses a separate battery compartment, external battery access,
a recessed screen and guarded slide switch. The 3.5-inch design accommodates a
rear-facing speaker. Future interchangeable rear plates should support optional
GPS and alternative power configurations without changing the basic touchscreen
experience. Maintain easy printing, serviceability and comfortable hand grip.

### Existing electrical interfaces

These are current firmware assignments, not a proposed wiring diagram. Check
the exact board schematic and connector supply before attaching new peripherals.

| Signal / interface | 2.8-inch | 3.5-inch |
| --- | --- | --- |
| Touch I²C SDA / SCL | GPIO16 / GPIO15 | GPIO38 / GPIO39 |
| Touch interrupt | GPIO17 (RTC-capable) | GPIO33 |
| GPS serial receive (ESP32 RX) | GPIO44 (P2 UART) | GPIO46 |
| GPS switch control | GPIO2 | Not assigned; GPIO2 used by SD |
| Existing battery ADC | GPIO9 (Li-ion divider) | GPIO8 (Li-ion divider) |
| Expansion considerations | IO2/IO3/IO14/IO21 header; IO2 already used for GPS | Verify free GPIOs against display, SD, touch, serial and audio assignments |

Source: [firmware board configuration](../firmware/pocket/src/config.h), vendor
schematic notes in the [firmware guide](pocket-firmware.md), and builder observations.
GPIOs on a connector are not necessarily available for every function. In
particular, confirm boot-strapping, analog capability and wake support when
selecting pins. The 2.8-inch GPS UART connection may interfere with flashing;
disable GPS before uploading.

### Known power limitations

- AA operation bypasses the normal battery/charger path and feeds one 3.3 V
  domain. The existing battery ADC does not measure the upstream AA pack.
- The 5 V domain and associated audio/RGB functions cannot be assumed powered.
- USB isolation/backfeed behavior and the GPS power-switch circuit still need
  validation. The current build guide is not a released wiring specification.
- The existing charge-status icon proposal requires an actual status signal,
  not an inference from battery voltage.

Track these in the [AA prototype power issues](product-roadmap.md#aa-prototype-power-issues).

## Proposed next hardware revision

All three additions below were requested by Aaron on January 1, 2027. They
are proposed changes, not installed hardware, and no board revision number,
component purchase or final pin assignment has been committed.

| ID | Proposed change | Purpose | Status |
| --- | --- | --- | --- |
| HW-NEXT-01 | Battery-backed RTC over I²C | Keep real date/time without GPS, Wi-Fi or the main batteries | Considering |
| HW-NEXT-02 | Front physical buttons | Navigation, application controls, gameplay and possible low-power wake | Considering |
| HW-NEXT-03 | AA battery monitoring | Restore meaningful battery voltage, low-battery warning and estimated remaining charge in AA mode | Considering |

### HW-NEXT-01 — Real-time clock

**Goal:** provide offline timekeeping that remains available after the main
power switch is turned off or the AA cells are replaced.

- Use an I²C RTC (SDA/SCL), not the I²S digital-audio interface. Evaluate
  sharing the existing touch I²C bus rather than consuming two more GPIOs.
- Candidate modules: DS3231 (accuracy-focused) and RV-3028-C7
  (low-power-focused). Select only after reviewing board/module supply,
  backup-cell circuitry, address conflicts, pull-ups, size and current.
- Firmware: optional hardware detection/configuration, manual date/time
  setting, valid-time tracking, boot-time clock restoration and GPS time
  synchronization when available. Store UTC internally; apply local display
  settings separately. Enable meaningful timestamps for notes and messages.
- Verify clock retention with main power removed, backup-cell compatibility,
  drift, touch responsiveness, bus recovery, and incremental sleep current.
  An optional alarm output for timed wake may be evaluated separately.

### HW-NEXT-02 — Front physical controls

**Goal:** make Pocket usable without relying on the touchscreen for common
actions, including reading, menus, applications and games.

- Candidate layout: four directional inputs (D-pad or four buttons) plus
  Select/A and Back/B. Number, placement and labels remain open; a smaller
  layout may suit the 2.8-inch enclosure.
- Use dedicated GPIOs if sufficient, or evaluate a low-power I²C GPIO expander
  with an interrupt line. A shared bus can reduce the number of additional
  ESP32 pins needed. Select an expander and wake strategy together rather
  than assuming that I²C traffic itself can wake a sleeping MCU.
- Provide a common firmware input interface for touch, buttons and BLE.
  Support menu focus, select/back, article page turns, map controls, Snake
  directions and Mine Finder selection/flagging. Define debounce, repeat,
  multiple-button handling and optional wake behavior.
- Preserve the physical latching power switch and existing touchscreen
  operation on units without buttons. Evaluate wake using a suitable GPIO
  with the touch controller held in reset on the AA prototype; verify that
  the first wake press does not also activate an unintended action.
- Revise the front shell for tactile switches, caps, retention and travel;
  bench-test accessibility, glove use, comfort, print fit, sleep wake and
  responsiveness in games.

### HW-NEXT-03 — AA pack battery monitoring

**Goal:** measure the actual voltage of the two series AA cells upstream of
the 3.3 V converter, rather than the regulated rail or Li-ion battery ADC.

- Evaluate a dedicated ADC-capable GPIO and low-leakage voltage sensing
  circuit versus an external low-power I²C ADC, such as an ADS1115-based
  design. Final parts and circuit values require electrical review.
- Ensure sensing covers fresh and depleted cells across supported
  chemistries without exceeding input ratings, phantom-powering an
  unpowered MCU or adding significant standby drain. Consider switching
  the sensing circuit off between measurements if it improves standby use.
- Firmware: preserve current battery-type selection, detect/configure
  installed monitoring hardware, display raw pack voltage in About and
  restore the header gauge only with valid readings. Apply separate
  chemistry-specific estimates, load-aware smoothing and a configurable
  low-battery warning. If sensing is absent or invalid, hide the AA gauge
  as today.
- Voltage alone is an approximate state-of-charge indicator, especially
  with changing loads, temperature and relatively flat discharge curves.
  Establish actual converter cutoff and calibrate against timed discharge
  tests, with external meter readings. Do not implement charging through
  this measurement circuit.
- Benchmark awake, dim and deep-sleep current before/after integration.

## Integration and revision checklist

- [ ] Map available pins and I²C addresses for both LCD boards; validate
  bus loading and the RTC, buttons and voltage-monitoring options together.
- [ ] Select prototype parts and record dimensions, supply requirements,
  idle/backup current, supplier links and costs.
- [ ] Decide front button layout, wake interrupt and back-plate wiring;
  update the enclosure CAD and revised component inventory.
- [ ] Define optional hardware capabilities so existing devices and
  GPS-less or Li-ion variants continue to work.
- [ ] Build and bench-test each addition separately, then together;
  validate both firmware targets, sleep/wake, touch, SD, GPS, mesh and
  Bluetooth coexistence.
- [ ] Record measurements at the same supply point used in the current
  power logs; prioritize preserving AA standby life.
- [ ] Finalize revision identifiers, schematics, wiring diagrams, BOM
  and assembly instructions after design and physical validation.

Other candidate hardware improvements already tracked include actual charging
status sensing, GPS power and rail isolation improvements, and an optional
independently powered external [Meshtastic/MeshCore radio](external-mesh-integration.md).
