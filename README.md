# Dexters-Jediaelnath
SafeStride | Assistant Band for the Visually Challenged | SOFC '26

# AEGIS Band - Assistive Wearable AI Guardian

An ESP32-S3 powered wearable safety band designed for people of determination (visually impaired/blind users). Integrates real-time GPS tracking, automated weather assessment, nearby safe-haven spatial queries, and voice-assisted navigation via Agora AI RTC.

# 🛡️ AEGIS Band — The AI-Powered Guardian Wearable

![Version](https://img.shields.io/badge/version-2.1.0-blue.svg)
![Platform](https://img.shields.io/badge/platform-ESP32--S3-orange.svg)
![Framework](https://img.shields.io/badge/framework-Arduino%20%7C%20FreeRTOS-00979D.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

**A production-grade, dual-core AI safety wearable designed to provide real-time spatial awareness, environmental context, and AI-driven voice guidance for people of determination (visually impaired and blind users).**

---

## 📖 Table of Contents
1. [The Problem & Our Solution](#-the-problem--our-solution)
2. [Key Features](#-key-features)
3. [Hardware Architecture](#-hardware-architecture)
4. [Software & Dual-Core Architecture](#-software--dual-core-architecture)
5. [API Integrations](#-api-integrations)
6. [Installation & Setup](#-installation--setup)
7. [Usage & UI Guide](#-usage--ui-guide)
8. [Future Roadmap](#-future-roadmap)

---

## 🎯 The Problem & Our Solution
Independent navigation for the visually impaired often relies on tools (like white canes) that only detect immediate physical obstacles. They lack macro-awareness: *Where is the nearest police station? Is a severe storm approaching? Am I walking in the right direction?*

**AEGIS Band** bridges this gap. Worn on the wrist, it acts as a constantly connected AI guardian. By merging raw hardware GPS data with cloud-based intelligence (Agora Voice AI, OpenWeather, and Overpass Safe-Places), the band dynamically guides the user using an earpiece, while a high-contrast display provides a fallback UI for low-vision users or caregivers.

---

## ✨ Key Features
* 🛰️ **Hardware-Level GPS Tracking:** True off-grid coordinate acquisition using a dedicated NEO-6M receiver.
* 🎙️ **Agora AI Voice Agent:** Real-time, bi-directional audio stream integration for conversational navigation and situational awareness.
* 🏥 **Dynamic Safe-Haven Routing:** Automatically polls OpenStreetMap to locate the nearest emergency zones (Hospitals, Police Stations, Shelters) within a 1000m radius.
* ⛈️ **Environmental Context:** Live weather polling to warn users of extreme heat, rain, or hazardous conditions.
* ⚡ **Non-Blocking RTOS Core:** Ensures UI rendering and GPS satellite locks never freeze during heavy network API calls.

---

## 🛠️ Hardware Architecture
The AEGIS firmware is meticulously mapped for the **Zhengchen / Waveshare 1.54" TFT ESP32-S3** board.

### Pinout Mapping
| Component / Function | ESP32-S3 Pin | Note |
| :--- | :--- | :--- |
| **NEO-6M GPS RX** | `Pin 4` | Hardware Serial 1 (Receives NMEA data stream) |
| **NEO-6M GPS TX** | `Pin 5` | Hardware Serial 1 (Transmits configuration) |
| **TFT Display SCLK** | `Pin 38` | Internal SPI Clock |
| **TFT Display MOSI** | `Pin 39` | Internal SPI Data (SDA) |
| **TFT Display CS** | `Pin 21` | Internal Chip Select |
| **TFT Display DC** | `Pin 45` | Internal Data/Command Control |
| **TFT Display RST** | `Pin 40` | Internal Reset |
| **TFT Backlight (BLK)**| `Pin 46` | PWM brightness control |
| **Audio I2S / Mic** | `Internal` | Handled by native board layout |

---

## 🧠 Software & Dual-Core Architecture
Single-core microcontrollers often drop GPS data when waiting for an HTTP request to finish. AEGIS solves this by strictly isolating tasks across the ESP32-S3's dual cores using **FreeRTOS**.

```text
 ┌────────────────────────────────┐       ┌────────────────────────────────┐
 │ CORE 1: Spatial Engine         │       │ CORE 0: Network & AI Agent     │
 │ (High Priority / No Blocking)  │       │ (Handles HTTP/API Latency)     │
 ├────────────────────────────────┤       ├────────────────────────────────┤
 │ ▼ Read Hardware Serial (UART)  │       │ ▼ Wi-Fi Stack Management       │
 │ ▼ Parse $GPGGA NMEA Sentences  │ ──>   │ ▼ OpenWeatherMap HTTP Polling  │
 │ ▼ Calculate Drift Vectors      │ Mutex │ ▼ Overpass API (Safe Havens)   │
 │ ▼ Update Thread-Safe State     │ ──>   │ ▼ Agora AI Voice Agent Stream  │
 └────────────────────────────────┘       └────────────────────────────────┘
## 🌐 5. API Integrations

The AEGIS Band relies on a robust network of external APIs, securely polled on FreeRTOS Core 0 to prevent hardware interruptions. 

### 1. OpenWeatherMap API
* **Purpose:** Provides live environmental context to warn visually impaired users of extreme weather (e.g., severe heat, approaching storms) before they leave a safe area.
* **Endpoint:** `GET http://api.openweathermap.org/data/2.5/weather`
* **Data Handling:** The ESP32 parses the incoming JSON payload using `ArduinoJson`, extracting the `temp` float and `weather[0].main` string. 
* **Fallback:** If the API fails or Wi-Fi drops, the system falls back to a cached default state to prevent the UI from crashing.

### 2. Agora RTC Voice SDK
* **Purpose:** Powers the bi-directional "AI Guardian" voice agent.
* **Implementation:** Instead of rendering text on a screen (which visually impaired users cannot read), the system streams spatial data to an Agora channel. The AI agent processes the coordinates and streams Voice/TTS guidance back to the user's earpiece in real time.

---

## 🚀 6. Installation & Setup

### Part 1: Hardware Wiring
If you are assembling the prototype from scratch, wire the NEO-6M GPS to the ESP32-S3 as follows:
* **VCC** ➔ 3.3V (or 5V depending on your specific NEO-6M module)
* **GND** ➔ GND
* **TX** ➔ ESP32 Pin 4 (Hardware Serial RX)
* **RX** ➔ ESP32 Pin 5 (Hardware Serial TX)

### Part 2: Software Environment
1. Download and install [Arduino IDE 2.x](https://www.arduino.cc/en/software).
2. Go to **File > Preferences** and add the Espressif boards URL:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Go to **Tools > Board > Boards Manager**, search for `esp32` by Espressif Systems, and install it.
4. Select your board: **Tools > Board > ESP32S3 Dev Module**.
5. **Crucial Settings:** Ensure `PSRAM` is set to `OPI PSRAM` if your board supports it, and set `USB CDC On Boot` to `Enabled` so you can view the Serial Monitor.

### Part 3: Library Dependencies
Open the Library Manager (`Ctrl+Shift+I`) and install exactly these versions:
* `Adafruit_GFX` (Latest)
* `Adafruit_ST7735_and_ST7789` (Latest)
* `ArduinoJson` (v6.x or v7.x)

### Part 4: Flashing the Firmware
1. Open `AEGIS_Band_Main.ino`.
2. Scroll to the `NETWORK & API CONFIGURATION` section.
3. Input your local Wi-Fi `WIFI_SSID` and `WIFI_PASS`.
4. Input your `OPENWEATHER_API_KEY` and `AGORA_APP_ID`.
5. Connect the ESP32-S3 via USB, select the correct COM port, and click **Upload**. 
   *(Note: If the upload fails, hold the physical `BOOT` button on the board while plugging it in to force Download Mode).*

---

## 📱 7. Usage & UI Guide

The system is designed to run completely headlessly (audio-only) for the primary user, but includes a **High-Contrast Diagnostic UI** for caregivers, developers, and hackathon judges.

### The Boot Sequence
When powered on, the 1.54" TFT will display a boot sequence logging the initialization of the ST7789 SPI bus, the UART GPS connection, and the Wi-Fi stack. This takes roughly 3 seconds.

### The High-Contrast Dashboard
Once booted, the screen shifts to the primary dashboard, utilizing neon colors on a pure black (`ST77XX_BLACK`) background for maximum visibility:
* **🟦 Top Bar (Blue):** Indicates the core OS is active and FreeRTOS tasks are running.
* **🟨 GPS Metrics (Yellow):** Displays raw Latitude and Longitude. Yellow is used because it is one of the last colors to fade for users with degenerative eye conditions.
* **🟩 Nearest Safe Haven (Green Box):** A prominent bounding box displaying the target emergency location (e.g., "Police Station (180m)").
* **🟪 Voice Guide (Magenta):** The bottom footer prints out the exact phrase currently being spoken to the user via the Agora voice stream.

### Serial Monitor Debugging
For developers, open the Arduino Serial Monitor at **115200 baud**. You will see tagged logs indicating which FreeRTOS core is handling which task:
* `[GPS Core 1]` - Live NMEA parsing and coordinate updates.
* `[NET Core 0]` - HTTP status codes from weather and spatial APIs.
* `[AGORA Core 0]` - Voice stream frame injections.

---

## 🗺️ 8. Future Roadmap

Our goal is to take AEGIS from a hackathon prototype to a fully manufactured medical/assistive device. Our next milestones include:

### 📡 Phase 1: True Hardware Independence
* **Cellular Integration:** Replace the Wi-Fi dependency with a **SIM7000G LTE-M / NB-IoT** module. This will allow the band to function anywhere in the world without a mobile hotspot.
* **Local LLM Fallback:** Implement a lightweight, quantized on-device NLP model (like Llama.cpp for microcontrollers) to provide basic offline routing if the cellular connection drops.

### 🦿 Phase 2: Enhanced Assistive Hardware
* **Directional Haptic Array:** Integrate 4 micro-vibration motors into the band strap. By pulsing different combinations, we can give users physical navigation cues (e.g., buzz left side = turn left) without relying purely on audio.
* **Fall Detection & SOS:** Add an **MPU6050 6-axis gyroscope/accelerometer**. If the device detects sudden impact followed by lack of movement, it will automatically route an SOS call via Agora and broadcast the user's GPS coordinates to emergency services.

### 🔋 Phase 3: Production Design
* **Battery Optimization:** Implement ESP32 deep-sleep states and lower the GPS polling rate when the user is stationary to extend battery life from hours to days.
* **Custom PCB:** Shrink the breadboard prototype into a unified, rigid-flex PCB that fits inside a sleek, weather-resistant silicone wristband.
