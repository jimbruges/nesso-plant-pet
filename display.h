#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "config.h"
#include "settings.h"

namespace Display {
    void begin();
    void showSplash();
    void showSleeping();
    void showWaking();
}
