#pragma once

#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "config.h"
#include "pump_control.h"
#include "sensor.h"

ESP8266WebServer server(80);

// These are shared with main.cpp via extern-like access
static int* wsThresholdPtr = nullptr;
static int* wsMoisturePtr = nullptr;

void wsSetPointers(int* thresholdPtr, int* moisturePtr) {
    wsThresholdPtr = thresholdPtr;
    wsMoisturePtr = moisturePtr;
}

void handleRoot() {
    File file = LittleFS.open("/index.html", "r");
    if (!file) {
        server.send(500, "text/plain", "Dashboard file not found");
        return;
    }
    server.streamFile(file, "text/html");
    file.close();
}

void handleApiStatus() {
    JsonDocument doc;
    doc["moisture"] = wsMoisturePtr ? *wsMoisturePtr : 0;
    doc["pumpStatus"] = getPumpStatus();
    doc["pumpRunning"] = isPumpRunning();
    doc["threshold"] = wsThresholdPtr ? *wsThresholdPtr : DEFAULT_THRESHOLD;
    doc["pumpDuration"] = getPumpDuration();
    doc["secsSincePump"] = getSecondsSinceLastPump();
    doc["uptime"] = millis() / 1000;
    doc["wifiRSSI"] = WiFi.RSSI();
    doc["ip"] = WiFi.localIP().toString();

    String output;
    serializeJson(doc, output);
    server.send(200, "application/json", output);
}

void handleSetThreshold() {
    if (!server.hasArg("value")) {
        server.send(400, "application/json", "{\"error\":\"Missing value\"}");
        return;
    }
    int val = server.arg("value").toInt();
    if (val < 0 || val > 100) {
        server.send(400, "application/json", "{\"error\":\"Value must be 0-100\"}");
        return;
    }
    if (wsThresholdPtr) *wsThresholdPtr = val;
    Serial.print("Threshold updated via web: ");
    Serial.println(val);

    JsonDocument doc;
    doc["threshold"] = val;
    String output;
    serializeJson(doc, output);
    server.send(200, "application/json", output);
}

void handleManualPump() {
    if (!isPumpRunning()) {
        startPump();
        server.send(200, "application/json", "{\"status\":\"Pump started\"}");
    } else {
        server.send(200, "application/json", "{\"status\":\"Pump already running\"}");
    }
}

void handleSetSettings() {
    if (server.hasArg("threshold") && wsThresholdPtr) {
        int val = server.arg("threshold").toInt();
        if (val >= 0 && val <= 100) *wsThresholdPtr = val;
    }
    if (server.hasArg("pumpDuration")) {
        int val = server.arg("pumpDuration").toInt();
        if (val >= 500 && val <= 30000) setPumpDuration(val);
    }

    JsonDocument doc;
    doc["threshold"] = wsThresholdPtr ? *wsThresholdPtr : DEFAULT_THRESHOLD;
    doc["pumpDuration"] = getPumpDuration();
    String output;
    serializeJson(doc, output);
    server.send(200, "application/json", output);
}

void initWebServer() {
    if (!LittleFS.begin()) {
        Serial.println("LittleFS mount failed");
    } else {
        Serial.println("LittleFS mounted");
    }

    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/status", HTTP_GET, handleApiStatus);
    server.on("/api/threshold", HTTP_POST, handleSetThreshold);
    server.on("/api/pump", HTTP_POST, handleManualPump);
    server.on("/api/settings", HTTP_POST, handleSetSettings);

    server.enableCORS(true);
    server.begin();
    Serial.println("Web server started on port 80");
}
