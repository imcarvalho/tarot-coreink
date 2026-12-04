#include "clock.h"

#include <M5Unified.h>
#include "astro.h"

#ifndef BUILD_EPOCH
#error "BUILD_EPOCH is set by build_src_flags in platformio.ini"
#endif

int64_t nowUtc() {
  auto dt = M5.Rtc.getDateTime();
  return astro::epochFromCivil(dt.date.year, dt.date.month, dt.date.date, dt.time.hours,
                               dt.time.minutes, dt.time.seconds);
}

static void setRtcUtc(int64_t utc) {
  astro::Civil c = astro::civilFromEpoch(utc);
  m5::rtc_datetime_t dt;
  dt.date = {(int16_t)c.year, (int8_t)c.month, (int8_t)c.day, (int8_t)c.weekday};
  dt.time = {(int8_t)c.hour, (int8_t)c.minute, (int8_t)c.second};
  M5.Rtc.setDateTime(dt);
}

uint32_t todayKey() {
  astro::Civil c = astro::lisbonTime(nowUtc());
  return c.year * 10000u + c.month * 100u + c.day;
}

// The RTC keeps running while the CoreInk is off.
void initClock() {
  if (M5.Rtc.getVoltLow() || nowUtc() < (int64_t)BUILD_EPOCH) {
    setRtcUtc(BUILD_EPOCH);
    Serial.println("RTC set from build time");
  }
  astro::Civil u = astro::civilFromEpoch(nowUtc());
  astro::Civil l = astro::lisbonTime(nowUtc());
  Serial.printf("RTC: %04d-%02d-%02d %02d:%02d:%02d UTC, %02d:%02d Porto\n", u.year, u.month,
                u.day, u.hour, u.minute, u.second, l.hour, l.minute);
}
