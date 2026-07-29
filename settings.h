#pragma once

#include <Arduino.h>

enum Mode : uint8_t {
    MODE_PIR_AUDIO,       // PIR wake + display + audio (default)
    MODE_PIR_MUTE,        // PIR wake + display, muted
    MODE_ALWAYS_ON_AUDIO, // Display always on + audio
    MODE_ALWAYS_ON_MUTE,  // Display always on, muted
    MODE_ZIGBEE_ONLY      // Zigbee comms only, deep sleep, no UI
};

namespace Settings {
    void begin();
    Mode getMode();
    void toggleMode();

    void calibrateWet(uint8_t pF);
    void calibrateDry(uint8_t pF);
    void calibrateAir(uint8_t pF);
    void resetCalibration();
    uint8_t getDryCal();
    uint8_t getWetCal();
    uint8_t getAirThresh();
}
