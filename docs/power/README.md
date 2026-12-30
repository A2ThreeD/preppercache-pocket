# Pocket power performance

Open the [power dashboard](index.html) in a web browser. It is a self-contained HTML report with profile and supply comparisons, battery runtime estimates, test coverage, a searchable measurement log, CSV export, and print styling. It runs offline by opening the file directly; no server or package installation is required.

The [measurement CSV](measurements.csv) is the canonical log. The [firmware guide](../pocket-firmware.md#power-usage-measurements) and [project roadmap](../product-roadmap.md#aa-prototype-power-issues) link here. The source retains the earlier observations, including tests whose exact supply or firmware configuration was not recorded.

## Update the report

1. Add an observation to `docs/power/measurements.csv`, recording its actual test conditions. Use mA and V, not A and mV. Leave unrecorded numeric fields empty. Do not enter zero for an unresolved or missing reading.
2. Mark a reading `preferred=yes` if it is the current representative reading for its model, supply, profile and state. When replacing one, change the earlier observation to `preferred=no`; retain it in the log. Historical observations use `era=historical` and `preferred=no`.
3. From the repository root, run:

   ```sh
   python3 tools/build_power_dashboard.py
   python3 tools/build_power_dashboard.py --check
   ```

4. Open or refresh `docs/power/index.html`. Commit the data and generated report together when saving this work to GitHub. Use **Print report** to save a PDF snapshot if desired.

The generator validates ranges, measurement IDs and preferred records, and embeds the local dataset and branding into the report. The layout and browser logic are in `tools/power_dashboard.template.html`; do not hand-edit the generated HTML. No external JavaScript, fonts or images are required.

### Measurement fields

| Field | Meaning |
| --- | --- |
| `id`, `date`, `era` | Unique observation ID, actual test date (ISO format if known), current or historical firmware era. |
| `model`, `supply`, `profile`, `state` | Board size (`2.8` / `3.5`), supply measurement point, profile and operating state. Use `Unrecorded` where applicable. |
| `min_ma`, `max_ma`, `peak_ma` | Measured steady current bounds and optional peak, in mA. For a single value enter the same minimum and maximum. |
| `battery_chemistry`, `battery_details` | Cell chemistry and specific brand, pack or condition if known. Leave empty when not recorded. |
| `voltage_v`, `brightness_pct` | Loaded voltage at the measurement point, and actual brightness percentage if known. |
| `gps`, `mesh`, `wifi`, `ble` | Observed or configured service states. Use `Unknown` when unrecorded. |
| `meter` | The measurement instrument, including its range if relevant. |
| `quality` | `reported`, `provisional`, `preliminary`, `meter_floor` or `lower_bound`. |
| `preferred` | `yes` only for the current representative observation. |
| `notes` | Test conditions, firmware version/build, battery chemistry, GPS acquisition state, meter limits or other uncertainty. |

`reported` means an observation was reported by the tester, and does not imply all test conditions are known. `provisional` marks the readings attributed to the preceding AA test but not explicitly reconfirmed. `preliminary` identifies a reading retained for context rather than comparison. Use `meter_floor` when a displayed zero or below-resolution reading does not establish zero current (enter zero only if actually displayed). `lower_bound` indicates a peak reported as above a threshold; store the threshold in `peak_ma` and leave the steady readings empty. Do not calculate power from meter-floor observations.

## Repeatable test procedure

- Test the 2.8″ AA converter input, 2.8″ USB, optional 2.8″ Li-ion, and 3.5″ USB and Li-ion configurations independently. Record firmware version, battery chemistry, loaded supply voltage, brightness, meter and enabled services. Keep the SD card and peripherals consistent.
- **AA input:** place the ammeter in series from battery positive to the converter VIN+, with the negative wire connected normally. Disconnect USB before measuring; avoid simultaneous supplies until isolation is verified. The reading includes buck-boost losses and standby consumption. For converter-only no-load testing, disconnect the converter output from the Pocket before measuring. The [TPS63802 data sheet](https://www.ti.com/lit/ds/symlink/tps63802.pdf) specifies 11 µA typical input quiescent current at its stated non-switching conditions; this is not a measurement of the complete converter module.
- **USB input:** measure through a USB meter. Keep battery charging current out of the USB-only baseline; note any simultaneous supplies or charging separately. A displayed 0.000 A is not a calibrated zero-current value.
- **Li-ion input:** measure in series with the battery and with USB disconnected. Use an appropriate current range and account for meter burden voltage or peak limits. Do not place an ammeter directly across a battery.
- Start from Home with mesh, hotspot, GPS and BLE off. Measure stable idle after boot, dimmed display where applicable, display blank with CPU awake, and supported MCU sleep states. To isolate the screen-off/CPU-awake state, temporarily disable automatic MCU sleep and record the override. Restore profile defaults for sleep timing tests. Verify touch wake.
- Record **Reading content** separately from Home idle: open an offline article or book, keep the radio settings and brightness fixed, and observe the current during representative reading and page turns. Record a steady range and any peaks separately. On December 30, a new comparative reading test with fresh alkaline AA cells and GPS, Wi-Fi, mesh and Bluetooth all off reported 70–80 mA (Max battery), 90–100 mA (Balanced), and 140–155 mA (Performance). These are now preferred for reading-runtime estimates. The earlier Max battery test is retained in the log; loaded voltage, brightness and the meter/measurement point were not independently reconfirmed for the new set. Other power sources, dimmed reading and lithium-cell discharge tests remain pending.
- Repeat feature tests at a fixed brightness and supply: GPS acquiring and tracking, mesh enabled and transmitting, Wi-Fi hotspot idle and serving a page, BLE keyboard connected, all available services enabled, and full-white flashlight. Separate steady current and peaks. On the 2.8″ GPIO2-switched model, verify GPS off-state current and reacquisition. Max battery suspends GPS on Home, so GPS-active testing with that profile uses Map or GPS status.
- Performance has no dimming or automatic MCU sleep by default. The 3.5″ firmware does not enter explicit light or deep sleep. Do not treat an unsupported state as a zero-current measurement.

## Interpretation and verification

- Compare mA only at the same measurement point and supply voltage (where practical). Input power in mW is measured V × measured mA. The dashboard shows estimated power for USB vs AA only when explicit voltage assumptions are entered, separate from the measured log.
- The battery calculator uses the selected battery-side current range and an entered usable mAh capacity. Choose an awake activity (Home idle, Reading content, or another measured scenario); reading is selected by default where measured. The dimmed field uses the dimmed idle observation until separate dimmed reading measurements are available. Two AA cells in series have the capacity of one cell and combined voltage. Estimates do not model battery chemistry, falling voltage, converter efficiency variation, or self-discharge. A missing state with nonzero usage prevents the calculation rather than silently assuming zero.
- December 30, 2026: on the 2.8″ prototype, the BSS138 GPIO2 switch left the GPS LED off at boot and lit it when GPS was enabled in Map → GPS. Max battery entered deep sleep after approximately one minute; the USB meter displayed 0.000 A and a touchscreen tap rebooted the device. Direct AA input later measured 1–2 mA in deep sleep. Balanced measured 3–4 mA; repeat both with matched settings to confirm the difference.
- The earlier USB-only supply condition and loaded voltages are unconfirmed. Aaron confirmed all current 2.8″ AA measurements used two Lowe's-brand alkaline cells and a Liumy LM2020 multimeter on the amps range because its mA range is broken. The cells were initially believed fresh but the pair later measured 2.26 V, so freshness is uncertain. Whether the voltage was measured under load is unconfirmed; do not apply it retroactively as the loaded voltage for earlier observations. Interpret the 1–2 mA and 3–4 mA sleep ranges as approximate low-current amp-range observations; repeat with a suitable mA/µA instrument if more precision is needed. Later Balanced/Performance readings are provisionally assigned to the preceding AA converter-input test. Balanced dimmed current was confirmed as 71 mA; an incomplete Max battery entry of `0` did not specify units or state and is not used as another reading.
- The historical 2.8″ readings were taken during the soft-power experiment, before the current firmware. Earlier 3.5″ readings were made at the recorded brightness levels, but the supply measurement point and physical GPS power state were not recorded. They are not controlled comparisons with current firmware.

### AA capacity presets

The calculator selects an editable usable capacity based on the AA chemistry. These are planning assumptions, rounded from representative manufacturer specifications rather than chemistry-specific runtime tests on Pocket. The measured battery-side current data is held constant when switching chemistry; an actual discharge test is needed for a more accurate result.

| Chemistry | Default usable capacity | Reference |
| --- | ---: | --- |
| Alkaline | 2,000 mAh | [Energizer E91](https://data.energizer.com/pdfs/E91NA0426.pdf) lists approximately 2,600 mAh at 100 mA and 2,100 mAh at 250 mA under its test conditions. |
| NiMH rechargeable | 2,000 mAh | [Panasonic eneloop AA](https://www.panasonic.com/global/energy/products/eneloop/en/lineup/eneloop.html) lists 2,000 mAh typical and 1,900 mAh minimum. |
| Primary lithium (Li-FeS₂) | 3,500 mAh | [Energizer L91](https://data.energizer.com/pdfs/lithiumintrinsicsafety.pdf) lists about 3,500 mAh at 100 mA to 1.0 V. The builder selected 3,500 mAh as the planning preset, below the reported new-cell results for Energizer and EBL in the [Project Farm comparison](https://www.youtube.com/watch?v=3Vg2ZGJ4oNk). Pocket discharge testing remains pending. |
| Carbon-zinc | 800 mAh | [Eveready 1215](https://data.energizer.com/pdfs/1215.pdf) lists 1,100 mAh at 25 mA to 0.8 V; [Hengwei R6](https://www.hwbattery.com/en/carbon-zinc-battery-43.html) lists 800 mAh under an intermittent resistance-load test. Higher loads can reduce usable capacity substantially. |

The primary lithium preset refers to 1.5 V AA cells; it is distinct from rechargeable 3.6–3.7 V Li-ion cells. The capacity field remains editable for the installed cells, and the AA selector is hidden for Li-ion battery configurations.

Original project documentation: Copyright (c) 2026 Aaron Morris / A2ThreeD; MIT.
