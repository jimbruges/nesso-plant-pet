#include "sensors.h"
#include <SparkFun_CY8CMBR3.h>
#include <DHT.h>

#define EXPANDER_E1_ADDR  0x44
#define GROVE_POWER_BIT   5

static SfeCY8CMBR3ArdI2C soilSensor;
static DHT dhtSensor(DHT_PIN, DHT_TYPE);

static bool soilOK = false;
static bool dhtOK  = false;

static float lastTemp = NAN;
static float lastHumid = NAN;
static unsigned long lastDhtRead = 0;
static bool dhtInitialized = false;

void Sensors::setGrovePower(TwoWire &wire, bool on) {
    wire.beginTransmission(EXPANDER_E1_ADDR);
    wire.write(0x01);
    wire.endTransmission();
    wire.requestFrom(EXPANDER_E1_ADDR, (uint8_t)1);
    uint8_t current = wire.read();
    if (on && !(current & (1 << GROVE_POWER_BIT))) {
        wire.beginTransmission(EXPANDER_E1_ADDR);
        wire.write(0x01);
        wire.write(current | (1 << GROVE_POWER_BIT));
        wire.endTransmission();
        Serial.println("Grove power ON");
    } else if (!on && (current & (1 << GROVE_POWER_BIT))) {
        wire.beginTransmission(EXPANDER_E1_ADDR);
        wire.write(0x01);
        wire.write(current & ~(1 << GROVE_POWER_BIT));
        wire.endTransmission();
        Serial.println("Grove power OFF");
    }
}

void Sensors::begin(TwoWire &mainWire) {
    setGrovePower(mainWire, true);
    delay(50);

    dhtSensor.begin();
    dhtInitialized = true;

    soilOK = soilSensor.begin(kCY8CMBR3DefaultAddr, mainWire);
    if (soilOK) {
        soilOK = soilSensor.defaultMoistureSensorInit();
    }
    Serial.printf("Soil sensor: %s\n", soilOK ? "OK" : "FAIL");
}

SensorData Sensors::read() {
    SensorData d;
    d.soilOK = soilOK;
    d.dhtOK  = dhtOK;

    if (soilOK) {
        d.moisturePF = soilSensor.readCapacitancePF();
    } else {
        d.moisturePF = 0;
    }

    if (dhtInitialized && millis() - lastDhtRead >= 2100) {
        float t = dhtSensor.readTemperature();
        float h = dhtSensor.readHumidity();
        lastDhtRead = millis();
        if (!isnan(t) && !isnan(h)) {
            lastTemp = t;
            lastHumid = h;
            dhtOK = true;
        }
    }

    if (dhtOK) {
        d.temperature = lastTemp;
        d.humidity    = lastHumid;
    } else {
        d.temperature = 0;
        d.humidity    = 0;
    }

    return d;
}
