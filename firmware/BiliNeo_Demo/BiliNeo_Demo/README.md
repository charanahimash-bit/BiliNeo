# BiliNeo demo firmware

[BiliNeo_Demo.ino](BiliNeo_Demo.ino) is the Arduino sketch used to demonstrate the BiliNeo optical sensing prototype. It runs one scan after power-up or reset. The display holds the result until the next reset or power-off.

> **Academic prototype for bench demonstrations.** The displayed difference is in sensor counts. It has no clinical interpretation on its own. Do not use it for diagnosis or patient care.

## What the device measures

| Stage | Illumination | Signal |
| --- | --- | --- |
| Blue | Six blue LEDs | Mean of F2 (445 nm) + F3 (480 nm) over successful reads |
| Green | Six green LEDs | Mean of F4 (515 nm) + F5 (555 nm) over successful reads |
| Difference | LEDs off | Green average minus blue average |

The sketch requests about five seconds of readings for each colour, with a 500 ms pause between colours. Each average uses integer division. The OLED shows both averages and their signed difference. The serial monitor reports the difference at 115200 baud.

For example, a blue average of 1,200 counts and a green average of 1,650 counts produce a difference of **+450 counts**. These are illustrative values.

## How the team used the readings

The team recorded the green-minus-blue difference and used AI-assisted analysis outside the device to explore its relationship with laboratory total serum bilirubin (TSB) measurements. The sketch contains no fitted equation, model or conversion to bilirubin concentration. This folder contains only the demo firmware and its documentation.

## Hardware and software

| Item | Demo configuration |
| --- | --- |
| Controller | ATmega328 with the project's Arduino pin mapping |
| AS7341 multispectral sensor | I²C, ATIME 100, ASTEP 999, gain 128× |
| SSD1306 OLED | I²C address 0x3C, 128 × 64 pixels |
| Blue LED control pins | 2, 5, 6, 9, A0, A2 |
| Green LED control pins | 3, 4, 7, 8, A1, A3 |

Open the sketch in Arduino IDE. Select the board and clock settings that match the prototype. The sketch uses Wire, Adafruit AS7341, Adafruit GFX Library and Adafruit SSD1306. Install the Adafruit libraries and their dependencies through Library Manager. Use **Verify** to compile before running a bench test.

## Known limitations of the demo

- A colour with no successful reads returns zero. The display can still report a completed scan.
- The sketch does not flag sensor saturation or subtract a dark reading.
- The five-second loop checks time between sensor calls. If a call stalls, the LEDs can stay on. Use a supervised bench setup.
