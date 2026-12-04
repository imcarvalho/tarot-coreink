// Host-side driver for tools/test_astro.py: prints the firmware's moon
// calculations for every day in a range, one line per day.
#include <cstdio>
#include <cstdlib>
#include "../src/astro.h"

int main(int argc, char** argv) {
  int y0 = argc > 1 ? atoi(argv[1]) : 2026, y1 = argc > 2 ? atoi(argv[2]) : 2027;
  for (int64_t day = astro::daysFromCivil(y0, 1, 1); day < astro::daysFromCivil(y1 + 1, 1, 1); day++) {
    astro::Civil c = astro::civilFromEpoch(day * 86400);
    int64_t noonUtc = astro::epochFromCivil(c.year, c.month, c.day, 12);
    noonUtc -= astro::lisbonOffset(noonUtc);
    astro::MoonPosition p = astro::moonPosition(noonUtc);
    astro::MoonInfo m = astro::moonInfo(noonUtc);
    astro::RiseSet rs = astro::moonRiseSet(c.year, c.month, c.day);
    printf("%04d-%02d-%02d %lld %.4f %.4f %.4f %d %d %d %d\n", c.year, c.month, c.day,
           (long long)noonUtc, p.lon, m.elongation, m.illumination, m.phase, m.sign,
           rs.rise, rs.set);
  }
}
