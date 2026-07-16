#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "config.h"

struct SensorData {
    uint8_t  moisturePF;
    float    temperature;
    float    humidity;
    bool     soilOK;
    bool     dhtOK;
};

namespace Sensors {
    void begin(TwoWire &mainWire);
    void setGrovePower(TwoWire &wire, bool on);
    SensorData read();
}
