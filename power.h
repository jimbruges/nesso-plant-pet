#pragma once

#include <Arduino.h>
#include "config.h"
#include "settings.h"

namespace Power {
    void resetActivityTimer();
    unsigned long getInactiveMs();
    bool isWakingFromSleep();
    void enterDeepSleep();
    void enterDeepSleepWithTimer(uint32_t seconds);
    void enterDeepSleepTimerOnly(uint32_t seconds);
    bool isWakingFromTimer();
    int getBatteryLevel();
}
