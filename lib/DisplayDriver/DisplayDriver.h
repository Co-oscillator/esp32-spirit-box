#ifndef DISPLAY_DRIVER_H
#define DISPLAY_DRIVER_H

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <Fonts/FreeSerif9pt7b.h>
#include <GxEPD2_BW.h>

// Pin definitions for Waveshare ESP32-S3 Driver Board (LCD/E-Paper)
// Confirmed logic: Matches common S3 Driver Board schematics (LCD connector
// usually shared or similar mapping)
// e-Paper SPI Pins (Waveshare V2 Actual)
#define EPD_DC 10
#define EPD_CS 11
#define EPD_SCK 12
#define EPD_MOSI 13
#define EPD_RST 9
#define EPD_BUSY 8

// e-Paper Power Pin
#define EPD_PWR_PIN 6
// Removing incorrect POWER_ENABLE pin completely, board is always powered.

class DisplayDriver {
public:
  DisplayDriver();
  void begin();
  void displayPhrase(const String &phrase);
  void showMuteStatus(bool isMuted);
  void showBootScreen();
  void showGhost(bool visible);

private:
  // Display selection: GxEPD2_154_D67 1.54" b/w 200x200
  // Check if D67 is the right controller (SSD1681). Waveshare V2 usually is.
  GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display;

  bool _isMuted;
  bool _showGhost;
};

// 20x20 Ghost Bitmap (Monochrome)
static const uint8_t ghost_bitmap_20x20[] PROGMEM = {
    0b00000111, 0b11110000, 0b00000000, // Row 0
    0b00011111, 0b11111100, 0b00000000, 0b00111111,
    0b11111110, 0b00000000, 0b01111111, 0b11111111,
    0b00000000, 0b01111111, 0b11111111, 0b00000000,
    0b11110000, 0b11000011, 0b00000000, // Larger Eyes (Row 5-8)
    0b11110000, 0b11000011, 0b00000000, 0b11110000,
    0b11000011, 0b00000000, 0b11110000, 0b11000011,
    0b00000000, 0b11111111, 0b11111111, 0b00000000,
    0b11111111, 0b11111111, 0b00000000, 0b11111111,
    0b11111111, 0b00000000, 0b11111111, 0b11111111,
    0b00000000, 0b11111111, 0b11111111, 0b00000000,
    0b11111111, 0b11111111, 0b00000000, 0b11111111,
    0b11111111, 0b00000000, 0b11111111, 0b11111111,
    0b00000000, 0b10110111, 0b11101101, 0b00000000, // Scalloped bottom
    0b10110111, 0b11101101, 0b00000000, 0b01001000,
    0b00010010, 0b00000000};

#endif
