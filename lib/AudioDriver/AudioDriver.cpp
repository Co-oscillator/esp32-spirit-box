#include "AudioDriver.h"
#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s.h>
#include <esp_rom_gpio.h>
#include <math.h>
#include <soc/gpio_periph.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>

// Minimal AudioOutput that writes directly to ESP-IDF I2S
// Bypasses ESP8266Audio's broken MCLK handling entirely
class RawI2SAudioOutput : public AudioOutput {
public:
  RawI2SAudioOutput() {}

  bool begin() override { return true; } // I2S already installed externally

  bool ConsumeSample(int16_t sample[2]) override {
    int16_t buf[2] = {sample[0], sample[1]};
    size_t bw;
    esp_err_t err = i2s_write(I2S_NUM_0, buf, 4, &bw, 100 / portTICK_PERIOD_MS);
    return err == ESP_OK;
  }

  bool stop() override { return true; }
  bool SetRate(int hz) override {
    hertz = hz;
    return true;
  }
  bool SetBitsPerSample(int bits) override {
    bps = bits;
    return true;
  }
  bool SetChannels(int ch) override {
    channels = ch;
    return true;
  }
  bool SetGain(float f) override {
    gainF2P6 = (int)(f * 64.0f);
    return true;
  }
};

AudioDriver::AudioDriver() {
  _sam = NULL;
  _out = NULL;
  _isMuted = false;
}

uint8_t AudioDriver::readReg(uint8_t reg) {
  Wire.beginTransmission(ES8311_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)ES8311_ADDR, (uint8_t)1);
  if (Wire.available())
    return Wire.read();
  return 0xFF;
}

void AudioDriver::writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ES8311_ADDR);
  Wire.write(reg);
  Wire.write(val);
  uint8_t err = Wire.endTransmission();
  if (err != 0) {
    Serial.printf("Audio: I2C ERR reg=0x%02X err=%d\n", reg, err);
    Wire.end();
    delay(10);
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    delay(10);
    Wire.beginTransmission(ES8311_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
  }
}

void AudioDriver::begin() {
  // === 1. Power Rails (Original Working Sequence) ===
  // These pins are managed ONLY here to prevent conflicts.
  // main.cpp does NOT touch GPIO 42 or 46.
  pinMode(AUDIO_PWR_PIN, OUTPUT);
  digitalWrite(AUDIO_PWR_PIN, LOW); // ACTIVE LOW = Audio Power ON
  delay(200);

  pinMode(PA_ENABLE_PIN, OUTPUT);
  digitalWrite(PA_ENABLE_PIN, LOW); // Amp OFF initially (prevents pop)
  delay(50);

  // === 2. I2C ===
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  delay(50);

  Wire.beginTransmission(ES8311_ADDR);
  uint8_t err = Wire.endTransmission();
  Serial.printf("Audio: ES8311 probe: %s\n", err == 0 ? "OK" : "FAIL");

  // === 3. Install I2S via ESP-IDF directly ===
  i2s_config_t i2s_cfg = {};
  i2s_cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  i2s_cfg.sample_rate = 22050;
  i2s_cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  i2s_cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  i2s_cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  i2s_cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  i2s_cfg.dma_buf_count = 8;
  i2s_cfg.dma_buf_len = 64;
  i2s_cfg.use_apll = true; // Use APLL for cleaner MCLK
  i2s_cfg.tx_desc_auto_clear = true;
  i2s_cfg.fixed_mclk = 0; // Let driver calculate from APLL
  i2s_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  i2s_cfg.bits_per_chan = I2S_BITS_PER_CHAN_DEFAULT;

  esp_err_t e = i2s_driver_install(I2S_NUM_0, &i2s_cfg, 0, NULL);
  Serial.printf("Audio: I2S install: %d (%s)\n", e,
                e == ESP_OK ? "OK" : "FAIL");

  i2s_pin_config_t pin_config = {
      .mck_io_num = I2S_MCLK, // Usually ignored by i2s_set_pin on ESP32-S3
      .bck_io_num = I2S_BCLK,
      .ws_io_num = I2S_LRCK,
      .data_out_num = I2S_DOUT,
      .data_in_num = I2S_PIN_NO_CHANGE};
  e = i2s_set_pin(I2S_NUM_0, &pin_config);
  Serial.printf("Audio: I2S pins: %d (%s)\n", e, e == ESP_OK ? "OK" : "FAIL");

// CRITICAL MCLK FIX FOR ESP32-S3:
// i2s_set_pin doesn't route MCLK properly in this ESP-IDF version.
// We manually route the I2S0 MCLK signal (CLK_OUT3, usually I2S0 MCLK) to
// GPIO 14.
#if CONFIG_IDF_TARGET_ESP32S3
  gpio_set_direction((gpio_num_t)I2S_MCLK, GPIO_MODE_OUTPUT);
  esp_rom_gpio_connect_out_signal(I2S_MCLK, I2S0_MCLK_OUT_IDX, false, false);
#endif

  e = i2s_start(I2S_NUM_0); // Explicitly start I2S
  Serial.printf("Audio: I2S start: %d (%s)\n", e, e == ESP_OK ? "OK" : "FAIL");

  i2s_zero_dma_buffer(I2S_NUM_0);
  delay(200); // Let MCLK stabilize

  // === 4. Configure ES8311 (MCLK now running) ===
  Wire.end();
  delay(10);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  delay(50);

  initES8311();

  // Full register dump for diagnostics
  Serial.println("Audio: === ES8311 Register Dump ===");
  for (uint8_t r = 0; r <= 0x45; r++) {
    uint8_t v = readReg(r);
    if (v != 0x00 && v != 0xFF) {
      Serial.printf("  0x%02X = 0x%02X\n", r, v);
    }
  }
  Serial.println("Audio: === End Dump ===");

  // === 5. Enable PA (after codec is stable) ===
  delay(50);
  digitalWrite(PA_ENABLE_PIN, HIGH);
  Serial.println("Audio: PA ON");

  // === 6. Create raw AudioOutput for ESP8266SAM ===
  _out = new RawI2SAudioOutput();
  _out->SetRate(22050);
  _out->SetBitsPerSample(16);
  _out->SetChannels(2);
  _out->SetGain(1.0);
  _out->begin();

  _sam = new ESP8266SAM();

  // Done initializing
  Serial.println("Audio: Initialization complete.");
}

void AudioDriver::dumpDiagnostics() {
  Serial.println("\nAudio: === ES8311 ON-DEMAND REGISTER DUMP ===");
  for (uint8_t r = 0; r <= 0x45; r++) {
    uint8_t v = readReg(r);
    if (v != 0x00 && v != 0xFF) {
      Serial.printf("  0x%02X = 0x%02X\n", r, v);
    }
  }
  Serial.println("Audio: === End Dump ===\n");
}

void AudioDriver::loop() {}

void AudioDriver::speak(const String &text) {
  if (_isMuted)
    return;
  Serial.println("Audio: Speaking: " + text);
  if (_sam && _out) {
    _sam->Say(_out, text.c_str());

    // --- Ghostly Echo Execution ---
    // Extract last word
    int lastSpace = text.lastIndexOf(' ');
    String lastWord = (lastSpace == -1) ? text : text.substring(lastSpace + 1);

    // Clean up punctuation for the echo
    lastWord.replace(".", "");
    lastWord.replace("!", "");
    lastWord.replace("?", "");
    lastWord.replace(",", "");

    if (lastWord.length() > 0) {
      uint8_t currentVol = readReg(0x32); // Read current setting
      uint8_t echoVol = currentVol;

      for (int i = 0; i < 10; i++) {
        delay(700);
        echoVol = (uint8_t)((float)echoVol * 0.65f);
        if (echoVol < 10)
          break; // Stop if too quiet

        writeReg(0x32, echoVol); // Set decaying volume
        _sam->Say(_out, lastWord.c_str());
      }

      writeReg(0x32, currentVol); // Restore original volume
    }
  }
}

void AudioDriver::setMute(bool muted) {
  _isMuted = muted;
  writeReg(0x31, _isMuted ? 0x60 : 0x00);
}

void AudioDriver::setVolume(uint8_t vol) {
  // vol is 0-100, hardware is 0-255
  uint8_t val = (uint8_t)map(vol, 0, 100, 0, 255);
  writeReg(0x32, val);
}

void AudioDriver::initES8311() {
  Serial.println("Audio: Initializing ES8311 codec...");

  // --- es8311_open() sequence ---
  // Enhance ES8311 I2C noise immunity
  writeReg(0x44, 0x08);
  writeReg(0x44, 0x08);

  writeReg(0x01, 0x30); // Clock manager
  writeReg(0x02, 0x00);
  writeReg(0x03, 0x10);
  writeReg(0x16, 0x24); // ADC MIC gain
  writeReg(0x04, 0x10);
  writeReg(0x05, 0x00);
  writeReg(0x0B, 0x00); // System
  writeReg(0x0C, 0x00);
  writeReg(0x10, 0x1F);
  writeReg(0x11, 0x7F);
  writeReg(0x00, 0x80); // Reset

  // Slave mode configuration (ESP32 is Master)
  uint8_t regv = readReg(0x00);
  writeReg(0x00, regv & 0xBF); // Slave mode

  // Clock source (use MCLK, not inverted)
  writeReg(0x01, 0x3F); // 0x3F: MCLK, not inverted
  writeReg(0x06, 0x00); // SCLK not inverted

  writeReg(0x13, 0x10); // System
  writeReg(0x1B, 0x0A); // ADC
  writeReg(0x1C, 0x6A); // ADC

  // Set internal reference signal (ADCL + DACR)
  writeReg(0x44, 0x58);

  // --- es8311_set_fs() sequence ---
  // Format: 16-bit Standard I2S (es8311_config_fmt &
  // es8311_set_bits_per_sample)
  writeReg(0x09, 0x0C); // DAC format
  writeReg(0x0A, 0x0C); // ADC format

  // Frequency coeffs for 22050Hz (from es8311_config_sample)
  // 5644800 MCLK, 22050 rate  // Clock Configuration for 22050Hz,
  // MCLK=5.6448MHz
  writeReg(0x01, 0x3F); // Clock manager: MCLK=true, invert=false
  writeReg(0x02, 0x00); // pre_div=1, multi=1 -> 0x00
  writeReg(0x05, 0x00); // adc_div=1, dac_div=1 -> 0x00
  writeReg(0x03, 0x10); // adc_osr=16 -> 0x10
  writeReg(0x04, 0x10); // dac_osr=16 -> 0x10
  writeReg(0x07, 0x00); // lrck_h=0 -> 0x00
  writeReg(0x08, 0xFF); // lrck_l=255 -> 0xFF (Divider = 256 for 22050Hz LRCK)
  writeReg(0x06, 0x03); // bclk_div=4 -> 0x03

  // Format: I2S, 16-bit
  writeReg(0x09,
           0x0C); // dac_iface &= ~(BITS(6)) -> ENABLE DAC! (Bit 6 = Power Down)
  writeReg(0x0A,
           0x4C); // adc_iface |= BITS(6) -> DISABLE ADC (Bit 6 = Power Down)

  writeReg(0x17, 0xBF);
  writeReg(0x0E, 0x02);
  writeReg(0x12, 0x00);
  writeReg(0x14, 0x1A);
  writeReg(0x0D, 0x01);
  writeReg(0x15, 0x40);
  writeReg(0x37, 0x08);
  writeReg(0x45, 0x00);

  // Volume & Unmute
  writeReg(0x31, 0x00); // Unmute DAC
  writeReg(0x32, 0x90); // Whisper volume (approx 56%)

  Serial.println("Audio: ES8311 done.");
}

void AudioDriver::testBeep() {
  Serial.println("Audio: Generating 880Hz test beep...");

  // We are configured for 22050Hz, 16-bit, stereo.
  // Generate a sine wave manually.
  int16_t buf[128]; // 128 * 2 bytes = 256 bytes
  size_t bw;
  int written = 0;
  int phase = 0;
  esp_err_t werr;

  // First write - log result
  for (int j = 0; j < 128; j += 2) {
    double t = (double)phase / 22050.0;
    int16_t sample = (int16_t)(sin(t * 2.0 * M_PI * 880.0) * 30000.0);
    buf[j] = sample;     // Left
    buf[j + 1] = sample; // Right
    phase++;
  }
  werr = i2s_write(I2S_NUM_0, buf, 256, &bw, 1000 / portTICK_PERIOD_MS);
  Serial.printf("Audio: i2s_write[0]: err=%d bw=%d\n", werr, bw);
  written = 128;

  // Play for about 800ms
  while (written < 22050 * 2 * 0.8) {
    for (int j = 0; j < 128; j += 2) {
      double t = (double)phase / 22050.0;
      int16_t sample = (int16_t)(sin(t * 2.0 * M_PI * 880.0) * 30000.0);
      buf[j] = sample;
      buf[j + 1] = sample;
      phase++;
    }
    i2s_write(I2S_NUM_0, buf, 256, &bw, portMAX_DELAY);
    written += 128;
  }
  memset(buf, 0, sizeof(buf));
  for (int i = 0; i < 4; i++) {
    i2s_write(I2S_NUM_0, buf, sizeof(buf), &bw, portMAX_DELAY);
  }
}
