#include <ESP8266WiFi.h>

#include "config.h"
#include "sensor.h"
#include "pump_control.h"
#include "thingspeak_handler.h"
#include "web_server.h"
#include "telegram_bot.h"
#include "ota_handler.h"

// ----------- RUNTIME STATE -----------
int threshold = DEFAULT_THRESHOLD;
int moisturePercent = 0;

unsigned long lastSensorRead = 0;
unsigned long lastThingSpeakSend = 0;
unsigned long lastTelegramCheck = 0;
unsigned long lastWiFiCheck = 0;
bool pumpTriggeredThisCycle = false;

void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.print("Connecting to WiFi");

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi Connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWiFi connection failed - will retry");
    }
}

void checkWiFiConnection() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected - reconnecting...");
        WiFi.reconnect();

        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500);
            Serial.print(".");
            attempts++;
        }

        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("\nWiFi Reconnected!");
            Serial.print("IP: ");
            Serial.println(WiFi.localIP());
            sendTelegramAlert("WiFi reconnected. IP: " + WiFi.localIP().toString());
        }
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n=== Automatic Watering System ===");

    initPump();
    connectWiFi();
    initThingSpeak();
    initOTA();

    wsSetPointers(&threshold, &moisturePercent);
    initWebServer();

    tgSetPointers(&threshold, &moisturePercent);
    initTelegram();
    sendBootMessage();

    Serial.println("System Started - All modules initialized");
    Serial.print("Dashboard: http://");
    Serial.println(WiFi.localIP());
}

void loop() {
    ArduinoOTA.handle();
    server.handleClient();

    unsigned long now = millis();

    // Read sensor on interval
    if (now - lastSensorRead >= SENSOR_INTERVAL) {
        moisturePercent = readMoisturePercent();
        lastSensorRead = now;

        Serial.print("Raw: ");
        Serial.print(readRawValue());
        Serial.print(" | Moisture %: ");
        Serial.println(moisturePercent);

        // Pump control: activate if below threshold and not already running
        pumpTriggeredThisCycle = false;
        if (moisturePercent < threshold && !isPumpRunning()) {
            startPump();
            pumpTriggeredThisCycle = true;
            sendPumpAlert(moisturePercent);
        } else if (moisturePercent >= threshold) {
            Serial.println("Soil Wet -> Pump OFF");
        }

        // Critical moisture alert (below 10% even after recent pump)
        if (moisturePercent < 10 && !pumpTriggeredThisCycle && getSecondsSinceLastPump() < 120) {
            sendCriticalAlert(moisturePercent);
        }
    }

    updatePump();

    // Send to ThingSpeak on interval
    if (now - lastThingSpeakSend >= THINGSPEAK_INTERVAL) {
        sendToThingSpeak(
            moisturePercent,
            getPumpStatus(),
            (long)getSecondsSinceLastPump(),
            threshold
        );
        lastThingSpeakSend = now;
    }

    // Check Telegram messages on interval
    if (now - lastTelegramCheck >= TELEGRAM_CHECK_INTERVAL) {
        handleTelegramMessages();
        lastTelegramCheck = now;
    }

    // Periodic WiFi health check
    if (now - lastWiFiCheck >= WIFI_CHECK_INTERVAL) {
        checkWiFiConnection();
        lastWiFiCheck = now;
    }
}
