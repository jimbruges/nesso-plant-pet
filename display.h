#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "config.h"

namespace Display {
    void begin();
    void showSplash();
    void showZigbeeOnly();
    void showSleeping();
    void showWaking();
}
