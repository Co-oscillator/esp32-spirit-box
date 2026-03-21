#ifndef AUDIO_DRIVER_H
#define AUDIO_DRIVER_H

#include <Arduino.h>
#include <AudioOutput.h>
#include <ESP8266SAM.h>
#include <Wire.h>

// I2C Pins for ES8311 and Sensors
// PROBABLE PINS for Waveshare ESP32-S3 boards, but USER MUST VERIFY
#define I2C_SDA_PIN 47
#define I2C_SCL_PIN 48

// I2S Pins for ES8311
#define I2S_BCLK 15
#define I2S_LRCK 38
#define I2S_DOUT 45
#define I2S_MCLK 14

// Amplifier Enable Pin
#define PA_ENABLE_PIN 46
// Board Audio Section Power Pin
#define AUDIO_PWR_PIN 42
// Main Battery/Component Power Rail
#define VBAT_PWR_PIN 17

// ES8311 I2C Address
#define ES8311_ADDR 0x18

class AudioDriver {
public:
  AudioDriver();
  void begin();
  void loop();
  void speak(const String &text);
  void setMute(bool muted);
  void setVolume(uint8_t vol); // 0-100
  void testBeep();
  void dumpDiagnostics();

private:
  ESP8266SAM *_sam;
  AudioOutput *_out;
  bool _isMuted;

  // Low-level ES8311 configuration
  void writeReg(uint8_t reg, uint8_t val);
  uint8_t readReg(uint8_t reg);
  void initES8311();
};

#endif
