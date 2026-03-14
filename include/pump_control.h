#pragma once

#include <Arduino.h>
#include "config.h"

enum PumpState { PUMP_IDLE, PUMP_RUNNING };

static PumpState pumpState = PUMP_IDLE;
static unsigned long pumpStartTime = 0;
static unsigned long lastPumpRunTime = 0;
static int currentPumpDuration = DEFAULT_PUMP_DURATION;

void initPump() {
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, HIGH);
}

bool isPumpRunning() {
    return pumpState == PUMP_RUNNING;
}

int getPumpStatus() {
    return isPumpRunning() ? 1 : 0;
}

unsigned long getSecondsSinceLastPump() {
    if (lastPumpRunTime == 0) return 0;
    return (millis() - lastPumpRunTime) / 1000;
}

void setPumpDuration(int ms) {
    currentPumpDuration = ms;
}

int getPumpDuration() {
    return currentPumpDuration;
}

void startPump() {
    if (pumpState == PUMP_IDLE) {
        Serial.println("Soil Dry -> Pump ON");
        digitalWrite(RELAY_PIN, LOW);
        pumpState = PUMP_RUNNING;
        pumpStartTime = millis();
        lastPumpRunTime = millis();
    }
}

void stopPump() {
    digitalWrite(RELAY_PIN, HIGH);
    pumpState = PUMP_IDLE;
    Serial.println("Pump OFF");
}

// Call this every loop iteration -- handles non-blocking pump timing
void updatePump() {
    if (pumpState == PUMP_RUNNING) {
        if (millis() - pumpStartTime >= (unsigned long)currentPumpDuration) {
            stopPump();
        }
    }
}
