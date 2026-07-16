#pragma once

#include <Arduino.h>
#include <M5Unified.h>
#include "config.h"
#include "sensors.h"
#include "settings.h"

enum Mood : uint8_t {
    MOOD_HAPPY,
    MOOD_THIRSTY,
    MOOD_SOGGY,
    MOOD_COLD,
    MOOD_HOT,
    MOOD_DRY_AIR,
    MOOD_NO_PROBE,
    MOOD_SURPRISED,
    MOOD_SLEEPING
};

namespace Tamagotchi {
    void begin();
    void update(const SensorData& data);
    void drawDataOverlay(const SensorData& data, Mode mode, int batteryPct);
    void onPIRWake();
    void showModeChange(Mode mode);
    void startWaterAnim();
    void showCalibrationText(const char* text);
    void triggerTalking();
    Mood getCurrentMood();
}

// Monstera animation state
static float monsteraLeaf1Phase = 0.0f;
static float monsteraLeaf2Phase = 0.7f;
static float monsteraLeaf3Phase = 1.4f;
static int   monsteraDroopOffset = 0;
static int   monsteraTargetDroop = 0;
static float monsteraSwayAmp = 5.0f;
static float monsteraBounceOffset = 0.0f;

// Idle animation state
static int mouthAnimPhase = 0;        // 0=closed, 1=slight, 2=open, 3=wide
static unsigned long mouthAnimTimer = 0;
static int eyeLookX = 0;              // pupil offset -2..2
static int eyeLookY = 0;
static unsigned long eyeLookTimer = 0;
static bool talking = false;

// Speech bubble
static bool bubbleActive = false;
static unsigned long bubbleStart = 0;
static char bubbleSymbol[8] = "";
static unsigned long lastBubbleTime = 0;

// Spoken line (anthropomorphic speech shown on mood change)
static bool speechActive = false;
static unsigned long speechStart = 0;
static unsigned long speechDur = 0;
static char speechText[32] = "";

// Random idle events
static bool idleEventActive = false;
static unsigned long idleEventStart = 0;
static unsigned long nextIdleEventTime = 0;
enum IdleEvent { IDLE_NONE, IDLE_YAWN, IDLE_SNEEZE, IDLE_STRETCH };
static IdleEvent currentIdleEvent = IDLE_NONE;
