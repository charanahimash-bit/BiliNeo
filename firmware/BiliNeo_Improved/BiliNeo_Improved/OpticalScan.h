#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AS7341.h>

// One full AS7341 reading uses two channel banks. Keep both halves, as in
// the demonstration, even for blue where F2 and F3 share the first bank.
namespace optical {
constexpr uint8_t BLUE_PINS[]  = {2, 5, 6, 9, A0, A2};
constexpr uint8_t GREEN_PINS[] = {3, 4, 7, 8, A1, A3};
constexpr uint32_t SCAN_MS = 5000;
constexpr uint32_t FRAME_TIMEOUT_MS = 1500;
constexpr uint16_t MIN_SAMPLES = 5;  // Bench guard, not a statistical threshold.

enum class Colour { Blue, Green };
struct Result {
  uint32_t average = 0;
  uint16_t count = 0;
};

using Error = const __FlashStringHelper*;  // nullptr means success.

template <size_t N>
inline void drive(const uint8_t (&pins)[N], uint8_t level) {
  for (uint8_t pin : pins) digitalWrite(pin, level);
}

inline void allOff() {
  drive(BLUE_PINS, LOW);
  drive(GREEN_PINS, LOW);
}

inline void initPins() {
  allOff();  // Set the output latches low before switching to output mode.
  for (uint8_t pin : BLUE_PINS) pinMode(pin, OUTPUT);
  for (uint8_t pin : GREEN_PINS) pinMode(pin, OUTPUT);
}

inline uint32_t elapsed(uint32_t start) {
  return static_cast<uint32_t>(millis()) - start;  // Also works across wraparound.
}

// AS7341 STATUS2, datasheet DS000504. Check the address and transfer length
// so that a missing sensor is distinct from a legitimate zero-valued channel.
inline bool readStatus(uint8_t &status) {
  constexpr uint8_t address = AS7341_I2CADDR_DEFAULT;
  Wire.beginTransmission(address);
  Wire.write(AS7341_STATUS2);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(address, uint8_t(1)) != 1) return false;
  const int value = Wire.read();
  if (value < 0 || Wire.getWireTimeoutFlag()) return false;
  status = static_cast<uint8_t>(value);
  return true;
}

inline Error readFrame(Adafruit_AS7341 &sensor, Colour colour, uint32_t &sum) {
  constexpr uint8_t READY = 1u << 6;
  constexpr uint8_t SATURATION = (1u << 4) | (1u << 3);
  const uint32_t start = millis();
  if (!sensor.startReading()) return F("Start failed");

  // The Adafruit driver changes banks on the first ready event and finishes
  // on the second. Check both banks for saturation before advancing the driver.
  for (uint8_t bank = 0; bank < 2; ++bank) {
    while (true) {
      if (elapsed(start) >= FRAME_TIMEOUT_MS) return F("Sensor timeout");
      uint8_t status = 0;
      if (!readStatus(status)) return F("Sensor I2C error");
      if (status & READY) {
        if (status & SATURATION) return F("Sensor saturated");
        break;
      }
      delay(2);
    }
    const bool complete = sensor.checkReadingProgress();
    if (Wire.getWireTimeoutFlag()) return F("I2C timeout");
    if (elapsed(start) >= FRAME_TIMEOUT_MS) return F("Sensor timeout");
    if (complete != (bank == 1)) return F("Incomplete frame");
  }

  const bool blue = colour == Colour::Blue;
  const uint16_t first = sensor.getChannel(
      blue ? AS7341_CHANNEL_445nm_F2 : AS7341_CHANNEL_515nm_F4);
  const uint16_t second = sensor.getChannel(
      blue ? AS7341_CHANNEL_480nm_F3 : AS7341_CHANNEL_555nm_F5);
  if (first == UINT16_MAX || second == UINT16_MAX) return F("Channel clipped");
  sum = static_cast<uint32_t>(first) + second;  // Widen before adding on AVR.
  return nullptr;
}

inline Error measure(Adafruit_AS7341 &sensor, Colour colour, Result &result) {
  result = Result{};
  allOff();
  if (Wire.getWireTimeoutFlag()) return F("I2C timeout");

  if (colour == Colour::Blue) drive(BLUE_PINS, HIGH);
  else drive(GREEN_PINS, HIGH);

  Error error = nullptr;
  uint32_t total = 0;
  const uint32_t start = millis();
  // A frame started inside the window may finish just after it.
  while (elapsed(start) < SCAN_MS) {
    uint32_t sample = 0;
    error = readFrame(sensor, colour, sample);
    if (error) break;
    if (total > UINT32_MAX - sample || result.count == UINT16_MAX) {
      error = F("Counter overflow");
      break;
    }
    total += sample;
    ++result.count;
  }

  // Every exit after switching on a bank passes this point before display I/O.
  allOff();
  const bool stopped = sensor.enableSpectralMeasurement(false);
  if (error) return error;
  if (!stopped || Wire.getWireTimeoutFlag()) return F("Sensor stop error");
  if (result.count < MIN_SAMPLES) return F("Too few samples");
  result.average = total / result.count;
  if (result.average == 0) return F("No optical signal");
  return nullptr;
}

inline int32_t difference(const Result &blue, const Result &green) {
  return static_cast<int32_t>(green.average) - static_cast<int32_t>(blue.average);
}
}  // namespace optical
