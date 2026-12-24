# BiliNeo

**A handheld optical prototype for neonatal jaundice screening**

University of Moratuwa, Sri Lanka · Faculty of Engineering · BM 1190 Engineering Design Project

We built BiliNeo to explore whether a low-cost handheld device could capture useful optical signals for bilirubin estimation. The prototype illuminates a surface with blue and green light in turn, measures the reflected light and displays the two readings and their difference.

> **Academic prototype for bench demonstrations only.** The display reports sensor counts. Clinical accuracy has not been established. Do not use BiliNeo for patient care.

<p align="center">
  <img src="docs/images/bilineo-front.jpg" width="235" alt="Front view of the BiliNeo prototype showing the recessed optical sensor">
  <img src="docs/images/bilineo-side.jpg" width="235" alt="Side view of the BiliNeo prototype showing its tapered head and handheld enclosure">
</p>

## What happens during a scan

An ATmega328 controls two groups of six LEDs through transistor drivers on a custom PCB. Switching the groups separately lets us compare the reflected signal under each colour using the same AS7341 multispectral sensor.

| Stage | Illumination | What the firmware records |
| --- | --- | --- |
| Blue scan | 450 nm LEDs for about 5 s | Average of the summed F2 (445 nm) and F3 (480 nm) channels |
| Pause | Both groups off for 0.5 s | No measurement |
| Green scan | 530 nm LEDs for about 5 s | Average of the summed F4 (515 nm) and F5 (555 nm) channels |
| Display | Both groups off | Blue average, green average and the signed difference on a 128 × 64 OLED |

For example, with synthetic readings of 1,200 blue counts and 1,650 green counts, the display shows a difference of **+450 counts**. The result stays on screen until the next reset or power cycle.

## Why we changed the enclosure

Our first enclosure stacked the electronics in three compartments. Heat built up inside the housing during testing. We moved the battery, charging circuit and boost converter into the handle, away from the optical head.

A separate test rig helped us investigate why too little reflected light reached the sensor. We increased the height difference between the LED tips and the sensor head by 2 mm. The final PETG+ enclosure uses a tapered, pyramidal light guide to control the optical path.

## Firmware

| Version | Purpose | Status |
| --- | --- | --- |
| `BiliNeo_Demo.ino` | Runs one blue and green scan per reset | Used for the project demonstration |
| `BiliNeo_Improved.ino` with `OpticalScan.h` | Adds timeouts, saturation checks, sample counts and error messages | Compiled. Hardware checks are pending. |

To inspect the code in Arduino IDE, open the sketch for the version you want. Keep `OpticalScan.h` beside the revised sketch. Install **Adafruit AS7341**, **Adafruit GFX Library** and **Adafruit SSD1306** with their dependencies. Both sketches use Wire for I²C. Select the board and clock settings for your ATmega328 and click **Verify**.

## Calibration and limitations

Both sketches compute `green average − blue average`. The project report separately explores a logarithmic ratio, `log10(green / blue)`, and a preliminary nonlinear fit against laboratory total serum bilirubin (TSB) measurements. Neither sketch runs that model or displays a bilirubin concentration.

Ambient light, alignment and movement affected the readings. Our next bench check is to compare both firmware versions on the same fixed optical target and record the variation across repeated scans.

## Project files

| Area | Files to look for |
| --- | --- |
| Electronics | Altium schematic (`.SchDoc`) and PCB layout (`.PcbDoc`) |
| Enclosure | SOLIDWORKS part files (`.SLDPRT`) and printable models (`.stl`) |
| Code | Arduino sketches (`.ino`) and the revised acquisition header (`.h`) |
| Documentation | Project report, presentation and [prototype photos](docs/images/) |

## Team

**Bio Circuit** · Himash B.C. · Denagama M.B. · Isuru N.R.U. · Imantha B.U.A.
