// BiliNeo | ATmega328 optical acquisition | Bench prototype
// One scan per reset. Outputs are sensor counts. Calibration is external.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AS7341.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "OpticalScan.h"

constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint32_t BUS_TIMEOUT_US = 25000UL;
constexpr uint16_t COLOUR_GAP_MS = 500;

Adafruit_AS7341 sensor;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool displayPresent() {
  Wire.beginTransmission(OLED_ADDRESS);
  return Wire.endTransmission() == 0 && !Wire.getWireTimeoutFlag();
}

void newScreen(const __FlashStringHelper *title) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextWrap(false);
  display.setCursor(0, 0);
  display.print(title);
  display.drawFastHLine(0, 11, 128, SSD1306_WHITE);
}

void showStatus(const __FlashStringHelper *message) {
  newScreen(F("BiliNeo | Bench demo"));
  display.setCursor(0, 26);
  display.print(message);
  display.display();
}

void reportError(const __FlashStringHelper *stage, optical::Error reason) {
  optical::allOff();
  Serial.print(F("ERROR,"));
  Serial.print(stage);
  Serial.print(',');
  Serial.println(reason);
  // A bus timeout may have been on the sensor. Try the OLED once, LEDs off.
  Wire.clearWireTimeoutFlag();
  if (!displayPresent()) return;
  newScreen(F("SCAN FAILED"));
  display.setCursor(0, 19);
  display.print(stage);
  display.setCursor(0, 33);
  display.print(reason);
  display.setCursor(0, 52);
  display.print(F("Reset to retry"));
  display.display();
}

void showResult(const optical::Result &blue, const optical::Result &green) {
  const int32_t diff = optical::difference(blue, green);
  newScreen(F("BiliNeo | Counts"));
  display.setCursor(0, 16);
  display.print(F("Blue  "));
  display.print(blue.average);
  display.setCursor(0, 28);
  display.print(F("Green "));
  display.print(green.average);
  display.setCursor(0, 47);
  display.print(F("G-B"));
  display.setCursor(32, 42);
  display.setTextSize(2);
  display.print(diff);
  display.display();

  Serial.println(F("blue_avg,green_avg,green_minus_blue,blue_n,green_n"));
  Serial.print(blue.average);
  Serial.print(',');
  Serial.print(green.average);
  Serial.print(',');
  Serial.print(diff);
  Serial.print(',');
  Serial.print(blue.count);
  Serial.print(',');
  Serial.println(green.count);
}

void setup() {
  optical::initPins();
  Serial.begin(115200);
  Wire.begin();
  Wire.setWireTimeout(BUS_TIMEOUT_US, true);

  if (!displayPresent() ||
      !display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false)) {
    Serial.println(F("ERROR,Startup,OLED missing or allocation failed"));
    return;
  }
  if (!sensor.begin() || Wire.getWireTimeoutFlag()) {
    reportError(F("Startup"), F("AS7341 not found"));
    return;
  }
  Wire.setWireTimeout(BUS_TIMEOUT_US, true);
  if (!sensor.setATIME(100) || !sensor.setASTEP(999) ||
      !sensor.setGain(AS7341_GAIN_128X) || Wire.getWireTimeoutFlag()) {
    reportError(F("Startup"), F("Sensor config error"));
    return;
  }

  showStatus(F("Starting scan"));
  delay(2000);
  optical::Result blue, green;
  showStatus(F("1/2  Scanning blue"));
  optical::Error error = optical::measure(sensor, optical::Colour::Blue, blue);
  if (error) {
    reportError(F("Blue"), error);
    return;
  }

  delay(COLOUR_GAP_MS);
  showStatus(F("2/2  Scanning green"));
  error = optical::measure(sensor, optical::Colour::Green, green);
  if (error) {
    reportError(F("Green"), error);
    return;
  }
  showResult(blue, green);
}

void loop() {
  // Keep the result or fault visible. Reset starts a new measurement.
}
