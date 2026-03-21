#include "AudioDriver.h"
#include "DisplayDriver.h"
#include "SensorDriver.h"
#include "TextGenerator.h"
#include <Arduino.h>

TextGenerator *textGen = nullptr;
DisplayDriver *display = nullptr;
AudioDriver *audio = nullptr;
SensorDriver *sensor = nullptr;

unsigned long lastUpdate = 0;
unsigned long currentInterval = 900000; // 15 minutes default

#define SUN_BUTTON_PIN 0
#define PWR_BUTTON_PIN 18

bool isMuted = true;
bool nextUpdateShowsGhost = false;

void setup() {
  Serial.begin(115200);
  delay(3000); // Wait for USB-CDC serial to connect
  Serial.println("\n--- SPIRIT BOX ---");

  // --- Power Rails ---
  // VBAT only. Audio power (GPIO 42, 46) is managed exclusively
  // by AudioDriver::begin() to prevent pin conflicts.
  pinMode(17, OUTPUT);
  digitalWrite(17, HIGH); // VBAT - ACTIVE HIGH

  // Buttons
  pinMode(SUN_BUTTON_PIN, INPUT_PULLUP);
  pinMode(PWR_BUTTON_PIN, INPUT_PULLUP);

  // Instantiate Drivers
  textGen = new TextGenerator();
  display = new DisplayDriver();
  audio = new AudioDriver();
  sensor = new SensorDriver();

  // Audio
  Serial.println("Initializing Audio...");
  audio->begin();
  audio->setMute(isMuted); // Sync initial state (Default Mute)

  // (I2C scan removed — audio->begin() already probes ES8311)
  // Display
  Serial.println("Initializing Display...");
  display->begin();
  display->showBootScreen();

  // Text Generator
  Serial.println("Initializing Text Generator...");
  if (!textGen->begin()) {
    Serial.println("TextGen FAILED");
  } else {
    Serial.println("Text Generator OK.");
  }

  // Sensor
  Serial.println("Initializing Sensor...");
  sensor->begin();

  Serial.println("Initialization Complete.");
}

void loop() {
  static bool firstUpdateDone = false;
  bool forceUpdate = false;

  // Trigger first phrase 10 seconds after boot
  if (!firstUpdateDone && millis() > 10000) {
    firstUpdateDone = true;
    forceUpdate = true;
  }

  if (sensor) {
    SensorEvent event = sensor->update();
    if (event == EVENT_TEMP_SPIKE) {
      Serial.println("MAIN: Temp Spike! Forcing Ghost Update.");
      nextUpdateShowsGhost = true;
      forceUpdate = true;
    }
  }

  // Button polling
  static unsigned long lastSunPress = 0;
  static unsigned long lastPwrPress = 0;

  if (digitalRead(SUN_BUTTON_PIN) == LOW && millis() - lastSunPress > 400) {
    lastSunPress = millis();
    isMuted = !isMuted;
    Serial.printf("SUN BUTTON: Audio Muted = %s\n", isMuted ? "TRUE" : "FALSE");
    audio->setMute(isMuted); // Hardware sync
    display->showMuteStatus(isMuted);
  }

  if (digitalRead(PWR_BUTTON_PIN) == LOW && millis() - lastPwrPress > 500) {
    lastPwrPress = millis();
    Serial.println("PWR BUTTON: Force Update.");
    nextUpdateShowsGhost = false;
    forceUpdate = true;
  }

  if (forceUpdate || (millis() - lastUpdate > currentInterval)) {
    lastUpdate = millis();
    Serial.println("\n--- Triggering Update ---");

    String phrase = textGen->generatePhrase(1, 6);
    if (phrase.length() == 0) {
      phrase = "[Silence...]";
    }

    display->showGhost(nextUpdateShowsGhost);
    display->displayPhrase(phrase);
    nextUpdateShowsGhost = false;

    if (!isMuted) {
      audio->speak(phrase);
    }
    currentInterval = 900000;
  }

  if (audio)
    audio->loop();
}
