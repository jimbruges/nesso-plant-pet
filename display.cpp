#include "display.h"

void Display::begin() {
    M5.Display.setRotation(0);
    M5.Display.setTextColor(WHITE, BLACK);
    M5.Display.setTextSize(1);
}

void Display::showSplash() {
    M5.Display.fillScreen(BLACK);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_GREENYELLOW);
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.drawString("Plant", DISP_W / 2, DISP_H / 2 - 20);
    M5.Display.drawString("Tamagotchi", DISP_W / 2, DISP_H / 2 + 6);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(DARKGREY);
    M5.Display.drawString("nesso n1", DISP_W / 2, DISP_H / 2 + 36);
    delay(1500);
}

void Display::showZigbeeOnly() {
    M5.Display.fillScreen(BLACK);
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_CYAN);
    M5.Display.drawString("ZIGBEE ONLY", DISP_W / 2, DISP_H / 2 - 30);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(DARKGREY);
    M5.Display.drawString("Reporting once per hour", DISP_W / 2, DISP_H / 2 + 2);
    M5.Display.drawString("Going to sleep...", DISP_W / 2, DISP_H / 2 + 18);
}

void Display::showSleeping() {
    M5.Display.fillScreen(BLACK);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_BLUE);
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.drawString("Sleeping...", DISP_W / 2, DISP_H / 2);
}

void Display::showWaking() {
    M5.Display.fillScreen(BLACK);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_YELLOW);
    M5.Display.setTextDatum(MC_DATUM);
    M5.Display.drawString("Waking up!", DISP_W / 2, DISP_H / 2);
}
