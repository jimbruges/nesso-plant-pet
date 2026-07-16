#pragma once

#include <Arduino.h>
#include "config.h"
#include "settings.h"

namespace Power {
    void resetActivityTimer();
    unsigned long getInactiveMs();
    bool isWakingFromSleep();
    void enterDeepSleep();
    int getBatteryLevel();
}
