# PrepperCache Pocket

<img src="assets/branding/preppercache-pocket-mark.svg" alt="PrepperCache Pocket shield and open book" width="144" height="144">

PrepperCache Pocket is an offline-first handheld knowledge and map companion in the [PrepperCache ecosystem](https://github.com/A2ThreeD/PrepperCache). Its primary purpose is to make useful reference information easy to find without a network. Optional tools, location and communications capabilities can extend that foundation on supported hardware.

## Editions

| Edition | Hardware | Status |
| --- | --- | --- |
| **PrepperCache Pocket** | ESP32-S3 color capacitive touchscreen boards; the 2.8-inch board is the initial target | Planned; existing LCD work has not yet been incorporated into this checkout |
| **PrepperCache Pocket Reader** | XTEINK X4 Classic, 4.3-inch e-ink display and physical buttons | CrossPoint-based firmware and map pilot exist; see [Reader firmware](docs/custom-firmware.md) |

The editions should share a recognizable experience, content catalog and tools where practical. They can use different firmware, document formats and interfaces to suit the hardware. Neither the new LCD edition nor proposed cross-device synchronization is implemented by this reorganization.

## Project documentation

- [Project goals, architecture, builds and ecosystem](docs/architecture.md)
- [Roadmap and enhancement backlog](docs/product-roadmap.md)
- [Reader design, content, hardware and field tests](docs/reader-guide.md)
- [Reader firmware, SD card and bench checks](docs/custom-firmware.md)
- [Pocket Toolkit and map exporter](docs/map-exporter.md)

The existing `firmware/src` directory is the Reader overlay for CrossPoint. `tools/` contains current Reader content and map tooling. These paths are intentionally unchanged while the LCD code and shared interfaces are evaluated. The source repository includes the Reader case prototypes; local generated firmware, downloaded map sources and pilot content are excluded.

## Project tracking

The [product roadmap](docs/product-roadmap.md) tracks proposed work and dependencies. GitHub issue forms are provided in `.github/ISSUE_TEMPLATE/`. The main PrepperCache project is linked above; a reciprocal link and hub integration are planned, not yet implemented.

## License and content

Original project software is covered by [LICENSE](LICENSE). CrossPoint, its dependencies, and third-party assets and content retain their own terms. Crisis Codex is a design reference under evaluation; no permission to redistribute its content is assumed. See [architecture](docs/architecture.md#content-and-rights) for the review process.
