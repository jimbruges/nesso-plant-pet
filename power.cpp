#include "power.h"
#include <M5Unified.h>
#include <Wire.h>
#include "sensors.h"

static unsigned long lastActivity = 0;

void Power::resetActivityTimer() {
    lastActivity = millis();
}

unsigned long Power::getInactiveMs() {
    return millis() - lastActivity;
}

bool Power::isWakingFromSleep() {
    return (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1);
}

void Power::enterDeepSleep() {
    Sensors::setGrovePower(Wire, false);
    M5.Display.sleep();
    Serial.println("Entering deep sleep");

    esp_sleep_enable_ext1_wakeup(1ULL << PIR_PIN, ESP_EXT1_WAKEUP_ANY_HIGH);
    esp_deep_sleep_start();
}

int Power::getBatteryLevel() {
    int8_t level = M5.Power.getBatteryLevel();
    if (level >= 0 && level <= 100) {
        return (int)level;
    }
    return -1;
}
