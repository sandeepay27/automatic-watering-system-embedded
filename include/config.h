#pragma once

#include <Arduino.h>

// ----------- WIFI CONFIG -----------
const char* WIFI_SSID = "Dialog 4G 076";
const char* WIFI_PASS = "F238FFC1";

// ----------- THINGSPEAK CONFIG -----------
const unsigned long TS_CHANNEL_ID = 3272861;
const char* TS_WRITE_KEY = "Y6QEC7GVR97RY5EQ";

// ----------- PIN CONFIG -----------
#define SENSOR_PIN A0
#define RELAY_PIN D1

// ----------- CALIBRATION VALUES -----------
const int DRY_VALUE = 850;
const int WET_VALUE = 350;

// ----------- DEFAULT SETTINGS -----------
const int DEFAULT_THRESHOLD = 25;
const int DEFAULT_PUMP_DURATION = 3000;

// ----------- TIMING INTERVALS (ms) -----------
const unsigned long SENSOR_INTERVAL = 2000;
const unsigned long THINGSPEAK_INTERVAL = 16000;
const unsigned long TELEGRAM_CHECK_INTERVAL = 60000;
const unsigned long WIFI_CHECK_INTERVAL = 30000;

// ----------- TELEGRAM CONFIG -----------
const char* TELEGRAM_BOT_TOKEN = "8791320216:AAHvLV33XqpXeTmuXqhLjA2Cp9Y3M1uN65o";
const char* TELEGRAM_CHAT_ID = "5195405426";

// ----------- OTA CONFIG -----------
const char* OTA_HOSTNAME = "watering-system";
const char* OTA_PASSWORD = "admin123";
