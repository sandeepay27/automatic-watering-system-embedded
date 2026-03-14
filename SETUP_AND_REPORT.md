# Automatic Watering System - Complete Setup Guide & Project Report

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [System Architecture](#2-system-architecture)
3. [Hardware Components](#3-hardware-components)
4. [Software Architecture & Modules](#4-software-architecture--modules)
5. [Project File Structure](#5-project-file-structure)
6. [How the System Works](#6-how-the-system-works)
7. [Setup Guide (Step-by-Step)](#7-setup-guide-step-by-step)
8. [Testing Guide](#8-testing-guide)
9. [Troubleshooting](#9-troubleshooting)
10. [Feature Summary](#10-feature-summary)

---

## 1. Project Overview

The **Automated Plant Watering System** is an IoT-based embedded system that monitors soil moisture levels and automatically irrigates plants when the soil becomes dry. The system is built around the ESP8266 (NodeMCU v2) microcontroller and features:

- **Automatic irrigation** based on real-time soil moisture readings
- **Web-based dashboard** accessible from any phone/laptop on the same WiFi network
- **Telegram bot integration** for remote alerts and control from anywhere in the world
- **ThingSpeak cloud logging** for historical data visualization
- **Over-the-Air (OTA) firmware updates** for wireless code deployment
- **Non-blocking architecture** ensuring all features run simultaneously without interference

### Technology Stack

| Layer | Technology |
|-------|-----------|
| Microcontroller | ESP8266 (NodeMCU v2) |
| Language | C++ (Arduino Framework) |
| Build System | PlatformIO |
| Cloud Platform | ThingSpeak (MathWorks) |
| Messaging | Telegram Bot API |
| Web Server | ESP8266WebServer (on-device) |
| File System | LittleFS (on-device flash storage) |
| OTA Updates | ArduinoOTA |

---

## 2. System Architecture

```
                    ┌──────────────────────────────────────┐
                    │         ESP8266 (NodeMCU v2)         │
                    │                                      │
  Soil Moisture ──► │  sensor.h ──► pump_control.h ──► Relay ──► Water Pump
  Sensor (A0)       │      │                │                    │
                    │      ▼                ▼                    │
                    │  main.cpp (non-blocking loop)              │
                    │      │       │        │        │           │
                    │      ▼       ▼        ▼        ▼           │
                    │  ThingSpeak  Web    Telegram   OTA         │
                    │  Handler    Server    Bot    Handler       │
                    └──────┬───────┬────────┬────────┘
                           │       │        │
                    ───────┼───────┼────────┼──── WiFi Network
                           │       │        │
                           ▼       ▼        ▼
                      ThingSpeak  Browser  Telegram
                       Cloud    Dashboard    App
```

### Data Flow

1. **Sensor → MCU**: Analog soil moisture reading every 2 seconds
2. **MCU → Pump**: Relay activation when moisture < threshold (non-blocking, 3s default)
3. **MCU → ThingSpeak**: HTTP POST with sensor data every 16 seconds
4. **MCU ↔ Web Dashboard**: Real-time JSON API, dashboard polls every 3 seconds
5. **MCU ↔ Telegram**: HTTPS communication, bot checks messages every 60 seconds
6. **MCU ← OTA**: Wireless firmware upload from PlatformIO IDE

---

## 3. Hardware Components

| Component | Specification | Connection |
|-----------|--------------|------------|
| ESP8266 NodeMCU v2 | 80MHz, 4MB Flash, WiFi 802.11 b/g/n | USB Micro-B |
| Capacitive Soil Moisture Sensor | Analog output, 0-1023 ADC range | A0 (Analog) |
| Relay Module | 5V, Active LOW trigger | D1 (GPIO5) |
| DC Water Pump | 3-6V DC mini submersible | Connected via Relay |
| Power Supply | 5V USB or external adapter | USB / VIN |

### Wiring Diagram

```
ESP8266 NodeMCU v2
┌─────────────────┐
│                  │
│  A0 ◄──────────── Soil Moisture Sensor (Analog Out)
│                  │
│  D1 ──────────►── Relay Module (IN pin)
│                  │
│  3V3 ──────────►── Soil Moisture Sensor (VCC)
│                  │
│  VIN ──────────►── Relay Module (VCC - 5V)
│                  │
│  GND ──────────►── Common Ground (Sensor GND + Relay GND)
│                  │
└─────────────────┘

Relay Module
┌─────────────────┐
│  IN  ◄── D1     │
│  VCC ◄── VIN    │    ┌──────────┐
│  GND ◄── GND    │    │  Water   │
│  COM ──────────────►──│  Pump    │
│  NO  ──────────────►──│  (+/-)   │
└─────────────────┘    └──────────┘
                        (Powered by external 3-6V)
```

---

## 4. Software Architecture & Modules

The codebase is organized into **7 modular header files** and a **main orchestrator**:

### 4.1 `config.h` - Central Configuration

All configurable parameters in one file:
- WiFi credentials (SSID, password)
- ThingSpeak channel ID and API key
- Pin assignments (A0 for sensor, D1 for relay)
- Sensor calibration values (dry=850, wet=350 raw ADC)
- Default threshold (25%) and pump duration (3 seconds)
- Timing intervals (sensor: 2s, ThingSpeak: 16s, Telegram: 60s, WiFi check: 30s)
- Telegram bot token and chat ID
- OTA hostname and password

### 4.2 `sensor.h` - Soil Moisture Sensor

Two functions:
- `readRawValue()` - Returns raw ADC value (0-1023) from analog pin A0
- `readMoisturePercent()` - Converts raw value to 0-100% using calibration map:
  - Raw 850 (dry) → 0%
  - Raw 350 (wet) → 100%
  - Values are constrained to 0-100 range

### 4.3 `pump_control.h` - Non-Blocking Pump State Machine

Uses a state machine instead of blocking `delay()`:

```
State: PUMP_IDLE ──(moisture < threshold)──► PUMP_RUNNING ──(duration elapsed)──► PUMP_IDLE
```

Key functions:
- `initPump()` - Sets relay pin as OUTPUT, initially OFF (HIGH = relay off, active LOW)
- `startPump()` - Activates relay (LOW), records start time
- `updatePump()` - Called every loop iteration; checks if pump duration has elapsed and stops pump
- `stopPump()` - Deactivates relay (HIGH)
- `isPumpRunning()` / `getPumpStatus()` - Query current state
- `getSecondsSinceLastPump()` - Time tracking for dashboard and alerts
- `setPumpDuration()` / `getPumpDuration()` - Runtime duration adjustment

### 4.4 `thingspeak_handler.h` - Cloud Data Upload

- `initThingSpeak()` - Initializes ThingSpeak client connection
- `sendToThingSpeak(moisture, pumpStatus, secsSincePump, threshold)` - Sends 4 fields:
  - **Field 1**: Soil moisture percentage (0-100)
  - **Field 2**: Pump status (0=off, 1=on)
  - **Field 3**: Seconds since last pump activation
  - **Field 4**: Current moisture threshold setting

Data is sent every 16 seconds (ThingSpeak free tier requires minimum 15s between writes).

### 4.5 `web_server.h` - On-Device Web Dashboard Server

Hosts a full web server directly on the ESP8266:

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/` | GET | Serves the HTML dashboard from LittleFS flash storage |
| `/api/status` | GET | Returns JSON with all system data (moisture, pump status, threshold, uptime, WiFi RSSI, IP) |
| `/api/threshold` | POST | Changes the moisture threshold (0-100) |
| `/api/pump` | POST | Manually triggers the water pump |
| `/api/settings` | POST | Updates threshold and pump duration simultaneously |

The dashboard (`data/index.html`) features:
- **Circular SVG moisture gauge** with color coding (red <20%, orange <40%, green >=40%)
- **Real-time status cards** showing pump status, last pump time, threshold, WiFi signal
- **Interactive controls**: threshold slider, pump duration slider, manual pump button
- **System info panel**: uptime, IP address, current settings
- **Auto-refresh**: fetches `/api/status` every 3 seconds
- **Dark theme** with responsive mobile-friendly layout
- **Toast notifications** for user feedback on actions

### 4.6 `telegram_bot.h` - Telegram Bot Integration

**Automatic Alerts (system → you):**
- Boot message with IP address and dashboard URL
- Pump activation alert with moisture level and duration
- Critical moisture alert (below 10% after recent pump - soil still dry)
- WiFi reconnection notification

**Commands (you → system):**

| Command | Description |
|---------|-------------|
| `/status` | Get current moisture %, pump state, threshold, last pump time, uptime, WiFi strength |
| `/pump` | Manually trigger the water pump remotely |
| `/setthreshold N` | Change moisture threshold (0-100), e.g., `/setthreshold 30` |
| `/help` | List all available commands |

Security: Only responds to messages from the configured Chat ID.

### 4.7 `ota_handler.h` - Over-The-Air Updates

Enables wireless firmware uploads:
- Password-protected (configured in `config.h`)
- Shows upload progress on serial monitor
- Supports both sketch and filesystem updates
- ESP8266 advertises itself as `watering-system.local` on the network

### 4.8 `main.cpp` - Main Orchestrator

The main file ties all modules together with a **non-blocking cooperative loop**:

```
setup():
  1. Initialize serial (115200 baud)
  2. Initialize pump (relay pin)
  3. Connect to WiFi (with timeout)
  4. Initialize ThingSpeak client
  5. Initialize OTA handler
  6. Initialize web server + mount LittleFS
  7. Initialize Telegram bot
  8. Send boot message via Telegram

loop() - runs continuously, no delay() calls:
  1. ArduinoOTA.handle()          ← always listening for OTA uploads
  2. server.handleClient()        ← always serving web requests
  3. Every 2s: Read sensor, check if pump needed
  4. updatePump()                 ← non-blocking pump state machine
  5. Every 16s: Send data to ThingSpeak
  6. Every 60s: Check Telegram messages
  7. Every 30s: Check WiFi connection health
```

---

## 5. Project File Structure

```
automatic-watering-system-embedded/
│
├── platformio.ini                 # Build configuration + dependencies
├── README.md                      # Original project description
├── SETUP_AND_REPORT.md            # This document
│
├── src/
│   └── main.cpp                   # Main program (setup + non-blocking loop)
│
├── include/
│   ├── config.h                   # All configuration constants
│   ├── sensor.h                   # Soil moisture sensor functions
│   ├── pump_control.h             # Non-blocking pump state machine
│   ├── thingspeak_handler.h       # ThingSpeak cloud upload
│   ├── web_server.h               # Web dashboard server + REST API
│   ├── telegram_bot.h             # Telegram bot alerts + commands
│   └── ota_handler.h              # Over-the-air update handler
│
├── data/
│   └── index.html                 # Web dashboard UI (uploaded to LittleFS)
│
├── lib/                           # Custom libraries (empty)
└── test/                          # Unit tests (empty)
```

---

## 6. How the System Works

### 6.1 Startup Sequence

When the ESP8266 powers on:

1. Serial communication starts at 115200 baud
2. Relay pin (D1) is set to OUTPUT and turned OFF (HIGH)
3. WiFi connection is attempted (up to 20 seconds timeout)
4. ThingSpeak client is initialized
5. OTA handler starts listening for wireless updates
6. LittleFS filesystem is mounted (for dashboard HTML)
7. Web server starts on port 80 with all API routes
8. Telegram bot is initialized (skipped if token not configured)
9. Boot message is sent via Telegram with the device's IP address
10. Serial monitor prints the dashboard URL

### 6.2 Normal Operation Cycle

The main loop runs continuously with no blocking delays:

**Every 2 seconds:**
- Read soil moisture sensor (analog pin A0)
- Convert raw ADC value (350-850) to percentage (0-100%)
- Print reading to serial monitor
- If moisture < threshold (default 25%) AND pump is not already running:
  - Start pump (relay ON)
  - Send Telegram alert
- If moisture < 10% AND pump ran recently but soil is still dry:
  - Send critical Telegram alert

**Continuously:**
- Update pump state machine (turn off pump when duration elapses)
- Handle incoming web requests (dashboard, API calls)
- Listen for OTA firmware uploads

**Every 16 seconds:**
- Send data to ThingSpeak (moisture, pump status, seconds since pump, threshold)

**Every 60 seconds:**
- Check for new Telegram messages and respond to commands

**Every 30 seconds:**
- Verify WiFi connection, auto-reconnect if dropped

### 6.3 Web Dashboard Usage

1. Connect your phone/laptop to the **same WiFi network** as the ESP8266
2. Open a browser and navigate to the IP address shown in serial monitor (e.g., `http://192.168.1.105`)
3. The dashboard shows:
   - Live moisture gauge (updates every 3 seconds)
   - Pump status with color indicator
   - Time since last pump activation
   - Current threshold and WiFi signal strength
4. **To change threshold**: Drag the Threshold slider
5. **To change pump duration**: Drag the Pump Duration slider
6. **To manually trigger pump**: Click the "Trigger Pump Manually" button
7. System info panel shows uptime, IP, and current settings

### 6.4 Telegram Bot Usage

1. Open Telegram on your phone
2. Search for your bot (the one created via @BotFather)
3. Send `/help` to see all commands
4. Send `/status` to get current system readings
5. Send `/pump` to manually trigger the pump from anywhere
6. Send `/setthreshold 30` to change threshold to 30%
7. You will automatically receive alerts when:
   - The system boots up (with IP and dashboard URL)
   - The pump activates (with moisture level)
   - Moisture is critically low despite recent watering
   - WiFi reconnects after a disconnection

---

## 7. Setup Guide (Step-by-Step)

### Prerequisites

- **Hardware**: ESP8266 NodeMCU v2, capacitive soil moisture sensor, relay module, DC water pump, jumper wires, USB cable
- **Software**: VS Code (or Cursor IDE) with PlatformIO extension installed
- **Network**: WiFi network that both the ESP8266 and your phone/laptop can connect to

### Step 1: Clone/Copy the Project

Make sure you have the complete project folder with all files listed in Section 5.

### Step 2: Open in VS Code/Cursor

1. Open VS Code (or Cursor)
2. Make sure the **PlatformIO IDE** extension is installed
   - If not: Go to Extensions (Ctrl+Shift+X), search "PlatformIO IDE", install it
   - Restart the editor after installation
3. Open the project folder: File → Open Folder → select `automatic-watering-system-embedded`
4. Wait for PlatformIO to finish indexing (you'll see activity in the bottom status bar)

### Step 3: Verify Configuration

Open `include/config.h` and verify:

1. **WiFi credentials** (lines 6-7): Must match the WiFi network available at the testing location
   ```
   const char* WIFI_SSID = "Your_WiFi_Name";
   const char* WIFI_PASS = "Your_WiFi_Password";
   ```
   **IMPORTANT**: If testing at a different location, update these to the local WiFi network.

2. **ThingSpeak** (lines 10-11): Already configured, no changes needed.

3. **Telegram** (lines 32-33): Already configured with bot token and chat ID.

4. **Sensor calibration** (lines 18-19): If the sensor gives different readings than expected:
   - Upload the code first, open serial monitor
   - Check "Raw" values when sensor is in dry air and in water
   - Update `DRY_VALUE` and `WET_VALUE` accordingly

### Step 4: Wire the Hardware

Connect components as described in Section 3 (Wiring Diagram):

1. **Soil Moisture Sensor**:
   - VCC → 3V3
   - GND → GND
   - AOUT → A0

2. **Relay Module**:
   - VCC → VIN (5V)
   - GND → GND
   - IN → D1

3. **Water Pump**:
   - Connect through Relay's COM and NO terminals
   - Pump powered by external 3-6V supply (NOT from ESP8266)

### Step 5: Build the Firmware

1. In VS Code/Cursor, look at the **bottom toolbar** for PlatformIO icons
2. Click the **checkmark icon** (Build) or:
   - Open PlatformIO sidebar (alien icon on left)
   - Navigate to: nodemcuv2 → General → Build
3. Wait for the build to complete
4. First build will take longer (downloads dependencies: ThingSpeak, UniversalTelegramBot, ArduinoJson)
5. Verify output shows: `SUCCESS` with no errors

**If build fails**, check:
- PlatformIO extension is properly installed
- Internet connection is available (for downloading libraries)
- All files exist in the correct locations (see Section 5)

### Step 6: Upload Firmware to ESP8266

1. Connect ESP8266 to computer via USB cable
2. Click the **right-arrow icon** (Upload) in the bottom toolbar, or:
   - PlatformIO sidebar → nodemcuv2 → General → Upload
3. Wait for upload to complete (shows "SUCCESS")

**If upload fails**:
- Check USB cable (some cables are charge-only, no data)
- Check the correct COM port is detected (Device Manager → Ports)
- Try pressing the FLASH button on ESP8266 during upload
- Install CH340 or CP2102 USB driver if port not detected

### Step 7: Upload Dashboard Files to Flash Memory

This is a **separate step** from firmware upload:

1. In PlatformIO sidebar → nodemcuv2 → Platform → **Upload Filesystem Image**
2. This uploads the `data/index.html` file to the ESP8266's internal LittleFS flash storage
3. Wait for "SUCCESS"

**IMPORTANT**: You must do this step, otherwise the web dashboard will show "Dashboard file not found".

### Step 8: Open Serial Monitor

1. Click the **plug icon** (Serial Monitor) in the bottom toolbar, or:
   - PlatformIO sidebar → nodemcuv2 → General → Monitor
2. You should see output like:

```
=== Automatic Watering System ===
Connecting to WiFi.....
WiFi Connected!
IP Address: 192.168.1.105
OTA Ready
LittleFS mounted
Web server started on port 80
Telegram bot initialized
Telegram alert sent
System Started - All modules initialized
Dashboard: http://192.168.1.105
Raw: 620 | Moisture %: 46
Soil Wet -> Pump OFF
Data sent to ThingSpeak
```

3. **Note the IP address** - you need this for the web dashboard

### Step 9: Test the Web Dashboard

1. Make sure your phone/laptop is on the **same WiFi network** as the ESP8266
2. Open a web browser
3. Type the IP address from serial monitor (e.g., `http://192.168.1.105`)
4. You should see the dark-themed dashboard with:
   - Circular moisture gauge with percentage
   - Pump status card
   - Controls section with sliders
   - System info section
5. Try:
   - Moving the threshold slider → confirm serial monitor shows "Threshold updated via web: XX"
   - Clicking "Trigger Pump Manually" → confirm you hear the relay click
   - Adjusting pump duration slider

### Step 10: Test Telegram Bot

1. Open Telegram on your phone
2. When the system booted, you should have received a message like:
   ```
   🌱 Watering System Online
   IP: 192.168.1.105
   Threshold: 25%
   Dashboard: http://192.168.1.105
   ```
3. Send `/status` → should reply with current readings
4. Send `/pump` → should trigger the pump and you hear the relay click
5. Send `/setthreshold 30` → should confirm threshold changed
6. Send `/help` → should list all commands

### Step 11: Test ThingSpeak

1. Open browser and go to: `https://thingspeak.com/channels/3272861`
2. You should see charts updating with data every ~16 seconds:
   - Channel Field 1: Moisture %
   - Channel Field 2: Pump Status
   - Channel Field 3: Seconds Since Last Pump
   - Channel Field 4: Threshold

### Step 12: Test OTA (Optional, for Future Updates)

After the first USB upload, you can update wirelessly:

1. Open `platformio.ini`
2. Uncomment (remove the `;` from) these three lines:
   ```ini
   upload_protocol = espota
   upload_port = watering-system.local
   upload_flags = --auth=admin123
   ```
3. Make a small code change (e.g., change a serial print message)
4. Click Upload → it should upload wirelessly (no USB needed)
5. If `watering-system.local` doesn't resolve, use the IP address instead:
   ```ini
   upload_port = 192.168.1.105
   ```

---

## 8. Testing Guide

### Test Checklist

| # | Test | How to Verify | Expected Result |
|---|------|--------------|-----------------|
| 1 | Build | Click PlatformIO Build | SUCCESS, no errors |
| 2 | Upload firmware | Click PlatformIO Upload via USB | SUCCESS |
| 3 | Upload filesystem | PlatformIO → Upload Filesystem Image | SUCCESS |
| 4 | WiFi connection | Serial monitor | "WiFi Connected!" + IP address |
| 5 | Serial readings | Serial monitor | "Raw: XXX \| Moisture %: XX" every 2s |
| 6 | Pump auto-trigger | Put sensor in dry air | "Soil Dry -> Pump ON" in serial, relay clicks |
| 7 | Pump auto-stop | Wait 3 seconds after trigger | "Pump OFF" in serial, relay clicks off |
| 8 | ThingSpeak upload | Serial monitor | "Data sent to ThingSpeak" every 16s |
| 9 | ThingSpeak charts | Open ThingSpeak channel in browser | Charts show live data |
| 10 | Dashboard loads | Open IP in browser | Dark dashboard with gauge |
| 11 | Dashboard live data | Watch dashboard for 10s | Values update every 3s |
| 12 | Dashboard threshold | Move threshold slider | Serial shows "Threshold updated via web" |
| 13 | Dashboard pump | Click manual pump button | Relay clicks, dashboard shows "Running" |
| 14 | Dashboard duration | Move pump duration slider | Toast says "Settings updated" |
| 15 | Telegram boot msg | Check Telegram after boot | Receive "Watering System Online" message |
| 16 | Telegram /status | Send /status | Reply with moisture, pump, threshold data |
| 17 | Telegram /pump | Send /pump | Reply "Pump started", relay clicks |
| 18 | Telegram /setthreshold | Send /setthreshold 30 | Reply "Threshold set to 30%" |
| 19 | Telegram /help | Send /help | Reply with command list |
| 20 | Pump alert | Trigger pump (dry sensor) | Telegram sends "Pump Activated" alert |
| 21 | WiFi reconnect | Briefly disconnect/reconnect WiFi | Serial shows reconnect, system recovers |
| 22 | OTA upload | Uncomment OTA in platformio.ini, upload | Wireless upload succeeds |
| 23 | Non-blocking | Trigger pump, access dashboard during pump | Dashboard responds while pump runs |

### Sensor Calibration Test

If moisture readings seem inaccurate:

1. Place sensor in **dry air** → note the "Raw" value from serial monitor (should be ~800-900)
2. Place sensor in a **glass of water** → note the "Raw" value (should be ~300-400)
3. Update `config.h`:
   ```cpp
   const int DRY_VALUE = <your dry reading>;
   const int WET_VALUE = <your wet reading>;
   ```
4. Re-upload firmware

---

## 9. Troubleshooting

| Problem | Possible Cause | Solution |
|---------|---------------|----------|
| Build fails: "ThingSpeak.h not found" | Libraries not downloaded | Ensure internet connection, rebuild |
| Upload fails: "No serial port" | Missing USB driver | Install CH340 or CP2102 driver |
| Upload fails: "Access denied on port" | Serial monitor is open | Close serial monitor, try again |
| WiFi keeps failing | Wrong SSID/password | Update `config.h` with correct credentials |
| WiFi keeps failing | Router not in range | Move ESP8266 closer to router |
| Dashboard shows "file not found" | Filesystem not uploaded | Run "Upload Filesystem Image" (Step 7) |
| Dashboard doesn't load | Wrong IP or different network | Check serial monitor for IP, ensure same WiFi |
| Telegram not working | Token says "YOUR_BOT_TOKEN" | Configure real token in `config.h` |
| Telegram not responding | Wrong chat ID | Verify chat ID via `getUpdates` API |
| ThingSpeak error code | Rate limit exceeded | Ensure interval >= 15 seconds (default is 16s) |
| Moisture always 0% or 100% | Bad calibration | Recalibrate DRY_VALUE and WET_VALUE |
| Relay clicking constantly | Threshold too high | Lower threshold or check sensor placement |
| OTA upload fails | Device not on network | Use IP address instead of hostname |
| ESP8266 keeps restarting | Memory overflow | Check serial for crash info |

---

## 10. Feature Summary

### Original Features (preserved from team's base implementation)
- Soil moisture sensing via capacitive sensor
- Automatic pump activation based on threshold
- ThingSpeak cloud data logging (4 fields)
- Serial monitor debugging output

### New Features Added
1. **Non-Blocking Architecture** - All blocking `delay()` calls replaced with `millis()`-based timers. The system remains responsive at all times - web requests, OTA, and Telegram all work even while the pump is running.

2. **Modular Code Structure** - Single 100-line `main.cpp` split into 7 focused modules. Each module has a single responsibility, making the code maintainable and testable.

3. **Web Dashboard** - Full real-time web interface hosted directly on the ESP8266. Features an SVG moisture gauge, status cards, interactive sliders for threshold and pump duration, manual pump button, and system info panel. Dark theme, responsive, works on mobile. No external server or CDN required.

4. **REST API** - Five HTTP endpoints (`/`, `/api/status`, `/api/threshold`, `/api/pump`, `/api/settings`) returning JSON data. Enables programmatic access for future integrations.

5. **Telegram Bot** - Two-way communication: automatic alerts (boot, pump activation, critical moisture, WiFi reconnect) and user commands (`/status`, `/pump`, `/setthreshold`, `/help`). Secured to respond only to authorized chat ID.

6. **OTA Firmware Updates** - Password-protected wireless firmware deployment. After initial USB flash, all future updates can be done wirelessly over WiFi.

7. **WiFi Auto-Reconnect** - Automatic detection and recovery from WiFi disconnections. Sends notification via Telegram when reconnected.

8. **Runtime Configuration** - Threshold and pump duration can be changed at runtime via the web dashboard or Telegram bot, without needing to re-flash firmware.

---

*Document generated for the Automatic Watering System Embedded Project*
*University of Moratuwa - Degree IT - L3S1*
