#pragma once
// The CoreInk's RTC holds UTC; Porto local time (with summer time) is derived
// from it with astro::lisbonTime().

#include <stdint.h>

// If the RTC was never set or lost power, sets it from the build time
// (BUILD_EPOCH, set in platformio.ini). Logs the time over serial.
void initClock();

int64_t nowUtc();

// Today's Porto date as YYYYMMDD.
uint32_t todayKey();
