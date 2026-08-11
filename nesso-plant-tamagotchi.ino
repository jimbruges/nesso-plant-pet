#include <M5Unified.h>
#include "config.h"
#include "sensors.h"
#include "display.h"
#include "power.h"
#include "settings.h"
#include "tamagotchi.h"

// Zigbee.h must be included unconditionally so the Arduino CLI library
// scanner detects the Zigbee library. Actual Zigbee types are only used
// inside #ifdef ZIGBEE_MODE_ED blocks.
#include "Zigbee.h"

volatile bool pirFlag = false;

void IRAM_ATTR pirISR() {
    pirFlag = true;
}

static Mode currentMode = MODE_PIR_AUDIO;
static unsigned long lastSensorRead = 0;
static SensorData lastReading = {};

// Track wake source for display decisions
static bool wokeFromPIR = false;
static bool screenActive = false;

// KEY1 / BtnA press timing
static unsigned long btnAPressStart = 0;
static bool btnAHeld = false;
static unsigned long btnAClickTime = 0;
static bool btnAPending = false;
static int btnAClickCount = 0;

// KEY2 long-press for factory reset
static unsigned long key2PressStart = 0;
static bool key2Held = false;

// ── Zigbee ──────────────────────────────────────────────────────────
#ifdef ZIGBEE_MODE_ED

static constexpr uint8_t ZB_TEMP_EP   = 10;
static constexpr uint8_t ZB_PRESSURE_EP = 11;
static constexpr uint32_t ZB_JOIN_TIMEOUT_MS = 15000;

static ZigbeeTempSensor    zbTempSensor    = ZigbeeTempSensor(ZB_TEMP_EP);
static ZigbeePressureSensor zbPressureSensor = ZigbeePressureSensor(ZB_PRESSURE_EP);

static bool             zbInitialized = false;
static bool             zbBattReportingConfigured = false;
static unsigned long    lastZigbeeReport = 0;
static RTC_DATA_ATTR unsigned long rtcLastZigbeeReport = 0;

static void zbReportDone(zb_cmd_type_t cmd, esp_zb_zcl_status_t status,
                         uint8_t ep, uint16_t cluster) {
    if (status == ESP_ZB_ZCL_STATUS_SUCCESS) {
        Serial.printf("ZB report OK ep=%u cluster=0x%04X\n", ep, cluster);
    } else {
        Serial.printf("ZB report FAIL ep=%u cluster=0x%04X status=0x%02X\n",
                      ep, cluster, status);
    }
}

static void zigbeeBegin() {
    Serial.println("Zigbee: initializing...");

    zbTempSensor.setManufacturerAndModel("Nesso", "N1 Plant Monitor");
    zbTempSensor.setPowerSource(ZB_POWER_SOURCE_BATTERY, 100, 42);
    zbTempSensor.setMinMaxValue(-10.0, 50.0);
    zbTempSensor.setTolerance(0.5);
    zbTempSensor.setDefaultValue(0.0);
    zbTempSensor.addHumiditySensor(0, 100, 1, 0.0);

    zbPressureSensor.setManufacturerAndModel("Nesso", "N1 Moisture");
    zbPressureSensor.setMinMaxValue(0, 1000);
    zbPressureSensor.setTolerance(1);
    zbPressureSensor.setDefaultValue(0);

    Zigbee.addEndpoint(&zbTempSensor);
    Zigbee.addEndpoint(&zbPressureSensor);
    Serial.printf("Registered temp/humidity endpoint %d, pressure endpoint %d\n", (int)ZB_TEMP_EP, (int)ZB_PRESSURE_EP);

    esp_zb_cfg_t cfg = ZIGBEE_DEFAULT_ED_CONFIG();
    cfg.nwk_cfg.zed_cfg.keep_alive = 10000;
    Zigbee.setTimeout(ZB_JOIN_TIMEOUT_MS);

    if (!Zigbee.begin(&cfg, false)) {
        Serial.println("Zigbee: failed to start, rebooting");
        ESP.restart();
    }

    Serial.println("Zigbee: joining network (non-blocking)...");
}

static void zigbeeSendReport(const SensorData& data, int batteryPct) {
    if (!zbInitialized) return;

    zbTempSensor.setTemperature(data.temperature);
    zbTempSensor.setHumidity(data.humidity);
    zbTempSensor.report();
    delay(200);

    zbPressureSensor.setPressure(data.moisturePF);
    zbPressureSensor.report();
    delay(200);

    int batt = (batteryPct >= 0) ? batteryPct : 0;
    zbTempSensor.setBatteryPercentage(batt);
    zbTempSensor.reportBatteryPercentage();
    delay(200);

    Serial.printf("ZB TX: %.1fC %.1f%% %upf %d%%\n",
                  data.temperature, data.humidity,
                  data.moisturePF, batt);
}

static void zigbeeFactoryReset() {
    Serial.println("Zigbee: factory reset");
    Zigbee.factoryReset(false);
    ESP.restart();
}

#endif  // ZIGBEE_MODE_ED

// ── Arduino setup / loop ────────────────────────────────────────────

void setup() {
    Serial.begin(115200);

    auto cfg = M5.config();
    M5.begin(cfg);

    Sensors::begin(Wire);

    // Determine wake source before doing anything visual
    wokeFromPIR = Power::isWakingFromSleep() && !Power::isWakingFromTimer();
    if (Power::isWakingFromSleep()) {
        Serial.printf("Woke from deep sleep (cause=%d)\n",
                      esp_sleep_get_wakeup_cause());
    }

    Settings::begin();
    currentMode = Settings::getMode();

    pinMode(PIR_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(PIR_PIN), pirISR, RISING);

    Tamagotchi::begin();
    Display::begin();

    // Only show splash on first boot (not PIR wake or timer wake)
    if (!Power::isWakingFromSleep()) {
        if (currentMode == MODE_ZIGBEE_ONLY) {
            // Initial boot in Zigbee Only — show info then sleep
            Display::begin();
            Display::showZigbeeOnly();
            delay(3000);
            screenActive = false;
#ifdef ZIGBEE_MODE_ED
            zigbeeBegin();
            lastZigbeeReport = rtcLastZigbeeReport;
#endif
            Power::resetActivityTimer();
            Serial.println("Zigbee Only mode — sleeping");
            Power::enterDeepSleepTimerOnly(ZIGBEE_REPORT_INTERVAL_S);
        } else {
            Display::showSplash();
            screenActive = true;
        }
    } else {
        // PIR or timer wake — skip splash, go straight to UI
        M5.Display.fillScreen(BLACK);
        screenActive = true;
        // Draw first frame immediately with last known sensor data
        lastReading = Sensors::read();
        Tamagotchi::update(lastReading);
    }

    // Zigbee is always on when compiled with ZigbeeMode=ed
#ifdef ZIGBEE_MODE_ED
    if (currentMode != MODE_ZIGBEE_ONLY || Power::isWakingFromSleep()) {
        zigbeeBegin();
        lastZigbeeReport = rtcLastZigbeeReport;
    }
#endif

    Power::resetActivityTimer();
    lastSensorRead = 0;

    Serial.println("Plant Tamagotchi ready.");
}

static void handleButton() {
    // KEY1 / BtnA — calibration
    // Hold >5s  = reset calibration
    // Hold 0.5–2s = calibrate wet
    // Triple tap = calibrate dry
    // Double tap = calibrate air
    // Single tap = wake screen only (no calibration)
    if (M5.BtnA.wasPressed()) {
        btnAPressStart = millis();
        btnAHeld = true;
    }

    if (btnAHeld && M5.BtnA.wasReleased()) {
        btnAHeld = false;
        unsigned long duration = millis() - btnAPressStart;

        if (duration > 5000) {
            // Hold >5s — reset calibration
            Settings::resetCalibration();
            Tamagotchi::showCalibrationText("RESET CAL");
            Tamagotchi::triggerTalking();
            Serial.println("Calibration reset");
            btnAPending = false;
            Power::resetActivityTimer();
        } else if (duration > 500) {
            // Hold 0.5–2s — calibrate wet
            lastReading = Sensors::read();
            Settings::calibrateWet(lastReading.moisturePF);
            Tamagotchi::startWaterAnim();
            Tamagotchi::triggerTalking();
            Serial.printf("Wet cal: %u pF\n", lastReading.moisturePF);
            btnAPending = false;
            Power::resetActivityTimer();
        } else {
            // Short tap — count for multi-tap detection
            if (!btnAPending) {
                btnAPending = true;
                btnAClickCount = 1;
            } else {
                btnAClickCount++;
            }
            btnAClickTime = millis();
        }
    }

    if (btnAPending && (millis() - btnAClickTime > KEY1_DOUBLE_CLICK_MS)) {
        btnAPending = false;
        lastReading = Sensors::read();
        if (btnAClickCount >= 3) {
            // Triple tap — calibrate dry
            Settings::calibrateDry(lastReading.moisturePF);
            Tamagotchi::showCalibrationText("DRY CAL");
            Tamagotchi::triggerTalking();
            Serial.printf("Dry cal: %u pF\n", lastReading.moisturePF);
        } else if (btnAClickCount == 2) {
            // Double tap — calibrate air
            Settings::calibrateAir(lastReading.moisturePF);
            Tamagotchi::showCalibrationText("AIR CAL");
            Tamagotchi::triggerTalking();
            Serial.printf("Air cal: %u pF\n", lastReading.moisturePF);
        }
        // Single tap — wake screen only, no calibration
        Power::resetActivityTimer();
        btnAClickCount = 0;
    }

    // KEY2 / BtnB — short press = cycle modes, long press >5s = Zigbee factory reset
    if (M5.BtnB.wasPressed()) {
        key2PressStart = millis();
        key2Held = true;
    }

    if (key2Held && M5.BtnB.wasReleased()) {
        key2Held = false;
        unsigned long duration = millis() - key2PressStart;
        if (duration > 5000) {
#ifdef ZIGBEE_MODE_ED
            zigbeeFactoryReset();
#endif
        } else {
            Mode prevMode = currentMode;
            Settings::toggleMode();
            currentMode = Settings::getMode();
            Power::resetActivityTimer();
            Serial.printf("Mode: %d\n", currentMode);

            if (currentMode == MODE_ZIGBEE_ONLY) {
                // Switching to Zigbee Only — show info then sleep
                Display::begin();
                Display::showZigbeeOnly();
                delay(3000);
                screenActive = false;
                Power::enterDeepSleepTimerOnly(ZIGBEE_REPORT_INTERVAL_S);
            } else if (prevMode == MODE_ZIGBEE_ONLY) {
                // Switching from Zigbee Only — show splash
                screenActive = true;
                Display::begin();
                Display::showSplash();
            } else {
                Tamagotchi::showModeChange(currentMode);
            }
        }
    }
}

static void handlePIR() {
    if (currentMode == MODE_ZIGBEE_ONLY) return;
    if (pirFlag) {
        pirFlag = false;
        screenActive = true;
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

static void handleZigbee() {
#ifdef ZIGBEE_MODE_ED
    // Wait for Zigbee to connect (non-blocking join)
    if (!zbInitialized) {
        if (Zigbee.connected()) {
            Serial.println("Zigbee: connected");
            zbInitialized = true;
            lastZigbeeReport = 0;  // trigger first report immediately
        } else {
            return;
        }
    }

    unsigned long now = millis();
    unsigned long gap = now - lastZigbeeReport;

    // Use 30s interval when screen is active (awake in UI mode) or ZIGBEE_ONLY
    unsigned long minGap;
    if (screenActive || currentMode == MODE_ZIGBEE_ONLY) {
        minGap = ZIGBEE_ACTIVE_REPORT_INTERVAL_S * 1000UL;
    } else {
        minGap = ZIGBEE_MIN_REPORT_GAP_MS;
    }

    if (gap < minGap) return;

    lastZigbeeReport = now;
    rtcLastZigbeeReport = now;

    lastReading = Sensors::read();
    int batt = Power::getBatteryLevel();
    zigbeeSendReport(lastReading, batt);

    // One-shot: configure battery reporting after first successful report
    if (!zbBattReportingConfigured) {
        zbBattReportingConfigured = true;
        esp_zb_zcl_reporting_info_t batt_reporting;
        memset(&batt_reporting, 0, sizeof(batt_reporting));
        batt_reporting.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_SRV;
        batt_reporting.ep = ZB_TEMP_EP;
        batt_reporting.cluster_id = ESP_ZB_ZCL_CLUSTER_ID_POWER_CONFIG;
        batt_reporting.cluster_role = ESP_ZB_ZCL_CLUSTER_SERVER_ROLE;
        batt_reporting.attr_id = 0x0021;  // BatteryPercentageRemaining
        batt_reporting.u.send_info.min_interval = 0;
        batt_reporting.u.send_info.max_interval = ZIGBEE_ACTIVE_REPORT_INTERVAL_S;
        batt_reporting.u.send_info.def_min_interval = 0;
        batt_reporting.u.send_info.def_max_interval = ZIGBEE_ACTIVE_REPORT_INTERVAL_S;
        batt_reporting.u.send_info.delta.u16 = 1;
        batt_reporting.dst.profile_id = ESP_ZB_AF_HA_PROFILE_ID;
        batt_reporting.manuf_code = ESP_ZB_ZCL_ATTR_NON_MANUFACTURER_SPECIFIC;
        esp_err_t ret = esp_zb_zcl_update_reporting_info(&batt_reporting);
        Serial.printf("Zigbee: battery reporting config %s (err=%d)\n",
                      ret == ESP_OK ? "OK" : "FAIL", ret);
    }
#endif
}

static void handleSleep() {
    // Timer wake: send one report then sleep again
    if (Power::isWakingFromSleep() && !wokeFromPIR && zbInitialized) {
        if (currentMode == MODE_ZIGBEE_ONLY) {
            Serial.println("Timer wake in Zigbee Only — sleeping");
            Power::enterDeepSleepTimerOnly(ZIGBEE_REPORT_INTERVAL_S);
        } else if (currentMode == MODE_PIR_AUDIO || currentMode == MODE_PIR_MUTE) {
            Serial.println("Timer wake in PIR mode — sleeping");
            Power::enterDeepSleepWithTimer(ZIGBEE_REPORT_INTERVAL_S);
        }
    }
    // PIR modes: sleep after inactivity with timer for hourly zigbee
    if ((currentMode == MODE_PIR_AUDIO || currentMode == MODE_PIR_MUTE) &&
        Power::getInactiveMs() >= INACTIVITY_TIMEOUT) {
        Power::enterDeepSleepWithTimer(ZIGBEE_REPORT_INTERVAL_S);
    }
    // ALWAYS_ON modes: never sleep
}

static void updateScreen() {
    if (currentMode == MODE_ZIGBEE_ONLY) return;
    if (!screenActive) return;
    Tamagotchi::update(lastReading);
}

void loop() {
    M5.update();
    handleButton();
    handlePIR();
    handleSensors();
    handleZigbee();
    handleSleep();
    updateScreen();
    delay(10);
}
