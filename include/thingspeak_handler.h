#pragma once

#include <ESP8266WiFi.h>
#include <ThingSpeak.h>
#include "config.h"

static WiFiClient tsClient;

void initThingSpeak() {
    ThingSpeak.begin(tsClient);
}

bool sendToThingSpeak(int moisture, int pumpStatus, long secsSincePump, int threshold) {
    ThingSpeak.setField(1, moisture);
    ThingSpeak.setField(2, pumpStatus);
    ThingSpeak.setField(3, secsSincePump);
    ThingSpeak.setField(4, threshold);

    int status = ThingSpeak.writeFields(TS_CHANNEL_ID, TS_WRITE_KEY);

    if (status == 200) {
        Serial.println("Data sent to ThingSpeak");
        return true;
    } else {
        Serial.print("ThingSpeak Error: ");
        Serial.println(status);
        return false;
    }
}
