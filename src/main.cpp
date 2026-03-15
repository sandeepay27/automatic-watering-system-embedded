#include <ESP8266WiFi.h>
#include <ThingSpeak.h>

// ----------- WIFI CONFIG -----------
const char* ssid = "Yohan";
const char* password = "12345678910";

// ----------- THINGSPEAK CONFIG -----------
unsigned long channelID = 3272861;
const char* writeAPIKey = "Y6QEC7GVR97RY5EQ";

WiFiClient client;

// ----------- PIN CONFIG -----------
#define SENSOR A0
#define RELAY 5

// ----------- CALIBRATION VALUES -----------
// !!! CHANGE THESE AFTER TESTING RAW VALUES !!!
int dryValue = 1000;   // Raw value when sensor is DRY (example)
int wetValue = 700;   // Raw value when sensor is WET (example)

// ----------- SETTINGS -----------
int threshold = 50;       // Pump turns ON if moisture % < threshold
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

void sendToThingSpeak(int moisturePercent, int pumpStatus, unsigned long secondsSincePump, int threshold) {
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
}

int controlPump(int moisturePercent, int threshold) {
    int pumpStatus = 0;

    if (moisturePercent < threshold) {
        Serial.println("Soil Dry → Pump ON");
        digitalWrite(RELAY, HIGH);
        pumpStatus = 1;
        lastPumpTime = millis();

        delay(pumpDuration);

        digitalWrite(RELAY, LOW);
        Serial.println("Pump OFF");
    } else {
        Serial.println("Soil Wet → Pump OFF");
    }

    return pumpStatus;
}

int readSensor() {
    int rawValue = analogRead(SENSOR);

    // Proper calibrated percentage
    int moisturePercent = map(rawValue, dryValue, wetValue, 0, 100);
    moisturePercent = constrain(moisturePercent, 0, 100);

    Serial.print("Raw: ");
    Serial.print(rawValue);
    Serial.print(" | Moisture %: ");
    Serial.println(moisturePercent);

    return moisturePercent;
}

void setup() {
    Serial.begin(115200);

    pinMode(RELAY, OUTPUT);
    pinMode(SENSOR, INPUT);
    digitalWrite(RELAY, LOW); // Relay OFF (active HIGH)

    connectWiFi();
    ThingSpeak.begin(client);

    Serial.println("System Started...");
}

void loop() {

    // ----------- SENSOR READING -----------
    int moisturePercent = readSensor();

    // ----------- RELAY LOGIC -----------
    int pumpStatus = controlPump(moisturePercent, threshold);

    // ----------- SEND DATA TO THINGSPEAK -----------
    unsigned long currentTime = millis();
    unsigned long secondsSincePump = ((currentTime - lastPumpTime) / 1000)/60;
    sendToThingSpeak(moisturePercent, pumpStatus, secondsSincePump, threshold);

    delay(15000);
}