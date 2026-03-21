#include "DisplayDriver.h"
#include "VictoriaCAT18pt7b.h"
#include <driver/gpio.h>
#include <soc/gpio_reg.h>
#include <vector>

DisplayDriver::DisplayDriver()
    : display(GxEPD2_154_D67(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY)) {
  _isMuted = true;
  _showGhost = false;
}

void DisplayDriver::begin() {
  // Waveshare V2: EPD Power is ACTIVE LOW (from official board_power_bsp.cpp)
  pinMode(EPD_PWR_PIN, OUTPUT);
  digitalWrite(EPD_PWR_PIN, LOW);
  delay(100); // Give display power time to stabilize

  // Override default SPI pins for ESP32-S3
  SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
  display.init(115200, true, 10, false); // initial=true, 10ms reset
  display.setRotation(1);

  // Full clear
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_BLACK);
    yield();
  } while (display.nextPage());

  display.setTextColor(GxEPD_WHITE);
  display.setFont(&VictoriaCAT18pt7b);
  Serial.println("Display: begin() complete.");
}

void DisplayDriver::showBootScreen() {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);

    // Four corner ghosts (10,10 buffer)
    display.drawBitmap(10, 10, ghost_bitmap_20x20, 20, 20,
                       GxEPD_WHITE); // Top-Left
    display.drawBitmap(170, 10, ghost_bitmap_20x20, 20, 20,
                       GxEPD_WHITE); // Top-Right
    display.drawBitmap(10, 170, ghost_bitmap_20x20, 20, 20,
                       GxEPD_WHITE); // Bottom-Left
    display.drawBitmap(170, 170, ghost_bitmap_20x20, 20, 20,
                       GxEPD_WHITE); // Bottom-Right

    display.setFont(&VictoriaCAT18pt7b);

    // Centering Logic
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    String title = "Spirit Box";

    display.getTextBounds(title.c_str(), 0, 0, &tbx, &tby, &tbw, &tbh);

    int16_t startX = (200 - tbw) / 2;
    int16_t startY = (200 - tbh) / 2 + tbh - 10; // Vertical center adjustment

    display.setCursor(startX, startY);
    display.print(title);

    yield();
  } while (display.nextPage());
  Serial.println("Display: showBootScreen() complete.");
}

void DisplayDriver::displayPhrase(const String &phrase) {
  Serial.println("Display: displayPhrase() START: " + phrase);

  // Simple approach: just set window and draw
  display.setFullWindow();
  display.firstPage();

  const GFXfont *font = &VictoriaCAT18pt7b;
  display.setFont(font);
  display.setTextWrap(false);
  int16_t lineHeight = 36;
  int16_t maxLineWidth = 190;
  int maxLines = 5;

  std::vector<String> lines;
  String currentLine = "";
  String remaining = phrase;

  while (remaining.length() > 0) {
    int space = remaining.indexOf(' ');
    String word;
    if (space == -1) {
      word = remaining;
      remaining = "";
    } else {
      word = remaining.substring(0, space);
      remaining = remaining.substring(space + 1);
    }

    String testLine =
        currentLine + (currentLine.length() > 0 ? " " : "") + word;
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    display.getTextBounds(testLine.c_str(), 0, 0, &tbx, &tby, &tbw, &tbh);

    if (tbw > maxLineWidth) {
      if (currentLine.length() > 0) {
        lines.push_back(currentLine);
        currentLine = word;
      } else {
        lines.push_back(word);
        currentLine = "";
      }
    } else {
      currentLine = testLine;
    }
  }
  if (currentLine.length() > 0) {
    lines.push_back(currentLine);
  }

  if ((int)lines.size() > maxLines) {
    lines.resize(maxLines);
  }

  int totalTextHeight = lines.size() * lineHeight;
  int startY = (200 - totalTextHeight) / 2 + (lineHeight * 2 / 3);

  Serial.printf("Display: Drawing %d lines\n", lines.size());

  do {
    display.fillScreen(GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);

    // Temp spike ghost indicator (10,10 buffer)
    if (_showGhost) {
      display.drawBitmap(10, 10, ghost_bitmap_20x20, 20, 20, GxEPD_WHITE);
    }

    if (!_isMuted) {
      display.fillCircle(190, 10, 5, GxEPD_WHITE);
    }

    int16_t y = startY;
    for (const String &line : lines) {
      int16_t tbx, tby;
      uint16_t tbw, tbh;
      display.getTextBounds(line.c_str(), 0, 0, &tbx, &tby, &tbw, &tbh);
      int16_t x = (200 - tbw) / 2;
      display.setCursor(x, y);
      display.print(line);
      y += lineHeight;
    }
    yield();
  } while (display.nextPage());

  Serial.println("Display: displayPhrase() DONE");
}

void DisplayDriver::showMuteStatus(bool isMuted) {
  _isMuted = isMuted;
  display.setPartialWindow(180, 0, 20, 20);
  display.firstPage();
  do {
    display.fillScreen(GxEPD_BLACK);
    if (!_isMuted) {
      display.fillCircle(190, 10, 5, GxEPD_WHITE);
    }
    // Maintain ghost icon if active even during partial mute update
    if (_showGhost) {
      display.drawBitmap(0, 0, ghost_bitmap_20x20, 20, 20, GxEPD_WHITE);
    }
    yield();
  } while (display.nextPage());
}

void DisplayDriver::showGhost(bool visible) {
  _showGhost = visible;
  // Partial refresh the ghost area (10,10 buffer + 20x20 size = 30x30 window)
  display.setPartialWindow(10, 10, 20, 20);
  display.firstPage();
  do {
    display.fillScreen(GxEPD_BLACK);
    if (_showGhost) {
      display.drawBitmap(10, 10, ghost_bitmap_20x20, 20, 20, GxEPD_WHITE);
    }
    yield();
  } while (display.nextPage());
}
