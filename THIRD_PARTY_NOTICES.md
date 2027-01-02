# Third-party notices

PrepperCache Pocket original code: Copyright (c) 2026 Aaron Morris / A2ThreeD, [MIT](LICENSE).

## Pocket touchscreen firmware and portal

The experimental `pocket-next-*` targets use new application, navigation, catalog and reader code in `firmware/pocket/src/modular`. The new Markdown block parser, LCD layout and HTML renderer are original project code under MIT and do not import a Markdown or Mermaid rendering library. They share board support, gestures and graphics with the prototype. The device and phone portal also reuse the original Crisis Codex questions, answer labels and guide references from `firmware/pocket/src/triage.h` under its MIT notice. Retain the upstream notices for shared code.

The LCD prototype is adapted from [Crisis Codex (ESP32 CYD Survival Wiki)](https://github.com/everyday3d/esp32-cyd-survival-wiki), Copyright (c) 2026 Everyday3D / BoxerDawg 3D. The imported baseline is the local modified working tree based on upstream commit `41ce99ade2e6c3778623083d9e0f374f32d50379`; it includes the existing A2ThreeD Hosyond adaptations. The upstream [full MIT notice](licenses/Crisis-Codex-MIT.txt) applies to the imported software and portal. Preserve this notice with source and binary distributions.

| Component | Source / terms |
| --- | --- |
| QR Code generator | Project Nayuki; MIT notice retained in `firmware/pocket/src/qrcodegen.c` and `.h`. |
| TFT_eSPI 2.5.43 | Bodmer; [bundled license and font notices](licenses/TFT_eSPI.txt). |
| TJpg_Decoder 1.1.0 | Bodmer and ChaN; [bundled license](licenses/TJpg_Decoder.txt). |
| Arduino-ESP32 2.0.17 / ESP-IDF | Espressif and other contributors; retain applicable framework, SDK and bundled component notices when distributing binaries. See the installed platform and [Arduino-ESP32 source](https://github.com/espressif/arduino-esp32/tree/2.0.17). |
| Sarabun Thai glyph data (upstream, not enabled in the current English builds) | Sarabun Project Authors; [SIL OFL 1.1](licenses/OFL-Sarabun.txt). |
| ILI9341V register initialization | Hardware interoperability values from the supplied LCDWiki ES3C28P/ES3N28P Arduino replacement initialization file, as noted in `ili9341v_init.h`. |
| ST77922 register initialization | Hardware interoperability values from the supplied LCDWiki Arduino example, as noted in `st77922_init.h`. |

The source checkout and SD card are separate from the license for Pocket software. The local `sdcard/wiki/` and `sdcard/library/` directories contain Crisis Codex reference materials, images and manuals. They are excluded from Git pending per-item redistribution review; their original attribution and metadata are retained. The catalog identifies the 1992 US Army FM 21-76 manual as public domain. This is not an independent editorial or rights audit of the pack.

## Pocket Reader and toolkit

The Reader overlay uses CrossPoint and third-party firmware components. See [Reader firmware attribution and distribution terms](docs/custom-firmware.md). The map toolkit includes Leaflet; its license is preserved in `tools/map_tool/vendor/LEAFLET-LICENSE.txt`. The upstream projects and their dependencies retain their respective licenses.
