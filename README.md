# PrepperCache Pocket

<img src="assets/branding/preppercache-pocket-mark.svg" alt="PrepperCache Pocket shield and open book" width="144" height="144">

PrepperCache Pocket is an offline-first handheld knowledge and map companion in the [PrepperCache ecosystem](https://github.com/A2ThreeD/PrepperCache). Its primary purpose is to make useful reference information easy to find without a network. Optional tools, location and communications capabilities can extend that foundation on supported hardware.

See the **[feature tracker and roadmap](docs/product-roadmap.md)** for current features, hardware verification and planned work across both display sizes and the phone portal. Use the [touchscreen firmware guide](docs/pocket-firmware.md) to build and test a device.

## Editions

| Edition | Hardware | Status |
| --- | --- | --- |
| **PrepperCache Pocket** | Hosyond ESP32-S3 2.8-inch and 3.5-inch capacitive touchscreen boards | Modular preview 0.2.0-dev; builder confirms keyboard, power management, AA support and mesh work well; 3.5″ GPS and regional street maps verified; detailed release checks remain |
| **PrepperCache Pocket Reader** | XTEINK X4 Classic, 4.3-inch e-ink display and physical buttons | CrossPoint-based firmware and map pilot exist; see [Reader firmware](docs/custom-firmware.md) |

The editions should share a recognizable experience, content catalog and tools where practical. They can use different firmware, document formats and interfaces to suit the hardware. Cross-device synchronization remains proposed.

## Project documentation

- [Pocket touchscreen firmware and SD-card setup](docs/pocket-firmware.md)
- [Hardware reference, current parts and next-revision roadmap](docs/hardware.md)
- [2.8-inch AA-powered hardware build guide and materials list](docs/build/index.html)
- [Power performance dashboard](docs/power/index.html) · [measurements and test methodology](docs/power/README.md)
- [Project goals, architecture, builds and ecosystem](docs/architecture.md)
- [Feature tracker, hardware checklist and roadmap](docs/product-roadmap.md)
- [External mesh integration plan — Meshtastic and MeshCore over BLE](docs/external-mesh-integration.md)
- [Reader design, content, hardware and field tests](docs/reader-guide.md)
- [Reader firmware, SD card and bench checks](docs/custom-firmware.md)
- [Pocket Toolkit and map exporter](docs/map-exporter.md)

**Current development targets:** `pocket-next-28` and `pocket-next-35`. The default PlatformIO targets still build the older prototype; explicitly select a modular target for the latest UI, waypoint and personal notes features. The modular six-icon dock includes an Applications launcher (Notes, Flashlight, Mine Finder and Snake); My notes is also available in the Library. Optional app variants can be discovered from the SD card’s `/apps` directory. BLE HID keyboard support is optional and disabled by default. See the [December 30 development checkpoint](docs/product-roadmap.md#session-checkpoint--december-30-2026) for the current verification state and next steps.

**Flashing precaution:** Disable GPS on the device before uploading firmware. GPS UART activity has been observed to interfere with flashing. See the [touchscreen firmware guide](docs/pocket-firmware.md) for the workaround.

The touchscreen PlatformIO project is in `firmware/pocket/`. The modular build embeds its portal. The prototype uses the portal and default config in `sdcard/`. The existing `firmware/src` directory remains the Reader overlay for CrossPoint. `tools/` contains content and map tooling. The source repository includes the Reader case prototypes; local generated firmware, downloaded map sources, vendor hardware reference bundles and pilot content are excluded.

## Project tracking

Update the [feature tracker](docs/product-roadmap.md#tracking-conventions) when implementing or verifying a feature. Open work is tracked in [GitHub Issues](https://github.com/A2ThreeD/preppercache-pocket/issues), starting with the [0.2.0-dev checkpoint and backlog](https://github.com/A2ThreeD/preppercache-pocket/issues/1). GitHub issue forms are provided in `.github/ISSUE_TEMPLATE/`. The main PrepperCache project is linked above; a reciprocal link and hub integration are planned, not yet implemented.

## License and content

Original software is [MIT licensed](LICENSE). The touchscreen firmware and portal are adapted from [Crisis Codex](https://github.com/everyday3d/esp32-cyd-survival-wiki), also MIT licensed. See [third-party notices](THIRD_PARTY_NOTICES.md) and [content rights](docs/architecture.md#content-and-rights). The original content pack is locally supplied; its redistribution terms are separate.
