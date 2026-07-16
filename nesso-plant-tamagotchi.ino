#include <M5Unified.h>
#include "config.h"
#include "sensors.h"
#include "display.h"
#include "power.h"
#include "settings.h"
#include "tamagotchi.h"

volatile bool pirFlag = false;

void IRAM_ATTR pirISR() {
    pirFlag = true;
}

static Mode currentMode = MODE_ALWAYS_ON;
static unsigned long lastSensorRead = 0;
static SensorData lastReading = {};

static unsigned long lastBtnPress = 0;

// KEY1 / BtnA press timing
static unsigned long btnAPressStart = 0;
static bool btnAHeld = false;
// Pending short-click state (deferred so a 2nd click = air cal)
static unsigned long btnAClickTime = 0;
static bool btnAPending = false;
static int btnAClickCount = 0;

void setup() {
    Serial.begin(115200);
    delay(2000);

    auto cfg = M5.config();
    M5.begin(cfg);

    Tamagotchi::begin();
    Display::begin();
    Display::showSplash();

    Sensors::begin(Wire);

    Settings::begin();
    currentMode = Settings::getMode();

    pinMode(PIR_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(PIR_PIN), pirISR, RISING);

    if (Power::isWakingFromSleep()) {
        Display::showWaking();
        Serial.println("Woke from deep sleep (PIR)");
        delay(800);
    }

    Power::resetActivityTimer();
    lastSensorRead = 0;

    Serial.println("Plant Tamagotchi ready.");
}

static void handleButton() {
    // KEY1 / BtnA — calibration:
    //   short press        -> wet  (single click)
    //   double click       -> air  (probe in air, not in soil)
    //   long press 2-5s  -> dry
    //   very long >5s     -> reset
    if (M5.BtnA.wasPressed()) {
        btnAPressStart = millis();
        btnAHeld = true;
    }

    if (btnAHeld && M5.BtnA.wasReleased()) {
        btnAHeld = false;
        unsigned long duration = millis() - btnAPressStart;

        if (duration > 5000) {
            Settings::resetCalibration();
            Tamagotchi::showCalibrationText("RESET CAL");
            Tamagotchi::triggerTalking();
            Serial.println("Calibration reset");
            btnAPending = false;
            Power::resetActivityTimer();
            lastBtnPress = millis();
        } else if (duration > 2000) {
            lastReading = Sensors::read();
            Settings::calibrateDry(lastReading.moisturePF);
            Tamagotchi::showCalibrationText("DRY CAL");
            Tamagotchi::triggerTalking();
            Serial.printf("Dry cal: %u pF\n", lastReading.moisturePF);
            btnAPending = false;
            Power::resetActivityTimer();
            lastBtnPress = millis();
        } else {
            // Short press: defer so a 2nd quick click = air calibration.
            if (!btnAPending) {
                btnAPending = true;
                btnAClickCount = 1;
            } else {
                btnAClickCount++;
            }
            btnAClickTime = millis();
        }
    }

    // Resolve a pending short click once the double-click window elapses.
    if (btnAPending && (millis() - btnAClickTime > KEY1_DOUBLE_CLICK_MS)) {
        btnAPending = false;
        lastReading = Sensors::read();
        if (btnAClickCount >= 2) {
            Settings::calibrateAir(lastReading.moisturePF);
            Tamagotchi::showCalibrationText("AIR CAL");
            Serial.printf("Air cal: %u pF\n", lastReading.moisturePF);
        } else {
            Settings::calibrateWet(lastReading.moisturePF);
            Tamagotchi::startWaterAnim();
            Serial.printf("Wet cal: %u pF\n", lastReading.moisturePF);
        }
        Tamagotchi::triggerTalking();
        Power::resetActivityTimer();
        lastBtnPress = millis();
        btnAClickCount = 0;
    }

    // KEY2 / BtnB — cycle modes
    if (M5.BtnB.wasPressed()) {
        Settings::toggleMode();
        currentMode = Settings::getMode();
        Tamagotchi::showModeChange(currentMode);
        Power::resetActivityTimer();
        lastBtnPress = millis();
        Serial.printf("Mode: %d\n", currentMode);
    }
}

static void handlePIR() {
    if (pirFlag) {
        pirFlag = false;
        Power::resetActivityTimer();
    }
    if (digitalRead(PIR_PIN)) {
        Power::resetActivityTimer();
    }
}

static void handleSensors() {
    if (millis() - lastSensorRead < SENSOR_READ_INTERVAL) return;
    lastSensorRead = millis();

    lastReading = Sensors::read();

    Serial.printf("Soil: %u pF | %.1f C | %.1f %% | PIR: %d\n",
                  lastReading.moisturePF, lastReading.temperature,
                  lastReading.humidity, digitalRead(PIR_PIN));
}

static void handleSleep() {
    if (currentMode == MODE_SLEEP &&
        Power::getInactiveMs() >= INACTIVITY_TIMEOUT) {
        Power::enterDeepSleep();
    }
}

static void updateScreen() {
    int batt = Power::getBatteryLevel();
    Tamagotchi::update(lastReading);
}

void loop() {
    M5.update();
    handleButton();
    handlePIR();
    handleSensors();
    handleSleep();
    updateScreen();
    delay(10);
}
