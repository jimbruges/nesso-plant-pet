#pragma once

// ── Pin Definitions ───────────────────────────────────────────────
#define PIR_PIN       2    // LP GPIO2 — EXT1 deep-sleep wakeup capable
#define SDA_PIN       10   // Main I2C bus (soil sensor, expanders, touch)
#define SCL_PIN       8
#define DHT_PIN       4    // Grove port Yellow — DHT data
#define DHT_TYPE      11   // 11=DHT11, 22=DHT22/AM2302
#define BUZZER_PIN    11   // Passive buzzer, PWM-capable

// ── Mood Thresholds (calibrated, defaults) ────────────────────────
// Actual thresholds are computed from calibration in runtime.
// These are the factory defaults before first calibration.
#define SOIL_DRY_DEFAULT    9  // pF — dry soil
#define SOIL_WET_DEFAULT    20  // pF — wet soil
#define SOIL_AIR_DEFAULT    8   // pF — air / no soil
#define TEMP_COLD     10.0 // °C — below this = cold
#define TEMP_HOT      30.0 // °C — above this = hot
#define HUMID_LOW     40.0 // %  — below this = dry air
#define HUMID_HIGH    80.0 // %  — above this = too humid

// ── Timing (ms) ──────────────────────────────────────────────────
#define SENSOR_READ_INTERVAL   2000   // DHT needs 2s between reads
#define INACTIVITY_TIMEOUT     10000  // 10 s before sleep in MODE_SLEEP
#define CHIME_COOLDOWN_MS      800    // debounce only; state changes always beep
#define KEY1_DOUBLE_CLICK_MS   350    // window to detect a KEY1 double-click
#define BLINK_INTERVAL_MS      4000   // eye blink period
#define SURPRISE_DURATION_MS   1500   // how long surprise lasts

// ── Display layout ───────────────────────────────────────────────
#define DISP_W       135
#define DISP_H       240
