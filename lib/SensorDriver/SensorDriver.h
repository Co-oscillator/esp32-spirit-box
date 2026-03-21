#ifndef SENSOR_DRIVER_H
#define SENSOR_DRIVER_H

#include <Arduino.h>
#include <SparkFun_SHTC3.h>
#include <Wire.h>

enum SensorEvent {
  EVENT_NONE,
  EVENT_TIMER,
  EVENT_BUTTON_TRIGGER,
  EVENT_TEMP_SPIKE,
  EVENT_MUTE_TOGGLE
};

// Button Pins (Assuming standard generic or user defined)
// Waveshare S3 user buttons often: BOOT=0.
// E-Paper board might have others.
// Let's assume IO0 (Boot) is Trigger.
// Mute can be another available GPIO or touch if available.
// I will use user-definable macros.
#define BTN_TRIGGER_PIN 0
#define BTN_MUTE_PIN 18 // Use PWR button for mute toggle since 13 is MOSI

class SensorDriver {
public:
  SensorDriver();
  void begin();
  SensorEvent update();
  float getTemperature();

private:
  SHTC3 _sensor;
  unsigned long _lastTempRead;
  unsigned long _nextRandomTrigger;

  // Temp history for delta detection (circular buffer or just last few)
  // We need delta > 5 deg in 2 mins.
  // Read every 1 min.
  // Store last 3 readings: [T-2, T-1, T-0]
  float _tempHistory[3];
  int _tempIndex;

  // Button state
  int _lastBtnTriggerState;
  int _lastBtnMuteState;
  unsigned long _debounceTime;
};

#endif
