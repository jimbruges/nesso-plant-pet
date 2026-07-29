#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "config.h"
#include "sensors.h"
#include "settings.h"

enum Mood : uint8_t {
    MOOD_HAPPY,
    MOOD_THIRSTY,
    MOOD_SOGGY,
    MOOD_COLD,
    MOOD_HOT,
    MOOD_DRY_AIR,
    MOOD_NO_PROBE,
    MOOD_SURPRISED,
    MOOD_SLEEPING
};

namespace Tamagotchi {
    void begin();
    void update(const SensorData& data);
    void onPIRWake();
    void showModeChange(Mode mode);
    void startWaterAnim();
    void showCalibrationText(const char* text);
    void triggerTalking();
    Mood getCurrentMood();
}
