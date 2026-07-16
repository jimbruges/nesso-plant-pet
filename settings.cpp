#include "settings.h"

static RTC_DATA_ATTR Mode savedMode = MODE_ALWAYS_ON;
static RTC_DATA_ATTR bool savedSilent = false;   // true = quiet (no beeps)
static RTC_DATA_ATTR uint8_t savedDryCal = 0;   // 0 = uninitialized
static RTC_DATA_ATTR uint8_t savedWetCal = 0;
static RTC_DATA_ATTR uint8_t savedAirThresh = 0;

#define DEFAULT_DRY_CAL     8
#define DEFAULT_WET_CAL     12
#define DEFAULT_AIR_THRESH  7

void Settings::begin() {
    if (savedDryCal == 0 || savedWetCal == 0) {
        savedDryCal = DEFAULT_DRY_CAL;
        savedWetCal = DEFAULT_WET_CAL;
        savedAirThresh = DEFAULT_AIR_THRESH;
    }
    Serial.printf("Mode: %d | Cal: dry=%d wet=%d air=%d\n",
                  savedMode, savedDryCal, savedWetCal, savedAirThresh);
}

Mode Settings::getMode() {
    return savedMode;
}

bool Settings::isSilent() {
    return savedSilent;
}

// Cycle order on each KEY2 press:
//   1) SILENT + AUTO SLEEP
//   2) SILENT + ALWAYS ON
//   3) ALWAYS ON  (sound on)
//   4) AUTO SLEEP (sound on)
//   -> back to 1
void Settings::toggleMode() {
    if (savedSilent) {
        if (savedMode == MODE_SLEEP) {
            savedMode = MODE_ALWAYS_ON;        // SILENT+SLEEP -> SILENT+ALWAYS
        } else {
            savedSilent = false;              // SILENT+ALWAYS -> ALWAYS ON
        }
    } else {
        if (savedMode == MODE_ALWAYS_ON) {
            savedMode = MODE_SLEEP;           // ALWAYS ON -> AUTO SLEEP
        } else {
            savedSilent = true;               // AUTO SLEEP -> SILENT+SLEEP
            savedMode = MODE_SLEEP;
        }
    }
    Serial.printf("Mode: %d | Silent: %d\n", savedMode, savedSilent);
}

void Settings::calibrateWet(uint8_t pF) {
    savedWetCal = pF;
    if (savedDryCal >= savedWetCal) {
        savedDryCal = savedWetCal - 2;
    }
    savedAirThresh = savedDryCal > 1 ? savedDryCal - 1 : 1;
    Serial.printf("Cal wet: %u pF (dry=%u wet=%u air=%u)\n",
                  pF, savedDryCal, savedWetCal, savedAirThresh);
}

void Settings::calibrateDry(uint8_t pF) {
    savedDryCal = pF;
    if (savedWetCal <= savedDryCal) {
        savedWetCal = savedDryCal + 2;
    }
    savedAirThresh = savedDryCal > 1 ? savedDryCal - 1 : 1;
    Serial.printf("Cal dry: %u pF (dry=%u wet=%u air=%u)\n",
                  pF, savedDryCal, savedWetCal, savedAirThresh);
}

void Settings::calibrateAir(uint8_t pF) {
    // One above the reading so the air value itself (moisturePF < airThresh)
    // is detected as "in air" rather than falling through to a soil mood.
    savedAirThresh = (pF < 255) ? pF + 1 : 255;
    // Air must read lower than dry soil, or "in air" would never trigger.
    if (savedAirThresh >= savedDryCal) {
        savedAirThresh = (savedDryCal > 1) ? savedDryCal - 1 : 1;
    }
    Serial.printf("Cal air: %u pF (dry=%u wet=%u air=%u)\n",
                  pF, savedDryCal, savedWetCal, savedAirThresh);
}

void Settings::resetCalibration() {
    savedDryCal = DEFAULT_DRY_CAL;
    savedWetCal = DEFAULT_WET_CAL;
    savedAirThresh = DEFAULT_AIR_THRESH;
    Serial.printf("Cal reset: dry=%u wet=%u air=%u\n",
                  savedDryCal, savedWetCal, savedAirThresh);
}

uint8_t Settings::getDryCal()    { return savedDryCal; }
uint8_t Settings::getWetCal()    { return savedWetCal; }
uint8_t Settings::getAirThresh() { return savedAirThresh; }
