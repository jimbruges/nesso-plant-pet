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

    // Wait for PIR pin to go LOW before sleeping, to avoid immediate re-wake
    // while the sensor's hold time is still active.
    Serial.println("Waiting for PIR to clear...");
    while (digitalRead(PIR_PIN)) delay(50);

    Serial.println("Entering deep sleep");
    esp_sleep_enable_ext1_wakeup(1ULL << PIR_PIN, ESP_EXT1_WAKEUP_ANY_HIGH);
    esp_deep_sleep_start();
}

void Power::enterDeepSleepWithTimer(uint32_t seconds) {
    Sensors::setGrovePower(Wire, false);
    M5.Display.sleep();

    Serial.println("Waiting for PIR to clear...");
    while (digitalRead(PIR_PIN)) delay(50);

    Serial.printf("Deep sleep %us (timer + PIR)\n", seconds);
    esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
    esp_sleep_enable_ext1_wakeup(1ULL << PIR_PIN, ESP_EXT1_WAKEUP_ANY_HIGH);
    esp_deep_sleep_start();
}

void Power::enterDeepSleepTimerOnly(uint32_t seconds) {
    Sensors::setGrovePower(Wire, false);
    M5.Display.sleep();
    Serial.printf("Deep sleep %us (timer only, no PIR)\n", seconds);

    esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
    esp_deep_sleep_start();
}

bool Power::isWakingFromTimer() {
    return (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER);
}

int Power::getBatteryLevel() {
    int8_t level = M5.Power.getBatteryLevel();
    if (level >= 0 && level <= 100) {
        return (int)level;
    }
    return -1;
}
