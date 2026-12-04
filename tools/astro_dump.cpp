// Host-side driver for tools/test_astro.py: prints the firmware's astronomy
// results so they can be compared with PyEphem.
//   astro_dump days <first_year> <last_year>   one line per day (moon, rise/set)
//   astro_dump course <first_year> <last_year> samples every 29 h (planets, void, ...)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../src/astro.h"

using namespace astro;

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "days";
  int y0 = argc > 2 ? atoi(argv[2]) : 2026, y1 = argc > 3 ? atoi(argv[3]) : 2027;
  const int64_t from = epochFromCivil(y0, 1, 1), to = epochFromCivil(y1 + 1, 1, 1);

  if (!strcmp(mode, "days")) {
    for (int64_t day = from / 86400; day < to / 86400; day++) {
      Civil c = civilFromEpoch(day * 86400);
      int64_t noonUtc = epochFromCivil(c.year, c.month, c.day, 12);
      noonUtc -= lisbonOffset(noonUtc);
      MoonPosition p = moonPosition(noonUtc);
      MoonInfo m = moonInfo(noonUtc);
      RiseSet rs = moonRiseSet(c.year, c.month, c.day);
      printf("%04d-%02d-%02d %lld %.4f %.4f %.4f %d %d %d %d\n", c.year, c.month, c.day,
             (long long)noonUtc, p.lon, m.elongation, m.illumination, m.phase, m.sign, rs.rise,
             rs.set);
    }
  } else {
    for (int64_t t = from; t < to; t += 29 * 3600) {
      printf("%lld", (long long)t);
      for (int b = 0; b < BODY_COUNT; b++) {
        printf(" %.4f", bodyLongitude(b, t));
      }
      const int64_t ingress = nextMoonIngress(t);
      const Lunation l = nextLunation(t);
      const Decan dc = decanOf(bodyLongitude(SUN, t));
      printf(" %u %lld %lld %d %lld %.4f %d %d\n", retrogradeMask(t), (long long)ingress,
             (long long)voidOfCourseStart(t, ingress), l.full, (long long)l.time, l.lon, dc.ruler,
             dc.cardIndex);
    }
  }
}
