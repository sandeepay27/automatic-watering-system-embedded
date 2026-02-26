#include <ESP8266WiFi.h>
#include <ThingSpeak.h>

// ----------- WIFI CONFIG -----------
const char* ssid = "Dialog 4G 076";
const char* password = "F238FFC1";

// ----------- THINGSPEAK CONFIG -----------
unsigned long channelID = 3272861;
const char* writeAPIKey = "Y6QEC7GVR97RY5EQ";

WiFiClient client;

// ----------- PIN CONFIG -----------
#define SENSOR A0
#define RELAY D1

// ----------- CALIBRATION VALUES -----------
// !!! CHANGE THESE AFTER TESTING RAW VALUES !!!
int dryValue = 850;   // Raw value when sensor is DRY (example)
int wetValue = 350;   // Raw value when sensor is WET (example)

// ----------- SETTINGS -----------
int threshold = 25;       // Pump turns ON if moisture % < threshold
int pumpDuration = 3000;  // 3 seconds
unsigned long lastPumpTime = 0;

void connectWiFi() {
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nConnected!");
}

void setup() {
    Serial.begin(115200);

    pinMode(RELAY, OUTPUT);
    digitalWrite(RELAY, HIGH); // Relay OFF (active LOW)

    connectWiFi();
    ThingSpeak.begin(client);

    Serial.println("System Started...");
}

void loop() {

    int rawValue = analogRead(SENSOR);

    // Proper calibrated percentage
    int moisturePercent = map(rawValue, dryValue, wetValue, 0, 100);
    moisturePercent = constrain(moisturePercent, 0, 100);

    int pumpStatus = 0;
    unsigned long currentTime = millis();

    Serial.print("Raw: ");
    Serial.print(rawValue);
    Serial.print(" | Moisture %: ");
    Serial.println(moisturePercent);

    // ----------- RELAY LOGIC (FIXED) -----------
    if (moisturePercent < threshold) {
        Serial.println("Soil Dry → Pump ON");
        digitalWrite(RELAY, LOW);
        pumpStatus = 1;
        lastPumpTime = currentTime;

        delay(pumpDuration);

        digitalWrite(RELAY, HIGH);
        Serial.println("Pump OFF");
    } else {
        Serial.println("Soil Wet → Pump OFF");
    }

    // ----------- SEND DATA TO THINGSPEAK -----------
    unsigned long secondsSincePump = (currentTime - lastPumpTime) / 1000;

    ThingSpeak.setField(1, moisturePercent);
    ThingSpeak.setField(2, pumpStatus);
    ThingSpeak.setField(3, (long)secondsSincePump);
    ThingSpeak.setField(4, threshold);

    int status = ThingSpeak.writeFields(channelID, writeAPIKey);

    if (status == 200) {
        Serial.println("Data sent to ThingSpeak");
    } else {
        Serial.print("ThingSpeak Error: ");
        Serial.println(status);
    }

    delay(15000);
}
