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
