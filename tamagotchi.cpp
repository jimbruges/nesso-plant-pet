#include "tamagotchi.h"
#include "power.h"

static Mood currentMood = MOOD_HAPPY;
static Mood lastMood    = MOOD_HAPPY;
static unsigned long lastChimeTime = 0;
static unsigned long surpriseStart = 0;
static bool surpriseActive = false;
static unsigned long lastBlinkTime = 0;
static bool eyesClosed = false;
static unsigned long lastFrameTime = 0;

static bool waterAnimActive = false;
static unsigned long waterAnimStart = 0;

static bool calibTextActive = false;
static unsigned long calibTextStart = 0;
static char calibTextBuf[16] = "";

static Mode  lastModeShown = MODE_PIR_AUDIO;
static unsigned long modeFlashStart = 0;
static bool  modeFlashActive = false;

static unsigned long frameCount = 0;

static int dropY[3] = {-1, -1, -1};
static int dropX[3] = {0, 0, 0};
static unsigned long lastDropSpawn = 0;

static int steamY[3] = {-1, -1, -1};
static int steamX[3] = {0, 0, 0};
static unsigned long lastSteamSpawn = 0;

static M5Canvas sprite(&M5.Display);

// Monstera animation state
static float monsteraLeaf1Phase = 0.0f;
static float monsteraLeaf2Phase = 0.7f;
static float monsteraLeaf3Phase = 1.4f;
static int   monsteraDroopOffset = 0;
static int   monsteraTargetDroop = 0;
static float monsteraSwayAmp = 5.0f;
static float monsteraBounceOffset = 0.0f;

// Idle animation state
static int mouthAnimPhase = 0;
static unsigned long mouthAnimTimer = 0;
static int eyeLookX = 0;
static int eyeLookY = 0;
static unsigned long eyeLookTimer = 0;
static bool talking = false;

// Spoken line (anthropomorphic speech shown on mood change)
static bool speechActive = false;
static unsigned long speechStart = 0;
static unsigned long speechDur = 0;
static char speechText[32] = "";

// Periodic "talking" while awake in a steady state
static unsigned long lastChatterTime = 0;
static unsigned long chatterInterval = 20000;

// Random idle events
static bool idleEventActive = false;
static unsigned long idleEventStart = 0;
static unsigned long nextIdleEventTime = 0;
enum IdleEvent { IDLE_NONE, IDLE_YAWN, IDLE_SNEEZE, IDLE_STRETCH };
static IdleEvent currentIdleEvent = IDLE_NONE;

// ── Colour helpers ───────────────────────────────────────────────

static uint16_t moodToPlantColor(Mood mood) {
    switch (mood) {
        case MOOD_HAPPY:     return 0x04E0;
        case MOOD_THIRSTY:   return 0xAFE0;
        case MOOD_SOGGY:     return 0x0340;
        case MOOD_COLD:      return 0x5140;
        case MOOD_HOT:       return 0xEA00;
        case MOOD_DRY_AIR:   return 0x8BC0;
        case MOOD_NO_PROBE:  return 0x8200;
        case MOOD_SURPRISED: return 0xFFE0;
        case MOOD_SLEEPING:  return 0x0320;
        default:             return 0x04E0;
    }
}

static uint16_t moodToStemColor(Mood mood) {
    switch (mood) {
        case MOOD_HAPPY:     return 0x0320;
        case MOOD_THIRSTY:   return 0x8300;
        case MOOD_SOGGY:     return 0x0280;
        case MOOD_COLD:      return 0x4100;
        case MOOD_HOT:       return 0x8180;
        case MOOD_DRY_AIR:   return 0x6920;
        case MOOD_NO_PROBE:  return 0x4A49;
        case MOOD_SURPRISED: return 0x8300;
        case MOOD_SLEEPING:  return 0x0280;
        default:             return 0x0320;
    }
}

static uint16_t moodToHighlightColor(Mood mood) {
    switch (mood) {
        case MOOD_HAPPY:     return 0x07E0;
        case MOOD_THIRSTY:   return 0xCFE0;
        case MOOD_COLD:      return 0x87FF;
        case MOOD_HOT:       return 0xFBE0;
        default:             return 0x07E0;
    }
    return 0x07E0;
}

static uint16_t moodToPotColor(Mood mood) {
    switch (mood) {
        case MOOD_HAPPY:     return 0xA140;
        case MOOD_THIRSTY:   return 0x8920;
        case MOOD_SOGGY:     return 0x6920;
        case MOOD_COLD:      return 0x6B4D;
        case MOOD_HOT:       return 0xC180;
        case MOOD_DRY_AIR:   return 0x81E0;
        case MOOD_NO_PROBE:  return 0x4A49;
        case MOOD_SURPRISED: return 0xA140;
        case MOOD_SLEEPING:  return 0x6920;
        default:             return 0xA140;
    }
}

// ── 8-bit animated background (lava lamp) ────────────────────────

static void drawBackground(Mood mood, unsigned long frame) {
    // Soft base colours per mood
    uint16_t base, blob1, blob2, blob3;
    switch (mood) {
        case MOOD_HAPPY:
            base  = 0x12A1; blob1 = 0x1AE4; blob2 = 0x1622; blob3 = 0x0D61; break;
        case MOOD_THIRSTY:
            base  = 0x3AE0; blob1 = 0x4BC0; blob2 = 0x4380; blob3 = 0x3300; break;
        case MOOD_SOGGY:
            base  = 0x0D35; blob1 = 0x19F1; blob2 = 0x1555; blob3 = 0x0C13; break;
        case MOOD_COLD:
            base  = 0x2909; blob1 = 0x3DEF; blob2 = 0x354E; blob3 = 0x20C7; break;
        case MOOD_HOT:
            base  = 0x5140; blob1 = 0x79E0; blob2 = 0x69C0; blob3 = 0x4920; break;
        case MOOD_DRY_AIR:
            base  = 0x2A00; blob1 = 0x4AE0; blob2 = 0x3A80; blob3 = 0x29C0; break;
        case MOOD_SLEEPING:
            base  = 0x0804; blob1 = 0x100A; blob2 = 0x0C08; blob3 = 0x0806; break;
        case MOOD_NO_PROBE:
            base  = 0x18C6; blob1 = 0x294A; blob2 = 0x2108; blob3 = 0x18C6; break;
        case MOOD_SURPRISED:
            base  = 0x1AE0; blob1 = 0x2FE0; blob2 = 0x27C0; blob3 = 0x1780; break;
        default:
            base  = 0x12A1; blob1 = 0x1AE4; blob2 = 0x1622; blob3 = 0x0D61; break;
    }

    sprite.fillScreen(base);

    float t = frame * 0.02f;
    int h = DISP_H - 22;  // stop above data bar

    // Blob 1 — large, slow drift
    int b1x = (int)(67 + sin(t * 0.7f) * 30);
    int b1y = (int)(h/2 + cos(t * 0.5f) * (h/4));
    sprite.fillEllipse(b1x, b1y, 38, 28, blob1);

    // Blob 2 — medium, offset phase
    int b2x = (int)(40 + cos(t * 0.6f + 1.0f) * 25);
    int b2y = (int)(h/3 + sin(t * 0.4f + 2.0f) * (h/5));
    sprite.fillEllipse(b2x, b2y, 30, 22, blob2);

    // Blob 3 — smaller, faster
    int b3x = (int)(95 + sin(t * 0.9f + 3.0f) * 20);
    int b3y = (int)(h*0.6 + cos(t * 0.7f + 1.5f) * (h/6));
    sprite.fillEllipse(b3x, b3y, 24, 18, blob3);

    // Blob 4 — tall thin vertical drift (lava lamp column feel)
    int b4x = (int)(67 + cos(t * 0.3f) * 15);
    int b4y = (int)(h*0.45 + sin(t * 0.35f) * (h/3));
    sprite.fillEllipse(b4x, b4y, 18, 32, blob1);

    // Blob 5 — small accent blob
    int b5x = (int)(110 + sin(t * 0.8f + 4.0f) * 18);
    int b5y = (int)(h*0.35 + cos(t * 0.55f + 3.0f) * (h/5));
    sprite.fillEllipse(b5x, b5y, 20, 15, blob2);

    // Soft highlight blobs (lighter, adds depth)
    sprite.fillEllipse(b1x + 5, b1y - 4, 12, 8, blob2);
    sprite.fillEllipse(b3x - 3, b3y + 2, 8, 6, blob1);
}

// ── Buzzer ───────────────────────────────────────────────────────

static void playTone(int freq, int dur) {
    ledcChangeFrequency(BUZZER_PIN, freq, 8);
    ledcWrite(BUZZER_PIN, 128);
    delay(dur);
    ledcWrite(BUZZER_PIN, 0);
}

// A short, warbling "robot syllable" — a quick pitch wobble so each blip
// sounds synthetic and babbly rather than a clean musical tone.
static void robotSyllable(int baseFreq, int dur) {
    int f = baseFreq + random(-baseFreq / 5, baseFreq / 5);
    if (f < 120) f = 120;
    int wob = random(-40, 40);
    ledcChangeFrequency(BUZZER_PIN, f, 8);
    ledcWrite(BUZZER_PIN, 100 + random(0, 50));
    delay(dur / 2);
    ledcChangeFrequency(BUZZER_PIN, f + wob, 8);
    delay(dur / 2);
    ledcWrite(BUZZER_PIN, 0);
}

// Babbling-robot chirp: a randomized run of syllables whose average pitch
// and direction depend on the mood, so every state change sounds different.
static void babble(int baseFreq, int syllables, bool rising, int gap) {
    for (int i = 0; i < syllables; i++) {
        int f = baseFreq + (rising ? i * 70 : -i * 35);
        robotSyllable(f, random(45, 95));
        delay(gap + random(0, 50));
    }
}

static void playChime(Mood mood) {
    Mode m = Settings::getMode();
    if (m == MODE_PIR_MUTE || m == MODE_ALWAYS_ON_MUTE) return;
    unsigned long now = millis();
    if (now - lastChimeTime < CHIME_COOLDOWN_MS && mood != MOOD_SURPRISED) return;
    lastChimeTime = now;

    switch (mood) {
        case MOOD_HAPPY:
            babble(620, 3, true, 30);          // cheerful little warble-up
            break;
        case MOOD_THIRSTY:
            babble(520, 2, false, 60);         // droopy, descending whine
            break;
        case MOOD_SOGGY:
            babble(300, 3, false, 40);         // gurgly, low and wobbly
            break;
        case MOOD_COLD:
            babble(420, 4, false, 20);         // chattery, fast shivers
            break;
        case MOOD_HOT:
            babble(820, 3, true, 25);          // panicky high bleat
            break;
        case MOOD_DRY_AIR:
            babble(560, 2, false, 50);         // brittle, crackly
            break;
        case MOOD_NO_PROBE:
            babble(720, 4, true, 15);          // glitchy error gibberish
            break;
        case MOOD_SURPRISED:
            robotSyllable(1047, 120);          // single "bloop!"
            break;
        default:
            break;
    }
}

// ── Mood calculation ─────────────────────────────────────────────

static Mood calcMood(const SensorData& data) {
    if (!data.soilOK) return MOOD_NO_PROBE;

    uint8_t airThresh  = Settings::getAirThresh();
    uint8_t dryCal     = Settings::getDryCal();
    uint8_t wetCal     = Settings::getWetCal();

    if (data.moisturePF < airThresh) return MOOD_SLEEPING;

    uint8_t range = wetCal - dryCal;
    uint8_t quarter = range / 4;
    if (quarter < 1) quarter = 1;
    uint8_t thirstyThresh = dryCal + quarter;
    uint8_t soggyThresh   = wetCal - quarter;

    if (data.moisturePF < thirstyThresh) return MOOD_THIRSTY;
    if (data.moisturePF > soggyThresh)   return MOOD_SOGGY;

    if (data.dhtOK) {
        if (data.temperature < TEMP_COLD) return MOOD_COLD;
        if (data.temperature > TEMP_HOT)  return MOOD_HOT;
        if (data.humidity < HUMID_LOW)    return MOOD_DRY_AIR;
    }
    return MOOD_HAPPY;
}

// ── Monstera leaf drawing ────────────────────────────────────────

static uint16_t currentStemColor = 0x0320;

// Keep the plant itself visually stable while the background and character
// mood change. The mood is still communicated by the face and animations.
static const uint16_t MONSTERA_LEAF_COLOR = 0x04E0;
static const uint16_t MONSTERA_LEAF_HIGHLIGHT = 0x07E0;
static const uint16_t MONSTERA_STEM_COLOR = 0x03A0;
static const uint16_t MONSTERA_HOLE_COLOR = 0x0200;
static const uint16_t MONSTERA_DRY_LEAF_COLOR = 0x8A20;
static const uint16_t MONSTERA_DRY_HIGHLIGHT = 0xB3A0;

// A leaf is built around a sloping midrib. Ellipses make the lobes rounded at
// this small resolution; background cuts between them create the characteristic
// heart-shaped Monstera silhouette without requiring a large bitmap asset.
static void drawMonsteraLeaf(int baseX, int baseY, int tipX, int tipY,
                             int width, uint16_t color, uint16_t bg,
                             uint16_t highlight, int droop) {
    float dx = (float)(tipX - baseX);
    float dy = (float)(tipY - baseY + droop);
    float length = sqrt(dx * dx + dy * dy);
    if (length < 1.0f) return;

    float ux = dx / length;
    float uy = dy / length;
    float px = -uy;
    float py = ux;

    // Petiole and the thicker central blade.
    sprite.drawLine(baseX, baseY, tipX, tipY + droop, currentStemColor);
    sprite.drawLine(baseX, baseY, tipX, tipY + droop, highlight);

    const float stations[] = {0.18f, 0.38f, 0.58f, 0.76f};
    const int lobeRadii[] = {width / 3, width / 2, width / 2, width / 3};
    for (int i = 0; i < 4; i++) {
        float s = stations[i];
        int mx = (int)(baseX + dx * s);
        int my = (int)(baseY + (tipY - baseY + droop) * s);
        int radius = lobeRadii[i];
        int along = (i == 0) ? 3 : 5;

        // Opposing lobes taper toward the pointed tip.
        int lx = (int)(mx + px * (radius * 0.72f));
        int ly = (int)(my + py * (radius * 0.72f));
        int rx = (int)(mx - px * (radius * 0.72f));
        int ry = (int)(my - py * (radius * 0.72f));
        sprite.fillEllipse(lx, ly, radius, along + 2, color);
        sprite.fillEllipse(rx, ry, radius, along + 2, color);

        // Narrow veins from the midrib into each lobe.
        sprite.drawLine(mx, my, lx, ly, highlight);
        sprite.drawLine(mx, my, rx, ry, highlight);

        // Deep sinuses separate adjacent lobes. They stop short of the midrib,
        // which is how mature Monstera leaves retain their continuous center.
        if (i < 3) {
            float next = stations[i + 1];
            int sx = (int)(baseX + dx * ((s + next) * 0.5f));
            int sy = (int)(baseY + (tipY - baseY + droop) * ((s + next) * 0.5f));
            int cut = radius / 2 + 2;
            // Rounded gaps preserve the broad, lobed Monstera silhouette.
            sprite.fillEllipse((int)(sx + px * cut), (int)(sy + py * cut), cut, 3, bg);
            sprite.fillEllipse((int)(sx - px * cut), (int)(sy - py * cut), cut, 3, bg);
        }

        // Fenestrations sit beside the midrib, not on the outside edge.
        if (i > 0) {
            int holeX = (int)(mx + px * (radius * 0.28f));
            int holeY = (int)(my + py * (radius * 0.28f));
            sprite.fillEllipse(holeX, holeY, 2 + (i == 1), 4, bg);
            holeX = (int)(mx - px * (radius * 0.28f));
            holeY = (int)(my - py * (radius * 0.28f));
            sprite.fillEllipse(holeX, holeY, 2 + (i == 2), 4, bg);
        }
    }

    // A pointed leaf tip and a small glossy highlight on the upper surface.
    sprite.fillTriangle(tipX, tipY + droop,
                        (int)(tipX - ux * 8 + px * 3),
                        (int)(tipY + droop - uy * 8 + py * 3),
                        (int)(tipX - ux * 8 - px * 3),
                        (int)(tipY + droop - uy * 8 - py * 3), color);
    int shineX = (int)(baseX + dx * 0.46f + px * 2);
    int shineY = (int)(baseY + (tipY - baseY + droop) * 0.46f + py * 2);
    sprite.drawLine(shineX, shineY, shineX + (int)(ux * 5), shineY + (int)(uy * 5), highlight);
}

// ── Monstera plant render ────────────────────────────────────────

static void drawMonsteraPlant(int cx, int plantTop, int plantBot,
                               uint16_t leafColor, uint16_t stemCol,
                               uint16_t highlight, uint16_t bg,
                               float leaf1, float leaf2, float leaf3,
                               int droop, Mood mood) {
    currentStemColor = MONSTERA_STEM_COLOR;
    uint16_t renderLeafColor = (mood == MOOD_THIRSTY)
                              ? MONSTERA_DRY_LEAF_COLOR : MONSTERA_LEAF_COLOR;
    uint16_t renderHighlight = (mood == MOOD_THIRSTY)
                             ? MONSTERA_DRY_HIGHLIGHT : MONSTERA_LEAF_HIGHLIGHT;

    int swayL = (int)(sin(leaf1) * 4);
    int swayR = (int)(sin(leaf2) * 4);
    int swayT = (int)(sin(leaf3) * 3);

    // A real Monstera has a single upright rachis with petioles alternating
    // up the stem. Draw the rear petioles and leaves first for depth.
    // Continue below plantBot so the pot rim/soil covers the lower end
    // without leaving a visible gap above the pot.
    sprite.fillRoundRect(cx - 3, plantTop + 25, 6, plantBot - plantTop + 18, 3, MONSTERA_STEM_COLOR);
    sprite.drawLine(cx - 1, plantTop + 56, cx - 34 + swayL, plantTop + 28 + droop / 3, MONSTERA_STEM_COLOR);
    sprite.drawLine(cx + 1, plantTop + 47, cx + 35 + swayR, plantTop + 25 + droop / 3, MONSTERA_STEM_COLOR);
    sprite.drawLine(cx - 1, plantTop + 38, cx - 14 + swayT, plantTop + 3 + droop / 4, MONSTERA_STEM_COLOR);

    // Keep the mature leaves separated so their silhouettes remain readable.
    drawMonsteraLeaf(cx - 2, plantTop + 56, cx - 49 + swayL, plantTop + 22,
                     16, renderLeafColor, MONSTERA_HOLE_COLOR,
                     renderHighlight, droop);
    drawMonsteraLeaf(cx + 2, plantTop + 47, cx + 49 + swayR, plantTop + 18,
                     17, renderLeafColor, MONSTERA_HOLE_COLOR,
                     renderHighlight, droop);
    drawMonsteraLeaf(cx - 1, plantTop + 38, cx - 22 + swayT, plantTop + 1,
                     12, renderLeafColor, MONSTERA_HOLE_COLOR,
                     renderHighlight, droop / 2);

    // A small upright crown leaf fills the center without merging the side leaves.
    sprite.drawLine(cx, plantTop + 34, cx + 7 + swayT, plantTop + 7, MONSTERA_STEM_COLOR);
    drawMonsteraLeaf(cx + 3, plantTop + 34, cx + 10 + swayT, plantTop - 4,
                     11, renderLeafColor, MONSTERA_HOLE_COLOR,
                     renderHighlight, droop / 2);

    // Aerial roots (NO_PROBE)
    if (mood == MOOD_NO_PROBE) {
        sprite.drawLine(cx - 1, plantTop + 50, cx - 6, plantTop + 70, 0x6920);
        sprite.drawLine(cx + 1, plantTop + 45, cx + 5, plantTop + 65, 0x6920);
        sprite.drawLine(cx, plantTop + 55, cx + 4, plantTop + 72, 0x6920);
    }
}

// ── Pot drawing ──────────────────────────────────────────────────

static void drawPot(int cx, int topY, uint16_t potColor, uint16_t soilColor,
                     int waterLevel) {
    // Rim
    sprite.fillRoundRect(cx - 30, topY, 60, 8, 3, potColor);
    // Body
    sprite.fillRoundRect(cx - 24, topY + 8, 48, 50, 4, potColor);
    // Soil surface
    sprite.fillRoundRect(cx - 22, topY + 6, 44, 6, 2, soilColor);

    // Water level inside pot (for soggy / drowning)
    if (waterLevel > 0) {
        int potInnerTop = topY + 12;
        int potInnerBot = topY + 56;
        int potH = potInnerBot - potInnerTop;
        int waterH = potH * waterLevel / 100;
        int waterTop = potInnerBot - waterH;

        // Water body
        sprite.fillRoundRect(cx - 20, waterTop, 40, waterH, 2, 0x001F);

        // Animated wavy surface
        for (int x = cx - 18; x < cx + 18; x += 3) {
            int wave = (int)(sin((x + frameCount * 2) * 0.2f) * 1.5f);
            sprite.drawPixel(x, waterTop + wave, 0x3DEF);
        }

        // Small bubbles
        if (waterLevel > 40) {
            int bx1 = cx - 8 + (int)(sin(frameCount * 0.1f) * 6);
            int by1 = waterTop + 4 + (int)(sin(frameCount * 0.15f) * 3);
            sprite.fillCircle(bx1, by1, 1, 0x7BEF);
            int bx2 = cx + 5 + (int)(cos(frameCount * 0.08f) * 5);
            int by2 = waterTop + 8 + (int)(cos(frameCount * 0.12f) * 2);
            sprite.fillCircle(bx2, by2, 1, 0x7BEF);
        }
    }
}

// ── Face drawing ─────────────────────────────────────────────────

static void drawEyesHappy(int cx, int cy, bool closed, int lookX, int lookY) {
    if (closed) {
        sprite.drawLine(cx - 14, cy, cx - 6, cy, WHITE);
        sprite.drawLine(cx + 6, cy, cx + 14, cy, WHITE);
    } else {
        sprite.fillCircle(cx - 10, cy, 5, WHITE);
        sprite.fillCircle(cx + 10, cy, 5, WHITE);
        sprite.fillCircle(cx - 10 + lookX, cy + lookY, 2, BLACK);
        sprite.fillCircle(cx + 10 + lookX, cy + lookY, 2, BLACK);
    }
}

static void drawMouthHappy(int cx, int cy, int phase) {
    if (phase == 0) {
        for (int i = -8; i <= 8; i++) {
            int yOff = (abs(i) > 6) ? -1 : (abs(i) > 3 ? 0 : 1);
            sprite.drawPixel(cx + i, cy + yOff, WHITE);
            if (yOff > 0) sprite.drawPixel(cx + i, cy + yOff + 1, WHITE);
        }
    } else if (phase == 1) {
        sprite.drawLine(cx - 3, cy, cx + 3, cy, WHITE);
    } else if (phase == 2) {
        sprite.drawCircle(cx, cy + 1, 3, WHITE);
        sprite.fillCircle(cx, cy + 1, 1, BLACK);
    } else {
        sprite.fillEllipse(cx, cy + 1, 5, 4, WHITE);
        sprite.fillEllipse(cx, cy + 1, 3, 2, BLACK);
    }
}

static void drawEyesSad(int cx, int cy) {
    sprite.fillCircle(cx - 10, cy - 1, 5, WHITE);
    sprite.fillCircle(cx + 10, cy - 1, 5, WHITE);
    sprite.fillCircle(cx - 10, cy - 1, 2, BLACK);
    sprite.fillCircle(cx + 10, cy - 1, 2, BLACK);
    sprite.drawLine(cx - 16, cy - 9, cx - 4, cy - 6, WHITE);
    sprite.drawLine(cx + 4, cy - 6, cx + 16, cy - 9, WHITE);
}

static void drawMouthSad(int cx, int cy) {
    for (int i = -8; i <= 8; i++) {
        int yOff = (abs(i) > 6) ? 1 : (abs(i) > 3) ? 0 : -1;
        sprite.drawPixel(cx + i, cy + yOff, WHITE);
    }
}

static void drawEyesCold(int cx, int cy) {
    sprite.drawLine(cx - 14, cy, cx - 6, cy, WHITE);
    sprite.drawLine(cx + 6, cy, cx + 14, cy, WHITE);
}

static void drawMouthCold(int cx, int cy) {
    sprite.drawCircle(cx, cy, 3, WHITE);
}

static void drawEyesHot(int cx, int cy) {
    sprite.fillCircle(cx - 10, cy, 6, WHITE);
    sprite.fillCircle(cx + 10, cy, 6, WHITE);
    sprite.fillCircle(cx - 10, cy, 3, BLACK);
    sprite.fillCircle(cx + 10, cy, 3, BLACK);
}

static void drawMouthHot(int cx, int cy) {
    sprite.fillCircle(cx, cy + 3, 4, WHITE);
    sprite.fillCircle(cx, cy + 3, 2, BLACK);
}

static void drawEyesSurprised(int cx, int cy) {
    sprite.fillCircle(cx - 12, cy, 7, WHITE);
    sprite.fillCircle(cx + 12, cy, 7, WHITE);
    sprite.fillCircle(cx - 12, cy, 3, BLACK);
    sprite.fillCircle(cx + 12, cy, 3, BLACK);
}

static void drawMouthSurprised(int cx, int cy) {
    sprite.drawCircle(cx, cy + 5, 4, WHITE);
}

static void drawEyesNoProbe(int cx, int cy) {
    sprite.drawLine(cx - 14, cy - 4, cx - 6, cy + 4, WHITE);
    sprite.drawLine(cx - 6, cy - 4, cx - 14, cy + 4, WHITE);
    sprite.drawLine(cx + 6, cy - 4, cx + 14, cy + 4, WHITE);
    sprite.drawLine(cx + 14, cy - 4, cx + 6, cy + 4, WHITE);
}

static void drawMouthNoProbe(int cx, int cy) {
    for (int i = -7; i <= 7; i++) {
        int yOff = (i % 3 == 0) ? -1 : (i % 3 == 1) ? 1 : 0;
        sprite.drawPixel(cx + i, cy + yOff, WHITE);
    }
}

static void drawCheeks(int cx, int cy, uint16_t color) {
    sprite.fillCircle(cx - 22, cy + 3, 4, color);
    sprite.fillCircle(cx + 22, cy + 3, 4, color);
}

static void drawSweatDrop(int cx, int cy) {
    sprite.fillCircle(cx + 26, cy - 6, 3, TFT_CYAN);
    sprite.drawPixel(cx + 26, cy - 2, TFT_CYAN);
}

static void drawZzz(int cx, int topY) {
    static unsigned long lastZ = 0;
    static int zPhase = 0;
    unsigned long now = millis();
    if (now - lastZ > 800) {
        lastZ = now;
        zPhase = (zPhase + 1) % 3;
    }
    sprite.setTextSize(2);
    sprite.setTextColor(DARKGREY);
    for (int i = 0; i <= zPhase; i++) {
        int x = cx + 18 + i * 12;
        int y = topY - 10 - i * 14;
        sprite.drawChar(x, y, 'Z', DARKGREY, BLACK, 2);
    }
    sprite.setTextSize(1);
}

static void drawHeart(int x, int y, int size, uint16_t color) {
    sprite.fillCircle(x - size/3, y - size/4, size/3, color);
    sprite.fillCircle(x + size/3, y - size/4, size/3, color);
    sprite.fillTriangle(x - size/2, y, x + size/2, y, x, y + size/2, color);
}

static void drawBubble(int x, int y, const char* text) {
    int len = strlen(text);
    int w = len * 6 + 10;
    sprite.fillRoundRect(x - w/2, y - 11, w, 22, 5, WHITE);
    sprite.drawRoundRect(x - w/2, y - 11, w, 22, 5, DARKGREY);
    sprite.setTextSize(1);
    sprite.setTextColor(BLACK, WHITE);
    sprite.setTextDatum(MC_DATUM);
    sprite.drawString(text, x, y);
    sprite.setTextDatum(TL_DATUM);
}

// What the plant "says" when it enters each mood. Kept short to fit the
// little speech bubble so it reads as a babbling, needy robot-plant.
// Several lines per mood so the plant never repeats itself. A random one is
// picked each time it speaks.
static const char* pickSpeech(Mood mood) {
    switch (mood) {
        case MOOD_HAPPY: {
            static const char* lines[] = {
                "I'm thriving!", "Feeling leafy!", "Best day ever!",
                "I'm so happy!", "Hello sunshine!"};
            return lines[random(0, 5)];
        }
        case MOOD_THIRSTY: {
            static const char* lines[] = {
                "I'm so thirsty!", "Water me!", "I'm too dry!",
                "Need a drink...", "So parched!"};
            return lines[random(0, 5)];
        }
        case MOOD_SOGGY: {
            static const char* lines[] = {
                "I'm drowning!", "Too much water!", "Soggy roots!",
                "Help, floods!", "Glug glug..."};
            return lines[random(0, 5)];
        }
        case MOOD_COLD: {
            static const char* lines[] = {
                "B-b-brrr, cold!", "So chilly!", "F-freezing!",
                "Need a blanket!", "Shivering..."};
            return lines[random(0, 5)];
        }
        case MOOD_HOT: {
            static const char* lines[] = {
                "It's boiling! Phew!", "Too hot!", "Melting here!",
                "So sweaty!", "Need shade!"};
            return lines[random(0, 5)];
        }
        case MOOD_DRY_AIR: {
            static const char* lines[] = {
                "Air's too dry...", "Crispy leaves!", "Humidify me?",
                "Parched air!", "My tips are browning!"};
            return lines[random(0, 5)];
        }
        case MOOD_NO_PROBE: {
            static const char* lines[] = {
                "My probe fell out!", "Probe missing!", "Where's my sensor?",
                "Reattach me!", "I'm unplugged!"};
            return lines[random(0, 5)];
        }
        case MOOD_SURPRISED: {
            static const char* lines[] = {
                "Oh! Hi there!", "Surprise!", "Oh! A human!", "Eeep!"};
            return lines[random(0, 4)];
        }
        case MOOD_SLEEPING: {
            static const char* lines[] = {
                "Shh... sleeping", "Zzz...", "Do not disturb", "Naptime..."};
            return lines[random(0, 4)];
        }
    }
    return "Hmm?";
}

static void setSpeech(const char* text, unsigned long dur) {
    strncpy(speechText, text, sizeof(speechText) - 1);
    speechText[sizeof(speechText) - 1] = '\0';
    speechActive = true;
    speechStart = millis();
    speechDur = dur;
}

// ── Bottom data bar (always visible) ─────────────────────────────

static void drawDataBar(const SensorData& data, int batteryPct, bool pirActive) {
    int barY = DISP_H - 22;   // 22px from bottom
    int barH = 20;
    int sqW = 22;
    int sqH = 16;
    int gap = 3;
    int totalW = 5 * sqW + 4 * gap;
    int startX = (DISP_W - totalW) / 2;

    // Semi-transparent dark strip behind the bar
    sprite.fillRoundRect(startX - 2, barY - 2, totalW + 4, barH + 4, 4, 0x10A2);

    sprite.setTextSize(1);
    sprite.setTextDatum(MC_DATUM);

    for (int i = 0; i < 5; i++) {
        int x = startX + i * (sqW + gap);

        // Square background
        uint16_t sqBg = 0x2104;
        uint16_t sqBorder = 0x4208;
        sprite.fillRoundRect(x, barY, sqW, sqH, 3, sqBg);
        sprite.drawRoundRect(x, barY, sqW, sqH, 3, sqBorder);

        char buf[8];
        const char* icon = "";

        switch (i) {
            case 0: // Temperature — thermometer icon
                icon = "\x07";  // small dot above
                if (data.dhtOK) snprintf(buf, sizeof(buf), "%d\xB0", (int)data.temperature);
                else strcpy(buf, "--");
                sprite.setTextColor(TFT_RED, sqBg);
                break;
            case 1: // Humidity — droplet
                if (data.dhtOK) snprintf(buf, sizeof(buf), "%d%%", (int)data.humidity);
                else strcpy(buf, "--");
                sprite.setTextColor(TFT_CYAN, sqBg);
                break;
            case 2: // Soil pF
                if (data.soilOK) snprintf(buf, sizeof(buf), "%u", data.moisturePF);
                else strcpy(buf, "--");
                sprite.setTextColor(0x87E0, sqBg);
                break;
            case 3: // Battery %
                if (batteryPct >= 0) snprintf(buf, sizeof(buf), "%d%%", batteryPct);
                else strcpy(buf, "--");
                sprite.setTextColor(TFT_GREEN, sqBg);
                break;
            case 4: // PIR — drawn as circle below
                break;
        }

        // PIR — show filled/unfilled circle inside the square
        if (i == 4) {
            if (pirActive) {
                sprite.fillCircle(x + sqW / 2, barY + sqH / 2, 4, TFT_YELLOW);
            } else {
                sprite.drawCircle(x + sqW / 2, barY + sqH / 2, 4, DARKGREY);
            }
            // Label above
            sprite.setTextSize(1);
            sprite.setTextColor(0x6B6D, 0x10A2);
            sprite.drawString("P", x + sqW / 2, barY - 5);
            continue;
        }

        sprite.drawString(buf, x + sqW / 2, barY + sqH / 2 + 1);

        // Tiny icon label above each square
        sprite.setTextSize(1);
        sprite.setTextColor(0x6B6D, 0x10A2);
        const char* labels[] = {"T", "H", "S", "B"};
        sprite.drawString(labels[i], x + sqW / 2, barY - 5);
    }

    sprite.setTextDatum(TL_DATUM);
}

// ── Full character render ────────────────────────────────────────

static void drawCharacter(Mood mood, float temperature,
                           const SensorData& data, int batteryPct, bool pirActive) {
    int cx = DISP_W / 2;
    int plantTop = 30;
    int plantBot = 120;
    int potTop = 125;
    int faceY = 148;
    int bounce = (int)monsteraBounceOffset;

    // Background
    drawBackground(mood, frameCount);

    // Persistent mute indicator (top-left) when in muted mode.
    {
        Mode m = Settings::getMode();
        if (m == MODE_PIR_MUTE || m == MODE_ALWAYS_ON_MUTE) {
            int mx = 6, my = 8;
            sprite.fillTriangle(mx, my - 3, mx, my + 3, mx + 4, my, TFT_RED);
            sprite.fillRect(mx + 4, my - 2, 2, 4, TFT_RED);
            sprite.drawLine(mx + 8, my - 4, mx + 12, my + 4, TFT_RED);
            sprite.drawLine(mx + 12, my - 4, mx + 8, my + 4, TFT_RED);
        }
    }

    uint16_t plantColor = moodToPlantColor(mood);
    uint16_t stemCol    = moodToStemColor(mood);
    uint16_t highlight  = moodToHighlightColor(mood);
    uint16_t potColor   = moodToPotColor(mood);
    uint16_t soilColor  = 0x4208;
    // Background colour for fenestration holes (darker than base)
    uint16_t bg = sprite.color565(0x01, 0x12, 0x00);
    if (mood == MOOD_SLEEPING) bg = 0x0008;
    else if (mood == MOOD_HOT) bg = 0x2000;
    else if (mood == MOOD_SOGGY) bg = 0x0010;
    else if (mood == MOOD_COLD) bg = 0x2104;

    // Water level for soggy mood (drowning)
    int waterLevel = 0;
    if (mood == MOOD_SOGGY) {
        waterLevel = 55 + (int)(sin(frameCount * 0.05f) * 5); // 50-60% full, gently undulating
    }

    // Draw plant (skip when sleeping / in air)
    if (mood != MOOD_SLEEPING) {
        drawMonsteraPlant(cx, plantTop - bounce, plantBot - bounce,
                          plantColor, stemCol, highlight, bg,
                          monsteraLeaf1Phase, monsteraLeaf2Phase,
                          monsteraLeaf3Phase, monsteraDroopOffset, mood);
    }

    drawPot(cx, potTop - bounce, potColor, soilColor, waterLevel);

    // ── Mood face ────────────────────────────────────────────────

    switch (mood) {
        case MOOD_HAPPY:
            drawEyesHappy(cx, faceY - bounce, eyesClosed, eyeLookX, eyeLookY);
            drawMouthHappy(cx, faceY + 16 - bounce, mouthAnimPhase);
            drawCheeks(cx, faceY + 14 - bounce, 0xF81F);
            break;

        case MOOD_THIRSTY:
            drawEyesSad(cx, faceY - bounce);
            drawMouthSad(cx, faceY + 16 - bounce);
            break;

        case MOOD_SOGGY:
            drawEyesSad(cx, faceY - bounce);
            drawMouthSad(cx, faceY + 16 - bounce);
            break;

        case MOOD_COLD:
            drawEyesCold(cx, faceY - bounce);
            drawMouthCold(cx, faceY + 16 - bounce);
            break;

        case MOOD_HOT:
            drawEyesHot(cx, faceY - bounce);
            drawMouthHot(cx, faceY + 16 - bounce);
            drawSweatDrop(cx, faceY - bounce);
            // Steam wisps
            for (int i = 0; i < 3; i++) {
                if (steamY[i] > 0) {
                    sprite.fillCircle(steamX[i], steamY[i] - bounce, 2, WHITE);
                    sprite.fillCircle(steamX[i] + 2, steamY[i] - 3 - bounce, 1, WHITE);
                }
            }
            break;

        case MOOD_DRY_AIR:
            drawEyesSad(cx, faceY - bounce);
            drawMouthSad(cx, faceY + 16 - bounce);
            break;

        case MOOD_NO_PROBE:
            drawEyesNoProbe(cx, faceY - bounce);
            drawMouthNoProbe(cx, faceY + 16 - bounce);
            break;

        case MOOD_SURPRISED:
            drawEyesSurprised(cx, faceY - bounce);
            drawMouthSurprised(cx, faceY + 16 - bounce);
            break;

        case MOOD_SLEEPING:
            sprite.drawLine(cx - 14, faceY - bounce, cx - 6, faceY - bounce, WHITE);
            sprite.drawLine(cx + 6, faceY - bounce, cx + 14, faceY - bounce, WHITE);
            drawZzz(cx, faceY - bounce);
            break;
    }

    // ── Speech bubble ────────────────────────────────────────────

    if (speechActive) {
        drawBubble(cx, plantTop - 6, speechText);
    }

    // ── Idle event overlay ───────────────────────────────────────

    if (idleEventActive) {
        unsigned long elapsed = millis() - idleEventStart;
        if (elapsed > 2000) {
            idleEventActive = false;
        } else if (currentIdleEvent == IDLE_YAWN) {
            sprite.fillEllipse(cx, faceY + 18 - bounce, 6, 5, WHITE);
            sprite.fillEllipse(cx, faceY + 18 - bounce, 4, 3, BLACK);
        } else if (currentIdleEvent == IDLE_STRETCH) {
            sprite.drawLine(cx - 30, faceY - 10 - bounce, cx - 36, faceY - 18 - bounce, WHITE);
            sprite.drawLine(cx + 30, faceY - 10 - bounce, cx + 36, faceY - 18 - bounce, WHITE);
        }
    }

    // ── Water calibration animation ──────────────────────────────

    if (waterAnimActive) {
        unsigned long elapsed = millis() - waterAnimStart;
        if (elapsed > 1200) {
            waterAnimActive = false;
        } else {
            for (int i = 0; i < 5; i++) {
                unsigned long dropStart = i * 180;
                if (elapsed < dropStart) continue;
                unsigned long dropAge = elapsed - dropStart;
                if (dropAge > 800) continue;
                int dx = cx - 16 + i * 8 + (int)(sin(dropAge * 0.015f + i * 1.5f) * 3);
                int dy = plantTop + 35 - (int)(dropAge * 0.04f) - bounce;
                sprite.fillCircle(dx, dy, 2, TFT_CYAN);
                sprite.drawPixel(dx, dy + 3, TFT_CYAN);
            }
        }
    }

    // ── Always-visible data bar at bottom ────────────────────────

    drawDataBar(data, batteryPct, pirActive);

    // ── Calibration / mode flash overlay ─────────────────────────

    if (calibTextActive) {
        unsigned long elapsed = millis() - calibTextStart;
        if (elapsed > 2000) {
            calibTextActive = false;
        } else if (((elapsed / 200) % 2) == 0) {
            int bannerY = DISP_H / 2 - 24;
            sprite.fillRoundRect(4, bannerY, DISP_W - 8, 32, 6, BLACK);
            sprite.drawRoundRect(4, bannerY, DISP_W - 8, 32, 6, TFT_YELLOW);
            sprite.setTextSize(2);
            sprite.setTextColor(TFT_YELLOW, BLACK);
            sprite.setTextDatum(MC_DATUM);
            sprite.drawString(calibTextBuf, DISP_W / 2, bannerY + 16);
            sprite.setTextDatum(TL_DATUM);
            sprite.setTextSize(1);
        }
    }

    if (modeFlashActive) {
        unsigned long elapsed = millis() - modeFlashStart;
        if (elapsed > 2000) {
            modeFlashActive = false;
        } else if (((elapsed / 200) % 2) == 0) {
            const char* label = "";
            const char* sub = "";
            uint16_t color = WHITE;
            switch (lastModeShown) {
                case MODE_PIR_AUDIO:       label = "PIR + AUDIO";  color = TFT_GREENYELLOW; break;
                case MODE_PIR_MUTE:        label = "PIR + MUTE";   color = TFT_YELLOW; break;
                case MODE_ALWAYS_ON_AUDIO: label = "ALWAYS ON";    color = TFT_GREEN;  break;
                case MODE_ALWAYS_ON_MUTE:  label = "ALWAYS ON";    color = TFT_ORANGE; break;
                case MODE_ZIGBEE_ONLY:     label = "ZIGBEE ONLY";  color = TFT_CYAN; sub = "1hr sleep report"; break;
            }
            int bannerY = DISP_H / 2 - 28;
            int bannerH = sub[0] ? 52 : 40;
            sprite.fillRoundRect(4, bannerY, DISP_W - 8, bannerH, 6, BLACK);
            sprite.drawRoundRect(4, bannerY, DISP_W - 8, bannerH, 6, color);
            sprite.setTextDatum(MC_DATUM);
            sprite.setTextSize(2);
            sprite.setTextColor(color, BLACK);
            sprite.drawString(label, DISP_W / 2, bannerY + (sub[0] ? 12 : 14));
            sprite.setTextSize(1);
            if (sub[0]) {
                sprite.setTextColor(DARKGREY, BLACK);
                sprite.drawString(sub, DISP_W / 2, bannerY + 32);
            }
            int mutedY = sub[0] ? bannerY + 44 : bannerY + 32;
            bool muted = (lastModeShown == MODE_PIR_MUTE || lastModeShown == MODE_ALWAYS_ON_MUTE);
            sprite.setTextColor(muted ? TFT_RED : TFT_GREEN, BLACK);
            sprite.drawString(muted ? "MUTED" : "SOUND ON", DISP_W / 2, mutedY);
            sprite.setTextDatum(TL_DATUM);
            sprite.setTextSize(1);
        }
    }

    // ── Bounce decay ─────────────────────────────────────────────

    if (monsteraBounceOffset > 0.5f) {
        monsteraBounceOffset *= 0.85f;
    } else {
        monsteraBounceOffset = 0;
    }
}

// ── Public API ───────────────────────────────────────────────────

void Tamagotchi::begin() {
    ledcAttach(BUZZER_PIN, 2000, 8);
    ledcWrite(BUZZER_PIN, 0);

    sprite.createSprite(DISP_W, DISP_H);
    sprite.setTextDatum(TL_DATUM);

    currentMood = MOOD_HAPPY;
    lastMood = MOOD_HAPPY;
}

// Draw + push the current frame right now. Used to show a speech
// bubble at the exact instant a beep starts, before the blocking
// playChime() delay would otherwise delay it (and let the 200ms
// render throttle drop the frame).
static void pushFrame(const SensorData& data) {
    bool pirNow = digitalRead(PIR_PIN);
    drawCharacter(currentMood, data.temperature, data,
                  Power::getBatteryLevel(), pirNow);
    sprite.pushSprite(&M5.Display, 0, 0);
    lastFrameTime = millis();
}

void Tamagotchi::update(const SensorData& data) {
    unsigned long now = millis();

    if (surpriseActive && (now - surpriseStart > SURPRISE_DURATION_MS)) {
        surpriseActive = false;
    }

    Mood newMood;
    if (surpriseActive) {
        newMood = MOOD_SURPRISED;
    } else {
        newMood = calcMood(data);
    }

    if (newMood != currentMood) {
        lastMood = currentMood;
        currentMood = newMood;
        setSpeech(pickSpeech(currentMood), 3500); // say what's wrong first
        pushFrame(data);                              // show the bubble NOW
        playChime(currentMood);                       // beep (muted if SILENT)
        talking = true;
        mouthAnimPhase = 1;
        mouthAnimTimer = now;
        lastChatterTime = now;   // don't immediately re-chatter after a change
    }

    // Eye blink
    if (now - lastBlinkTime > BLINK_INTERVAL_MS) {
        eyesClosed = true;
        lastBlinkTime = now;
    } else if (eyesClosed && (now - lastBlinkTime > 150)) {
        eyesClosed = false;
    }

    // ── Monstera leaf animation ──────────────────────────────────

    float swaySpeed = 0.08f;
    float swayAmpTarget = 5.0f;

    switch (currentMood) {
        case MOOD_HAPPY:
            swayAmpTarget = 5.0f;
            monsteraTargetDroop = 0;
            break;
        case MOOD_THIRSTY:
            swaySpeed = 0.04f;
            swayAmpTarget = 2.0f;
            monsteraTargetDroop = 8;
            break;
        case MOOD_SOGGY:
            swaySpeed = 0.05f;
            swayAmpTarget = 3.0f;
            monsteraTargetDroop = 6;
            break;
        case MOOD_COLD:
            swaySpeed = 0.5f;
            swayAmpTarget = 1.0f;
            monsteraTargetDroop = 0;
            break;
        case MOOD_HOT:
            swaySpeed = 0.12f;
            swayAmpTarget = 3.0f;
            monsteraTargetDroop = 12;
            break;
        case MOOD_DRY_AIR:
            swaySpeed = 0.06f;
            swayAmpTarget = 2.0f;
            monsteraTargetDroop = 4;
            break;
        case MOOD_NO_PROBE:
            swaySpeed = 0.02f;
            swayAmpTarget = 1.0f;
            monsteraTargetDroop = 15;
            break;
        case MOOD_SURPRISED:
            swaySpeed = 0.15f;
            swayAmpTarget = 8.0f;
            monsteraTargetDroop = 0;
            break;
        case MOOD_SLEEPING:
            swaySpeed = 0.03f;
            swayAmpTarget = 2.0f;
            monsteraTargetDroop = 3;
            break;
    }

    monsteraSwayAmp += (swayAmpTarget - monsteraSwayAmp) * 0.1f;
    monsteraLeaf1Phase += swaySpeed;
    monsteraLeaf2Phase += swaySpeed * 0.75f;
    monsteraLeaf3Phase += swaySpeed * 1.2f;

    monsteraDroopOffset += (monsteraTargetDroop - monsteraDroopOffset) / 10;

    // ── Steam wisps (hot) ────────────────────────────────────────

    if (currentMood == MOOD_HOT) {
        if (now - lastSteamSpawn > 800) {
            lastSteamSpawn = now;
            for (int i = 0; i < 3; i++) {
                if (steamY[i] < 0) {
                    steamX[i] = DISP_W / 2 - 15 + i * 15 + random(-5, 5);
                    steamY[i] = 25 + random(0, 15);
                    break;
                }
            }
        }
        for (int i = 0; i < 3; i++) {
            if (steamY[i] > 0) {
                steamY[i] -= 2;
                steamX[i] += (random(0, 3) - 1);
                if (steamY[i] < 5) steamY[i] = -1;
            }
        }
    } else {
        for (int i = 0; i < 3; i++) steamY[i] = -1;
    }

    // ── Idle animations ──────────────────────────────────────────

    if (speechActive) {
        // Keep the mouth moving like it's actually talking.
        if (now - mouthAnimTimer > 220) {
            mouthAnimTimer = now;
            mouthAnimPhase = (mouthAnimPhase + 1) % 4;
        }
    } else if (talking) {
        if (now - mouthAnimTimer > 250) {
            mouthAnimTimer = now;
            mouthAnimPhase++;
            if (mouthAnimPhase > 3) {
                mouthAnimPhase = 0;
                talking = false;
            }
        }
    } else if (currentMood == MOOD_HAPPY) {
        if (now - mouthAnimTimer > 4000) {
            mouthAnimTimer = now;
            if (random(0, 100) < 30) {
                talking = true;
                mouthAnimPhase = 1;
            }
        }
    }

    if (now - eyeLookTimer > 3000 + random(0, 2000)) {
        eyeLookTimer = now;
        eyeLookX = random(-2, 3);
        eyeLookY = random(-1, 2);
    }

    // Periodic babble in whatever state the plant is in, so it keeps
    // talking and the line always matches the current mood (even sleeping).
    if (!speechActive && !idleEventActive) {
        if (now - lastChatterTime > chatterInterval) {
            lastChatterTime = now;
            chatterInterval = 9000 + random(0, 11000);  // every 9-20s
            setSpeech(pickSpeech(currentMood), 4000);
            pushFrame(data);                              // show the bubble NOW
            playChime(currentMood);
            talking = true;
            mouthAnimPhase = 1;
            mouthAnimTimer = now;
        }
    }
    if (speechActive && now - speechStart > speechDur) {
        speechActive = false;
    }

    if (!idleEventActive && !speechActive && !talking) {
        if (now > nextIdleEventTime) {
            nextIdleEventTime = now + 30000 + random(0, 40000);
            idleEventActive = true;
            idleEventStart = now;
            int r = random(0, 3);
            currentIdleEvent = (r == 0) ? IDLE_YAWN :
                               (r == 1) ? IDLE_STRETCH : IDLE_SNEEZE;
            const char* idleLine = (currentIdleEvent == IDLE_YAWN)    ? "Yawn..." :
                                  (currentIdleEvent == IDLE_STRETCH) ? "Stretch!" :
                                                                     "Achoo!";
            setSpeech(idleLine, 2000);
            talking = true;
            mouthAnimPhase = 1;
            mouthAnimTimer = now;
        }
    }
    if (idleEventActive && now - idleEventStart > 2000) {
        idleEventActive = false;
        currentIdleEvent = IDLE_NONE;
    }

    // A mood-change or chatter beep above may have blocked (delay) for
    // ~1s, so re-read time before any expiry / render decisions.
    now = millis();

    // ── Render ───────────────────────────────────────────────────

    if (now - lastFrameTime < 200) return;
    lastFrameTime = now;
    frameCount++;

    bool pirNow = digitalRead(PIR_PIN);
    drawCharacter(currentMood, data.temperature, data,
                  Power::getBatteryLevel(), pirNow);

    sprite.pushSprite(&M5.Display, 0, 0);
}

void Tamagotchi::showModeChange(Mode mode) {
    lastModeShown = mode;
    modeFlashStart = millis();
    modeFlashActive = true;
}

void Tamagotchi::onPIRWake() {
    surpriseActive = true;
    surpriseStart = millis();
    currentMood = MOOD_SURPRISED;
    monsteraBounceOffset = 8.0f;
    Mode m = Settings::getMode();
    if (m != MODE_PIR_MUTE && m != MODE_ALWAYS_ON_MUTE) {
        setSpeech(pickSpeech(MOOD_SURPRISED), 2500);
    }
    playChime(MOOD_SURPRISED);
}

void Tamagotchi::startWaterAnim() {
    waterAnimActive = true;
    waterAnimStart = millis();
}

void Tamagotchi::triggerTalking() {
    talking = true;
    mouthAnimPhase = 1;
    mouthAnimTimer = millis();
}

void Tamagotchi::showCalibrationText(const char* text) {
    strncpy(calibTextBuf, text, sizeof(calibTextBuf) - 1);
    calibTextBuf[sizeof(calibTextBuf) - 1] = '\0';
    calibTextActive = true;
    calibTextStart = millis();
}

Mood Tamagotchi::getCurrentMood() {
    return currentMood;
}
