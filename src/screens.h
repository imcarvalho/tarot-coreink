#pragma once
// Every screen the device shows. Each function draws one full screen; which
// screen is current is tracked in main.cpp.

#include <stdint.h>

// screens_cards.cpp
void drawHome(bool drawnToday);                               // "THE CARD WAITS" / "TODAY'S CARD"
void drawCardPage(int idx, bool reversed, uint32_t drawnDay);  // image + name + meaning
void drawDetailsPage(int idx, bool reversed);                  // title + longer reading
void drawSleeping();                                           // "THE CARD SLEEPS"

// screens_sky.cpp
void drawMoonPage();  // The Heavens: moon phase drawing, sign, rise and set
void drawSkyPage();   // almanac: void of course, retrogrades, lunation, decan
