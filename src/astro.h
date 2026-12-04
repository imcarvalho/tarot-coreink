#pragma once
// Small astronomy toolkit: civil dates, Lisbon time, and the Moon.
//
// Plain C++ (no Arduino), so it can be tested on a computer with
// tools/test_astro.py. Moon and Sun positions use Paul Schlyter's method
// ("How to compute planetary positions"), good to a few arcminutes, which is
// plenty for phases, zodiac signs and rise/set times to a couple of minutes.

#include <cmath>
#include <cstdint>

namespace astro {

constexpr double DEG = M_PI / 180.0;

// Porto, Portugal
constexpr double PORTO_LAT = 41.1579;
constexpr double PORTO_LON = -8.6291;  // east positive

// ---------------------------------------------------------------- calendar

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's algorithm).
inline int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int64_t)doe - 719468;
}

struct Civil {
  int year, month, day, hour, minute, second, weekday;  // weekday: 0 = Sunday
};

inline Civil civilFromEpoch(int64_t t) {
  int64_t days = t >= 0 ? t / 86400 : (t - 86399) / 86400;
  int64_t secs = t - days * 86400;
  Civil c;
  c.weekday = (int)((days % 7 + 11) % 7);  // 1970-01-01 was a Thursday
  int64_t z = days + 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  c.day = (int)(doy - (153 * mp + 2) / 5 + 1);
  c.month = (int)(mp < 10 ? mp + 3 : mp - 9);
  c.year = (int)(yoe + era * 400 + (c.month <= 2));
  c.hour = (int)(secs / 3600);
  c.minute = (int)(secs / 60 % 60);
  c.second = (int)(secs % 60);
  return c;
}

inline int64_t epochFromCivil(int y, int mo, int d, int h = 0, int mi = 0, int s = 0) {
  return daysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60 + s;
}

// UTC epoch of 01:00 UTC on the last Sunday of a month (EU summer time switch).
inline int64_t lastSundayOneUtc(int year, int month) {
  int64_t t = epochFromCivil(year, month, 31, 1);  // March and October have 31 days
  return t - civilFromEpoch(t).weekday * 86400;
}

// Offset of Lisbon/Porto local time from UTC, in seconds: WET (+0) or WEST (+1h).
inline int lisbonOffset(int64_t utc) {
  int year = civilFromEpoch(utc).year;
  return (utc >= lastSundayOneUtc(year, 3) && utc < lastSundayOneUtc(year, 10)) ? 3600 : 0;
}

inline Civil lisbonTime(int64_t utc) { return civilFromEpoch(utc + lisbonOffset(utc)); }

// ---------------------------------------------------------------- positions

inline double rev(double x) { return x - std::floor(x / 360.0) * 360.0; }

struct MoonPosition {
  double lon, lat;  // ecliptic longitude and latitude of date, degrees
  double dist;      // Earth radii
  double ra, dec;   // equatorial, degrees
  double sunLon;    // the Sun's ecliptic longitude, degrees
};

inline MoonPosition moonPosition(int64_t utc) {
  const double d = utc / 86400.0 + 2440587.5 - 2451543.5;  // days since 2000 Jan 0.0 UT

  // Sun
  const double ws = 282.9404 + 4.70935e-5 * d;
  const double es = 0.016709 - 1.151e-9 * d;
  const double Ms = rev(356.0470 + 0.9856002585 * d);
  const double Es = Ms + es / DEG * std::sin(Ms * DEG) * (1 + es * std::cos(Ms * DEG));
  const double xs = std::cos(Es * DEG) - es;
  const double ys = std::sqrt(1 - es * es) * std::sin(Es * DEG);
  const double sunLon = rev(std::atan2(ys, xs) / DEG + ws);

  // Moon orbital elements
  const double N = rev(125.1228 - 0.0529538083 * d);
  const double i = 5.1454;
  const double w = rev(318.0634 + 0.1643573223 * d);
  const double a = 60.2666, e = 0.054900;
  const double M = rev(115.3654 + 13.0649929509 * d);

  double E = M + e / DEG * std::sin(M * DEG) * (1 + e * std::cos(M * DEG));
  for (int k = 0; k < 5; k++)
    E = E - (E - e / DEG * std::sin(E * DEG) - M) / (1 - e * std::cos(E * DEG));
  const double xv = a * (std::cos(E * DEG) - e);
  const double yv = a * std::sqrt(1 - e * e) * std::sin(E * DEG);
  const double v = std::atan2(yv, xv) / DEG;
  double r = std::sqrt(xv * xv + yv * yv);

  const double vw = (v + w) * DEG, n = N * DEG, inc = i * DEG;
  const double xh = r * (std::cos(n) * std::cos(vw) - std::sin(n) * std::sin(vw) * std::cos(inc));
  const double yh = r * (std::sin(n) * std::cos(vw) + std::cos(n) * std::sin(vw) * std::cos(inc));
  const double zh = r * std::sin(vw) * std::sin(inc);
  double lon = std::atan2(yh, xh) / DEG;
  double lat = std::atan2(zh, std::sqrt(xh * xh + yh * yh)) / DEG;

  // Main perturbations
  const double Ls = Ms + ws, Lm = M + w + N;
  const double D = (Lm - Ls) * DEG, F = (Lm - N) * DEG;
  const double Mm = M * DEG, Msr = Ms * DEG;
  lon += -1.274 * std::sin(Mm - 2 * D) + 0.658 * std::sin(2 * D) - 0.186 * std::sin(Msr)
         - 0.059 * std::sin(2 * Mm - 2 * D) - 0.057 * std::sin(Mm - 2 * D + Msr)
         + 0.053 * std::sin(Mm + 2 * D) + 0.046 * std::sin(2 * D - Msr)
         + 0.041 * std::sin(Mm - Msr) - 0.035 * std::sin(D) - 0.031 * std::sin(Mm + Msr)
         - 0.015 * std::sin(2 * F - 2 * D) + 0.011 * std::sin(Mm - 4 * D);
  lat += -0.173 * std::sin(F - 2 * D) - 0.055 * std::sin(Mm - F - 2 * D)
         - 0.046 * std::sin(Mm + F - 2 * D) + 0.033 * std::sin(F + 2 * D)
         + 0.017 * std::sin(2 * Mm + F);
  r += -0.58 * std::cos(Mm - 2 * D) - 0.46 * std::cos(2 * D);
  lon = rev(lon);

  // Ecliptic -> equatorial
  const double ecl = (23.4393 - 3.563e-7 * d) * DEG;
  const double xg = std::cos(lon * DEG) * std::cos(lat * DEG);
  const double yg = std::sin(lon * DEG) * std::cos(lat * DEG);
  const double zg = std::sin(lat * DEG);
  const double ye = yg * std::cos(ecl) - zg * std::sin(ecl);
  const double ze = yg * std::sin(ecl) + zg * std::cos(ecl);

  MoonPosition p;
  p.lon = lon;
  p.lat = lat;
  p.dist = r;
  p.ra = rev(std::atan2(ye, xg) / DEG);
  p.dec = std::atan2(ze, std::sqrt(xg * xg + ye * ye)) / DEG;
  p.sunLon = sunLon;
  return p;
}

// ---------------------------------------------------------------- phase and sign

enum Phase {
  NEW_MOON, WAXING_CRESCENT, FIRST_QUARTER, WAXING_GIBBOUS,
  FULL_MOON, WANING_GIBBOUS, LAST_QUARTER, WANING_CRESCENT
};

inline const char* phaseName(int p) {
  static const char* const NAMES[] = {
      "NEW MOON", "WAXING CRESCENT", "FIRST QUARTER", "WAXING GIBBOUS",
      "FULL MOON", "WANING GIBBOUS", "LAST QUARTER", "WANING CRESCENT"};
  return NAMES[p & 7];
}

inline const char* signName(int s) {
  static const char* const NAMES[] = {
      "ARIES", "TAURUS", "GEMINI", "CANCER", "LEO", "VIRGO",
      "LIBRA", "SCORPIO", "SAGITTARIUS", "CAPRICORN", "AQUARIUS", "PISCES"};
  return NAMES[s % 12];
}

struct MoonInfo {
  double elongation;    // Moon - Sun longitude, 0..360 (0 = new, 180 = full)
  double illumination;  // lit fraction of the disc, 0..1
  int phase;            // Phase
  int sign;             // 0 = Aries ... 11 = Pisces (tropical)
};

inline MoonInfo moonInfo(int64_t utc) {
  MoonPosition p = moonPosition(utc);
  MoonInfo m;
  m.elongation = rev(p.lon - p.sunLon);
  m.illumination = (1 - std::cos(m.elongation * DEG)) / 2;
  m.phase = (int)(rev(m.elongation + 22.5) / 45.0) & 7;
  m.sign = (int)(p.lon / 30.0) % 12;
  return m;
}

// ---------------------------------------------------------------- rise and set

// Geocentric altitude of the Moon's center minus the altitude at which its
// upper limb touches the horizon (refraction, semi-diameter and parallax),
// so the sign tells whether the Moon is up.
inline double moonAboveHorizon(int64_t utc, double latDeg, double lonDeg) {
  MoonPosition p = moonPosition(utc);
  const double jd = utc / 86400.0 + 2440587.5;
  const double gmst = rev(280.46061837 + 360.98564736629 * (jd - 2451545.0));
  const double H = (gmst + lonDeg - p.ra) * DEG;
  const double lat = latDeg * DEG, dec = p.dec * DEG;
  const double alt = std::asin(std::sin(lat) * std::sin(dec) +
                               std::cos(lat) * std::cos(dec) * std::cos(H)) / DEG;
  const double parallax = std::asin(1.0 / p.dist) / DEG;
  const double h0 = 0.7275 * parallax - 34.0 / 60.0;
  return alt - h0;
}

struct RiseSet {
  int rise = -1;  // minutes after local midnight, -1 if the Moon does not rise that day
  int set = -1;   // same for setting
};

// Moonrise and moonset during a local (Lisbon time) calendar day.
inline RiseSet moonRiseSet(int year, int month, int day,
                           double lat = PORTO_LAT, double lon = PORTO_LON) {
  RiseSet rs;
  // Local midnight to the next local midnight, in UTC (23 or 25 h on switch days).
  int64_t start = epochFromCivil(year, month, day);
  start -= lisbonOffset(start);
  int64_t end = epochFromCivil(year, month, day) + 86400;
  end -= lisbonOffset(end);
  const int step = 600;          // 10 minutes, refined by interpolation
  double prev = moonAboveHorizon(start, lat, lon);
  for (int64_t t = start + step; t <= end; t += step) {
    double cur = moonAboveHorizon(t, lat, lon);
    if ((prev < 0) != (cur < 0)) {
      int64_t when = t - step + (int64_t)(step * prev / (prev - cur));
      Civil local = lisbonTime(when);
      int minutes = local.hour * 60 + local.minute;
      if (prev < 0 && rs.rise < 0) rs.rise = minutes;
      if (prev >= 0 && rs.set < 0) rs.set = minutes;
    }
    prev = cur;
  }
  return rs;
}

}  // namespace astro
