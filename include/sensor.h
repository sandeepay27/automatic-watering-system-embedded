#pragma once

#include <Arduino.h>
#include "config.h"

int readRawValue() {
    return analogRead(SENSOR_PIN);
}

int readMoisturePercent() {
    int raw = readRawValue();
    int percent = map(raw, DRY_VALUE, WET_VALUE, 0, 100);
    return constrain(percent, 0, 100);
}
