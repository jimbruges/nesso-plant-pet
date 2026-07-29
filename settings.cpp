#include "settings.h"
#include "config.h"   // use SOIL_*_DEFAULT from config.h

static RTC_DATA_ATTR Mode savedMode = MODE_PIR_AUDIO;
static RTC_DATA_ATTR uint8_t savedDryCal = 0;   // 0 = uninitialized
static RTC_DATA_ATTR uint8_t savedWetCal = 0;
static RTC_DATA_ATTR uint8_t savedAirThresh = 0;

void Settings::begin() {
    if (savedDryCal == 0 || savedWetCal == 0) {
        savedDryCal = SOIL_DRY_DEFAULT;
        savedWetCal = SOIL_WET_DEFAULT;
        savedAirThresh = SOIL_AIR_DEFAULT;
    }
    Serial.printf("Mode: %d | Cal: dry=%d wet=%d air=%d\n",
                  savedMode, savedDryCal, savedWetCal, savedAirThresh);
}

Mode Settings::getMode() {
    return savedMode;
}

// Cycle order on each KEY2 press:
//   1) PIR + AUDIO   (default)
//   2) PIR + MUTE
//   3) ALWAYS ON + AUDIO
//   4) ALWAYS ON + MUTE
//   5) ZIGBEE ONLY   (deep sleep, no UI)
//   -> back to 1
void Settings::toggleMode() {
    savedMode = (Mode)((savedMode + 1) % 5);
    Serial.printf("Mode: %d\n", savedMode);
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
    savedDryCal = SOIL_DRY_DEFAULT;
    savedWetCal = SOIL_WET_DEFAULT;
    savedAirThresh = SOIL_AIR_DEFAULT;
    Serial.printf("Cal reset: dry=%u wet=%u air=%u\n",
                  savedDryCal, savedWetCal, savedAirThresh);
}

uint8_t Settings::getDryCal()    { return savedDryCal; }
uint8_t Settings::getWetCal()    { return savedWetCal; }
uint8_t Settings::getAirThresh() { return savedAirThresh; }
