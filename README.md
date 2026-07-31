# Dexters-Jediaelnath
SafeStride | Assistant Band for the Visually Challenged | SOFC '26

# AEGIS Band - Assistive Wearable AI Guardian

An ESP32-S3 powered wearable safety band designed for people of determination (visually impaired/blind users). Integrates real-time GPS tracking, automated weather assessment, nearby safe-haven spatial queries, and voice-assisted navigation via Agora AI RTC.

## Hardware Components
- **Microcontroller**: ESP32-S3 (Dual-Core, Wi-Fi/BLE)
- **Display**: 1.54" ST7789 TFT Display (240x240 Resolution)
- **GPS Module**: NEO-6M GPS Receiver via Hardware Serial
- **Audio Output**: I2S Digital Amplifier / Built-in Speaker & Mic

## Software Architecture
- **Core 1 (FreeRTOS)**: Real-time NMEA sentence parsing & GPS spatial vector updating.
- **Core 0 (FreeRTOS)**: Wi-Fi stack, OpenWeatherMap API HTTP client, Overpass Safe-Places spatial API, and Agora AI Voice Agent audio streaming.

## Required Arduino Libraries
1. `Adafruit GFX Library`
2. `Adafruit ST7735 and ST7789 Library`
3. `ArduinoJson` (v6.x or higher)
