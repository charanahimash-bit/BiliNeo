# BiliNeo | Revised optical acquisition firmware

**Bench prototype · Hardware verification pending**

This is a proposed revision of the ATmega328 demo. It reads the optical sensor once per reset and displays a signed difference in sensor counts. It does not calculate a bilirubin concentration. Do not use it on patients or for clinical decisions.

## Open the sketch

1. Keep [BiliNeo_Improved.ino](BiliNeo_Improved.ino) and [OpticalScan.h](OpticalScan.h) together in the `BiliNeo_Improved` folder.
2. Open the sketch in Arduino IDE. Select the same ATmega328 board definition, CPU clock and bootloader settings used for the original demo.
3. Use Library Manager to install Adafruit AS7341, Adafruit GFX Library, Adafruit SSD1306 and their dependencies. The sketch requires an AVR Wire implementation with `setWireTimeout`, `getWireTimeoutFlag` and `clearWireTimeoutFlag`. If those names are missing, check the selected board and update its AVR core using Boards Manager.
4. Click **Verify**. Inspect the compiler output and memory use before uploading. The 128 × 64 OLED allocates another 1,024 bytes at runtime. A successful compile alone cannot confirm sufficient free RAM.
5. Use a fixed, non-biological optical target for bench checks. Open Serial Monitor at **115200 baud**. Reset the board to repeat a measurement.

The sketch handles setup, the OLED and serial output. The header contains LED control, sensor acquisition, validation and arithmetic.

## Original measurement and hardware settings

| Setting | Value |
| --- | --- |
| Blue driver inputs | D2, D5, D6, D9, A0, A2 |
| Green driver inputs | D3, D4, D7, D8, A1, A3 |
| Sensor | AS7341 at I²C address 0x39, ATIME 100, ASTEP 999, 128× gain |
| Display | SSD1306, 128 × 64, I²C address 0x3C |
| Order | Blue first, 500 ms pause, green second |
| Sampling | Start complete readings for about 5 seconds per colour. The last reading can finish after the window. |
| Blue average | Integer mean of F2 (445 nm) + F3 (480 nm) during blue illumination |
| Green average | Integer mean of F4 (515 nm) + F5 (555 nm) during green illumination |
| Output | Green average minus blue average, in counts |

The original team used the difference for external AI-assisted analysis against laboratory total serum bilirubin (TSB) measurements. This sketch includes no coefficients, trained model, logarithmic conversion or patient records. Keeping the same formula preserves the meaning of the input. Actual readings still need comparison with the demo because timing and rejection rules have changed.

## Reading the output

A successful scan writes two lines to Serial Monitor. For example, these synthetic values give 1,650 − 1,200 = 450 counts.

```csv
blue_avg,green_avg,green_minus_blue,blue_n,green_n
1200,1650,450,9,9
```

The last two columns count the complete readings per colour. A negative result is valid arithmetic. Two equal, nonzero averages correctly give zero.

A detected failure stops the scan, switches both LED groups off and prints an error instead of a numeric result. The OLED shows the fault if available. An example error is `ERROR,Blue,Sensor timeout`.

| Message | Check on the bench |
| --- | --- |
| OLED missing or allocation failed | Check the display address, wiring and SRAM headroom. |
| AS7341 not found or Sensor config error | Verify sensor power, I²C wiring and library selection. |
| Sensor timeout, I2C error or Incomplete frame | Check wiring and bus timing. Discard that scan. |
| Sensor saturated or Channel clipped | Check the optical setup and exposure. A saturation flag can apply to an entire sensor bank. |
| No optical signal | Check the LED drivers and the optical target. A zero average is rejected. |
| Too few samples | Check the sample count and timing. The minimum is a provisional engineering choice. |

## What changed

- Both colours share one acquisition routine. Pin arrays replace repeated pin writes. Display strings use flash memory.
- Each complete reading has a 1,500 ms polling deadline. The Wire transaction timeout is 25 ms. Each colour needs at least five complete readings. These are configurable bench settings, not clinical thresholds.
- The sketch checks the AS7341 STATUS2 ready and saturation bits in each bank, plus the selected channels for full-scale counts. A single detected fault invalidates the scan.
- The code turns off the LEDs before reporting results or faults. The timeout runs in software, so a driver that blocks internally can still delay shutdown. The Adafruit asynchronous driver does not expose every internal transfer failure. This design has no independent hardware cutoff.

## Verification checklist

The C++ logic passed 30 host simulations with stand-ins for the Arduino, sensor and display APIs. These covered signed differences, integer averaging, timer rollover, LED sequencing, failed initialisation, missing signals, incomplete readings, low sample counts, saturation and timeouts. The AVR binary and physical hardware have not been verified.

- [ ] Verify with the actual board profile and installed library versions. Record compiler, flash and SRAM information.
- [ ] On a fixed target, confirm blue then green illumination and that both groups turn off at the end.
- [ ] Compare at least five resets on each firmware version under the same conditions. Record both averages, the difference and the revised sample counts. Investigate any systematic shift before reusing prior analysis.
- [ ] Confirm OLED and serial results agree. Check that a failed scan produces no numeric result. For a missing-sensor test, disconnect and reconnect the sensor only with power off.

## Implementation references

- [AS7341 datasheet, STATUS2 and spectral data registers](https://www.mouser.com/datasheet/3/5912/1/AS7341_DS000504_3-00.pdf)
- [Adafruit AS7341 library, asynchronous reading sequence](https://github.com/adafruit/Adafruit_AS7341/blob/master/Adafruit_AS7341.cpp)
- [Arduino AVR Wire timeout API](https://github.com/arduino/ArduinoCore-avr/blob/master/libraries/Wire/src/Wire.h)
