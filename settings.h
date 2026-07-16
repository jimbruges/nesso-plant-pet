#pragma once

#include <Arduino.h>

enum Mode : uint8_t { MODE_ALWAYS_ON, MODE_SLEEP };

namespace Settings {
    void begin();
    Mode getMode();
    void toggleMode();
    bool isSilent();

    void calibrateWet(uint8_t pF);
    void calibrateDry(uint8_t pF);
    void calibrateAir(uint8_t pF);
    void resetCalibration();
    uint8_t getDryCal();
    uint8_t getWetCal();
    uint8_t getAirThresh();
}
