#pragma once
// Every screen the device shows. Each function draws one full screen; which
// screen is current is tracked in main.cpp.

#include <stdint.h>

// screens_cards.cpp
// Image + name + meaning. battery is 0-100; negative (unknown) leaves it out.
void drawCardPage(int idx, bool reversed, uint32_t drawnDay, int battery);
void drawDetailsPage(int idx, bool reversed);                  // title + longer reading
void drawSleeping();                                           // "THE CARD SLEEPS"

// screens_sky.cpp
void drawMoonPage();  // The Heavens: moon phase drawing, sign, rise and set
void drawSkyPage();   // almanac: void of course, retrogrades, lunation, decan
