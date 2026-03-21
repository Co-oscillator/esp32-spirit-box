#include "SensorDriver.h"

SensorDriver::SensorDriver() {
  _lastTempRead = 0;
  _nextRandomTrigger = 0;
  _tempIndex = 0;
  for (int i = 0; i < 3; i++)
    _tempHistory[i] = 0.0;

  _lastBtnTriggerState = HIGH; // Pullup
  _lastBtnMuteState = HIGH;
  _debounceTime = 0;
  for (int i = 0; i < 3; i++)
    _tempHistory[i] = -999.0; // Clear indicator
}

void SensorDriver::begin() {
  // SHTC3 uses Wire (I2C)
  // Wire.begin() is called in AudioDriver, but we can call it here too or
  // assume initialized. Better safely check or call Wire.begin() if not
  // started. For now assume shared Wire.

  if (_sensor.begin() != SHTC3_Status_Nominal) {
    Serial.println("SensorDriver: SHTC3 Sensor not found!");
  } else {
    Serial.println("SensorDriver: SHTC3 Sensor found and initialized.");
  }

  pinMode(BTN_TRIGGER_PIN, INPUT_PULLUP);
  pinMode(BTN_MUTE_PIN, INPUT_PULLUP);

  // Initial random trigger
  _nextRandomTrigger =
      millis() + random(10 * 60 * 1000, 60 * 60 * 1000); // 10-60 mins for first
}

SensorEvent SensorDriver::update() {
  unsigned long currentMillis = millis();
  SensorEvent event = EVENT_NONE;

  // 1. Check Buttons (Simple Debounce)
  if (currentMillis - _debounceTime > 200) {
    int readingTrigger = digitalRead(BTN_TRIGGER_PIN);
    if (readingTrigger == LOW && _lastBtnTriggerState == HIGH) {
      _debounceTime = currentMillis;
      event = EVENT_BUTTON_TRIGGER;
    }
    _lastBtnTriggerState = readingTrigger;

    int readingMute = digitalRead(BTN_MUTE_PIN);
    if (readingMute == LOW && _lastBtnMuteState == HIGH) {
      _debounceTime = currentMillis;
      event = EVENT_MUTE_TOGGLE;
    }
    _lastBtnMuteState = readingMute;
  }

  if (event != EVENT_NONE)
    return event;

  // 2. Check Random Timer
  if (currentMillis >= _nextRandomTrigger) {
    // Schedule next (avg 1 hour -> 30 to 90 mins)
    _nextRandomTrigger = currentMillis + random(30 * 60 * 1000, 90 * 60 * 1000);
    return EVENT_TIMER;
  }

  // 3. Check Temperature (Once per minute)
  if (currentMillis - _lastTempRead >= 60000) {
    _lastTempRead = currentMillis;
    _sensor.update();
    if (_sensor.lastStatus == SHTC3_Status_Nominal) {
      float currentTemp =
          _sensor.toDegF(); // Use degF if available, else convert

      // Store in history
      _tempHistory[_tempIndex] = currentTemp;
      _tempIndex = (_tempIndex + 1) % 3;

      // Check delta
      // Compare current with T-2 (index + 1 % 3)
      float oldTemp = _tempHistory[_tempIndex];

      // Delta > 5.0 F triggers event
      if (oldTemp != 0.0 && abs(currentTemp - oldTemp) > 5.0) {
        Serial.printf("SensorDriver: Temp Spike Detected! %.2f -> %.2f\n",
                      oldTemp, currentTemp);
        return EVENT_TEMP_SPIKE;
      }
    }
  }

  return EVENT_NONE;
}

float SensorDriver::getTemperature() {
  _sensor.update();
  float t = _sensor.toDegF();
  Serial.printf("SensorDriver: Raw Temp = %.2f F\n", t);
  return t;
}
