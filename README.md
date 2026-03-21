# ESP32 Spirit Box

A portable, atmospheric "spirit box" device built using the ESP32-S3 and an e-Paper display. This project generates randomized phrases from a text corpus and speaks them using a ghostly whisper effect with a decaying echo.

## Hardware Components

- **Microcontroller**: Waveshare ESP32-S3 e-Paper Driver Board
- **Display**: 1.54-inch e-Paper (part of the driver board kit)
- **Audio Output**: On-board ES8311 Codec + PAM8304 Amplifier
- **Sensors**: SHTC3 Temperature/Humidity Sensor

## Features

- **Gothic UI**: Inverted black/white display with custom Victorian font.
- **Ghostly Audio**: SAM-based speech synthesis with a signature decaying echo effect.
- **Environmental Triggers**: Real-time temperature monitoring. Rapid shifts (+/- 5°F) trigger immediate phrases and a persistent "Spectral Presence" icon.
- **Battery Powered**: Optimized for portable use with the Waveshare driver board.

## Software Setup

This project is built using PlatformIO.

1.  Clone the repository.
2.  Open in VS Code with the PlatformIO extension.
3.  Upload the filesystem image (containing `corpus.txt`) to the device.
4.  Upload the firmware.

## Physical Controls

- **Sun Button**: Toggle Mute/Unmute.
- **Power Button**: Force an immediate phrase generation.

## Mandatory Safety Note

The audio power pins (GPIO 42, 46) are managed exclusively by the `AudioDriver` to prevent electrical conflicts. Do not modify the power initialization sequence in `main.cpp`.
