#pragma once
// Small astronomy toolkit: civil dates, Lisbon time, and the Moon.
//
// Plain C++ (no Arduino), so it can be tested on a computer with
// tools/test_astro.py. The Sun and planets use Paul Schlyter's method
// ("How to compute planetary positions"), good to a few arcminutes, which is
// plenty for phases, zodiac signs and rise/set times to a couple of minutes.
// The Moon uses the main terms of Meeus' series (Astronomical Algorithms,
// chapter 47), good to about 0.01 degrees, so its sign changes and aspects are
// timed to within a few minutes.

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

// The Sun's geocentric ecliptic longitude (degrees) and distance (AU).
inline void sunPosition(double d, double& lon, double& r) {
  const double w = 282.9404 + 4.70935e-5 * d;
  const double e = 0.016709 - 1.151e-9 * d;
  const double M = rev(356.0470 + 0.9856002585 * d);
  const double E = M + e / DEG * std::sin(M * DEG) * (1 + e * std::cos(M * DEG));
  const double xv = std::cos(E * DEG) - e;
  const double yv = std::sqrt(1 - e * e) * std::sin(E * DEG);
  lon = rev(std::atan2(yv, xv) / DEG + w);
  r = std::sqrt(xv * xv + yv * yv);
}

struct MoonPosition {
  double lon, lat;  // ecliptic longitude and latitude of date, degrees
  double dist;      // Earth radii
  double ra, dec;   // equatorial, degrees
  double sunLon;    // the Sun's ecliptic longitude, degrees
};

// Periodic terms of the Moon (Meeus, Astronomical Algorithms, tables 47.A and
// 47.B): multiples of D, M, M', F and the coefficient in 1e-6 degrees (longitude,
// latitude) or metres (distance).
struct MoonTerm { int8_t D, M, Mp, F; int32_t lon, dist; };
struct MoonLatTerm { int8_t D, M, Mp, F; int32_t lat; };

static const MoonTerm MOON_LON_DIST[] = {
    {0, 0, 1, 0, 6288774, -20905355}, {2, 0, -1, 0, 1274027, -3699111},
    {2, 0, 0, 0, 658314, -2955968},   {0, 0, 2, 0, 213618, -569925},
    {0, 1, 0, 0, -185116, 48888},     {0, 0, 0, 2, -114332, -3149},
    {2, 0, -2, 0, 58793, 246158},     {2, -1, -1, 0, 57066, -152138},
    {2, 0, 1, 0, 53322, -170733},     {2, -1, 0, 0, 45758, -204586},
    {0, 1, -1, 0, -40923, -129620},   {1, 0, 0, 0, -34720, 108743},
    {0, 1, 1, 0, -30383, 104755},     {2, 0, 0, -2, 15327, 10321},
    {0, 0, 1, 2, -12528, 0},          {0, 0, 1, -2, 10980, 79661},
    {4, 0, -1, 0, 10675, -34782},     {0, 0, 3, 0, 10034, -23210},
    {4, 0, -2, 0, 8548, -21636},      {2, 1, -1, 0, -7888, 24208},
    {2, 1, 0, 0, -6766, 30824},       {1, 0, -1, 0, -5163, -8379},
    {1, 1, 0, 0, 4987, -16675},       {2, -1, 1, 0, 4036, -12831},
    {2, 0, 2, 0, 3994, -10445},       {4, 0, 0, 0, 3861, -11650},
    {2, 0, -3, 0, 3665, 14403},       {0, 1, -2, 0, -2689, -7003},
    {2, 0, -1, 2, -2602, 0},          {2, -1, -2, 0, 2390, 10056},
    {1, 0, 1, 0, -2348, 6322},        {2, -2, 0, 0, 2236, -9884},
    {0, 1, 2, 0, -2120, 5751},        {0, 2, 0, 0, -2069, 0},
    {2, -2, -1, 0, 2048, -4950},      {2, 0, 1, -2, -1773, 4130},
    {2, 0, 0, 2, -1595, 0},           {4, -1, -1, 0, 1215, -3958},
    {0, 0, 2, 2, -1110, 0},           {3, 0, -1, 0, -892, 3258},
    {2, 1, 1, 0, -810, 2616},         {4, -1, -2, 0, 759, -1897},
    {0, 2, -1, 0, -713, -2117},       {2, 2, -1, 0, -700, 2354},
    {2, 1, -2, 0, 691, 0},            {2, -1, 0, -2, 596, 0},
    {4, 0, 1, 0, 549, -1423},         {0, 0, 4, 0, 537, -1117},
    {4, -1, 0, 0, 520, -1571},        {1, 0, -2, 0, -487, -1739},
    {2, 1, 0, -2, -399, 0},           {0, 0, 2, -2, -381, -4421},
    {1, 1, 1, 0, 351, 0},             {3, 0, -2, 0, -340, 0},
    {4, 0, -3, 0, 330, 0},            {2, -1, 2, 0, 327, 0},
    {0, 2, 1, 0, -323, 1165},         {1, 1, -1, 0, 299, 0},
    {2, 0, 3, 0, 294, 0},             {2, 0, -1, -2, 0, 8752},
};

static const MoonLatTerm MOON_LAT[] = {
    {0, 0, 0, 1, 5128122}, {0, 0, 1, 1, 280602}, {0, 0, 1, -1, 277693}, {2, 0, 0, -1, 173237},
    {2, 0, -1, 1, 55413},  {2, 0, -1, -1, 46271}, {2, 0, 0, 1, 32573},   {0, 0, 2, 1, 17198},
    {2, 0, 1, -1, 9266},   {0, 0, 2, -1, 8822},   {2, -1, 0, -1, 8216},  {2, 0, -2, -1, 4324},
    {2, 0, 1, 1, 4200},    {2, 1, 0, -1, -3359},  {2, -1, -1, 1, 2463},  {2, -1, 0, 1, 2211},
    {2, -1, -1, -1, 2065}, {0, 1, -1, -1, -1870}, {4, 0, -1, -1, 1828},  {0, 1, 0, 1, -1794},
    {0, 0, 0, 3, -1749},   {0, 1, -1, 1, -1565},  {1, 0, 0, 1, -1491},   {0, 1, 1, 1, -1475},
    {0, 1, 1, -1, -1410},  {0, 1, 0, -1, -1344},  {1, 0, 0, -1, -1335},  {0, 0, 3, 1, 1107},
    {4, 0, 0, -1, 1021},   {4, 0, -1, 1, 833},
};

inline MoonPosition moonPosition(int64_t utc) {
  // Julian centuries since J2000 in Terrestrial Time (about 69 s ahead of UTC).
  const double T = ((utc + 69) / 86400.0 + 2440587.5 - 2451545.0) / 36525.0;
  const double Lp = rev(218.3164477 + 481267.88123421 * T - 0.0015786 * T * T);
  const double D = rev(297.8501921 + 445267.1114034 * T - 0.0018819 * T * T) * DEG;
  const double M = rev(357.5291092 + 35999.0502909 * T - 0.0001536 * T * T) * DEG;
  const double Mp = rev(134.9633964 + 477198.8675055 * T + 0.0087414 * T * T) * DEG;
  const double F = rev(93.2720950 + 483202.0175233 * T - 0.0036539 * T * T) * DEG;
  const double A1 = rev(119.75 + 131.849 * T) * DEG;
  const double A2 = rev(53.09 + 479264.290 * T) * DEG;
  const double A3 = rev(313.45 + 481266.484 * T) * DEG;
  const double E = 1 - 0.002516 * T - 0.0000074 * T * T;

  double sl = 0, sr = 0, sb = 0;
  for (const MoonTerm& t : MOON_LON_DIST) {
    const double arg = t.D * D + t.M * M + t.Mp * Mp + t.F * F;
    const double e = t.M == 0 ? 1 : (t.M == 1 || t.M == -1 ? E : E * E);
    sl += t.lon * e * std::sin(arg);
    sr += t.dist * e * std::cos(arg);
  }
  for (const MoonLatTerm& t : MOON_LAT) {
    const double arg = t.D * D + t.M * M + t.Mp * Mp + t.F * F;
    const double e = t.M == 0 ? 1 : (t.M == 1 || t.M == -1 ? E : E * E);
    sb += t.lat * e * std::sin(arg);
  }
  const double LpR = Lp * DEG;
  sl += 3958 * std::sin(A1) + 1962 * std::sin(LpR - F) + 318 * std::sin(A2);
  sb += -2235 * std::sin(LpR) + 382 * std::sin(A3) + 175 * std::sin(A1 - F) +
        175 * std::sin(A1 + F) + 127 * std::sin(LpR - Mp) - 115 * std::sin(LpR + Mp);

  // Nutation in longitude (main terms), to match apparent positions.
  const double omega = rev(125.04452 - 1934.136261 * T) * DEG;
  const double Lsun = rev(280.4665 + 36000.7698 * T) * DEG;
  const double dpsi = (-17.20 * std::sin(omega) - 1.32 * std::sin(2 * Lsun) -
                       0.23 * std::sin(2 * LpR) + 0.21 * std::sin(2 * omega)) / 3600.0;

  const double lon = rev(Lp + sl / 1e6 + dpsi);
  const double lat = sb / 1e6;
  const double distKm = 385000.56 + sr / 1000.0;

  // Ecliptic -> equatorial
  const double ecl = (23.4392911 - 0.0130042 * T + 0.00256 * std::cos(omega)) * DEG;
  const double xg = std::cos(lon * DEG) * std::cos(lat * DEG);
  const double yg = std::sin(lon * DEG) * std::cos(lat * DEG);
  const double zg = std::sin(lat * DEG);
  const double ye = yg * std::cos(ecl) - zg * std::sin(ecl);
  const double ze = yg * std::sin(ecl) + zg * std::cos(ecl);

  double sunLon, sunR;
  sunPosition(utc / 86400.0 + 2440587.5 - 2451543.5, sunLon, sunR);

  MoonPosition p;
  p.lon = lon;
  p.lat = lat;
  p.dist = distKm / 6378.14;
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
      if (prev < 0 && rs.rise < 0) {
        rs.rise = minutes;
      }
      if (prev >= 0 && rs.set < 0) {
        rs.set = minutes;
      }
    }
    prev = cur;
  }
  return rs;
}

// ---------------------------------------------------------------- planets

enum Body { SUN, MOON, MERCURY, VENUS, MARS, JUPITER, SATURN, URANUS, NEPTUNE, PLUTO, BODY_COUNT };

inline const char* bodyName(int b) {
  static const char* const NAMES[] = {"SUN",     "MOON",   "MERCURY", "VENUS",   "MARS",
                                      "JUPITER", "SATURN", "URANUS",  "NEPTUNE", "PLUTO"};
  return NAMES[b];
}

inline const char* bodyAbbr(int b) {
  static const char* const NAMES[] = {"SU", "MO", "ME", "VE", "MA", "JU", "SA", "UR", "NE", "PL"};
  return NAMES[b];
}

inline double daysSince2000(int64_t utc) { return utc / 86400.0 + 2440587.5 - 2451543.5; }

struct Elements { double N, i, w, a, e, M; };

inline Elements planetElements(int b, double d) {
  switch (b) {
    case MERCURY: return {48.3313 + 3.24587e-5 * d, 7.0047 + 5.00e-8 * d, 29.1241 + 1.01444e-5 * d,
                          0.387098, 0.205635 + 5.59e-10 * d, 168.6562 + 4.0923344368 * d};
    case VENUS:   return {76.6799 + 2.46590e-5 * d, 3.3946 + 2.75e-8 * d, 54.8910 + 1.38374e-5 * d,
                          0.723330, 0.006773 - 1.302e-9 * d, 48.0052 + 1.6021302244 * d};
    case MARS:    return {49.5574 + 2.11081e-5 * d, 1.8497 - 1.78e-8 * d, 286.5016 + 2.92961e-5 * d,
                          1.523688, 0.093405 + 2.516e-9 * d, 18.6021 + 0.5240207766 * d};
    case JUPITER: return {100.4542 + 2.76854e-5 * d, 1.3030 - 1.557e-7 * d, 273.8777 + 1.64505e-5 * d,
                          5.20256, 0.048498 + 4.469e-9 * d, 19.8950 + 0.0830853001 * d};
    case SATURN:  return {113.6634 + 2.38980e-5 * d, 2.4886 - 1.081e-7 * d, 339.3939 + 2.97661e-5 * d,
                          9.55475, 0.055546 - 9.499e-9 * d, 316.9670 + 0.0334442282 * d};
    case URANUS:  return {74.0005 + 1.3978e-5 * d, 0.7733 + 1.9e-8 * d, 96.6612 + 3.0565e-5 * d,
                          19.18171 - 1.55e-8 * d, 0.047318 + 7.45e-9 * d, 142.5905 + 0.011725806 * d};
    default:      return {131.7806 + 3.0173e-5 * d, 1.7700 - 2.55e-7 * d, 272.8461 - 6.027e-6 * d,
                          30.05826 + 3.313e-8 * d, 0.008606 + 2.15e-9 * d, 260.2471 + 0.005995147 * d};
  }
}

// Heliocentric ecliptic rectangular coordinates (AU) of a planet, of date.
inline void heliocentric(int b, double d, double& x, double& y, double& z) {
  double lon, lat, r;
  if (b == PLUTO) {
    // Schlyter's fit for Pluto (valid roughly 1885-2099).
    const double S = (50.03 + 0.033459652 * d) * DEG, P = (238.95 + 0.003968789 * d) * DEG;
    lon = 238.9508 + 0.00400703 * d - 19.799 * std::sin(P) + 19.848 * std::cos(P)
          + 0.897 * std::sin(2 * P) - 4.956 * std::cos(2 * P) + 0.610 * std::sin(3 * P)
          + 1.211 * std::cos(3 * P) - 0.341 * std::sin(4 * P) - 0.190 * std::cos(4 * P)
          + 0.128 * std::sin(5 * P) - 0.034 * std::cos(5 * P) - 0.038 * std::sin(6 * P)
          + 0.031 * std::cos(6 * P) + 0.020 * std::sin(S - P) - 0.010 * std::cos(S - P);
    lat = -3.9082 - 5.453 * std::sin(P) - 14.975 * std::cos(P) + 3.527 * std::sin(2 * P)
          + 1.673 * std::cos(2 * P) - 1.051 * std::sin(3 * P) + 0.328 * std::cos(3 * P)
          + 0.179 * std::sin(4 * P) - 0.292 * std::cos(4 * P) + 0.019 * std::sin(5 * P)
          + 0.100 * std::cos(5 * P) - 0.031 * std::sin(6 * P) - 0.026 * std::cos(6 * P)
          + 0.011 * std::cos(S - P);
    r = 40.72 + 6.68 * std::sin(P) + 6.90 * std::cos(P) - 1.18 * std::sin(2 * P)
        - 0.03 * std::cos(2 * P) + 0.15 * std::sin(3 * P) - 0.14 * std::cos(3 * P);
  } else {
    Elements el = planetElements(b, d);
    const double M = rev(el.M);
    double E = M + el.e / DEG * std::sin(M * DEG) * (1 + el.e * std::cos(M * DEG));
    for (int k = 0; k < 6; k++) {
      E = E - (E - el.e / DEG * std::sin(E * DEG) - M) / (1 - el.e * std::cos(E * DEG));
    }
    const double xv = el.a * (std::cos(E * DEG) - el.e);
    const double yv = el.a * std::sqrt(1 - el.e * el.e) * std::sin(E * DEG);
    const double v = std::atan2(yv, xv) / DEG;
    r = std::sqrt(xv * xv + yv * yv);
    const double vw = (v + el.w) * DEG, n = el.N * DEG, inc = el.i * DEG;
    const double xh = r * (std::cos(n) * std::cos(vw) - std::sin(n) * std::sin(vw) * std::cos(inc));
    const double yh = r * (std::sin(n) * std::cos(vw) + std::cos(n) * std::sin(vw) * std::cos(inc));
    const double zh = r * std::sin(vw) * std::sin(inc);
    lon = std::atan2(yh, xh) / DEG;
    lat = std::atan2(zh, std::sqrt(xh * xh + yh * yh)) / DEG;

    // Perturbations between Jupiter, Saturn and Uranus.
    if (b == JUPITER || b == SATURN || b == URANUS) {
      const double Mj = (19.8950 + 0.0830853001 * d) * DEG;
      const double Ms = (316.9670 + 0.0334442282 * d) * DEG;
      const double Mu = (142.5905 + 0.011725806 * d) * DEG;
      if (b == JUPITER) {
        lon += -0.332 * std::sin(2 * Mj - 5 * Ms - 67.6 * DEG) - 0.056 * std::sin(2 * Mj - 2 * Ms + 21 * DEG)
               + 0.042 * std::sin(3 * Mj - 5 * Ms + 21 * DEG) - 0.036 * std::sin(Mj - 2 * Ms)
               + 0.022 * std::cos(Mj - Ms) + 0.023 * std::sin(2 * Mj - 3 * Ms + 52 * DEG)
               - 0.016 * std::sin(Mj - 5 * Ms - 69 * DEG);
      } else if (b == SATURN) {
        lon += 0.812 * std::sin(2 * Mj - 5 * Ms - 67.6 * DEG) - 0.229 * std::cos(2 * Mj - 4 * Ms - 2 * DEG)
               + 0.119 * std::sin(Mj - 2 * Ms - 3 * DEG) + 0.046 * std::sin(2 * Mj - 6 * Ms - 69 * DEG)
               + 0.014 * std::sin(Mj - 3 * Ms + 32 * DEG);
        lat += -0.020 * std::cos(2 * Mj - 4 * Ms - 2 * DEG) + 0.018 * std::sin(2 * Mj - 6 * Ms - 49 * DEG);
      } else {
        lon += 0.040 * std::sin(Ms - 2 * Mu + 6 * DEG) + 0.035 * std::sin(Ms - 3 * Mu + 33 * DEG)
               - 0.015 * std::sin(Mj - Mu + 20 * DEG);
      }
    }
  }
  x = r * std::cos(lon * DEG) * std::cos(lat * DEG);
  y = r * std::sin(lon * DEG) * std::cos(lat * DEG);
  z = r * std::sin(lat * DEG);
}

// Geocentric ecliptic longitude of any body, of date, in degrees.
inline double bodyLongitude(int b, int64_t utc) {
  const double d = daysSince2000(utc);
  if (b == MOON) {
    return moonPosition(utc).lon;
  }
  double sunLon, sunR;
  sunPosition(d, sunLon, sunR);
  if (b == SUN) {
    return sunLon;
  }
  double x, y, z;
  heliocentric(b, d, x, y, z);
  x += sunR * std::cos(sunLon * DEG);
  y += sunR * std::sin(sunLon * DEG);
  return rev(std::atan2(y, x) / DEG);
}

// Signed difference a - b folded into -180..180.
inline double angleDiff(double a, double b) { return rev(a - b + 180) - 180; }

// Bit mask of retrograde planets (1 << Body), from the motion over one day.
inline unsigned retrogradeMask(int64_t utc) {
  unsigned mask = 0;
  for (int b = MERCURY; b <= PLUTO; b++) {
    if (angleDiff(bodyLongitude(b, utc + 43200), bodyLongitude(b, utc - 43200)) < 0) {
      mask |= 1u << b;
    }
  }
  return mask;
}

// ---------------------------------------------------------------- moon's course

// Finds when f (continuous, increasing through zero) crosses zero in [t0, t1].
template <typename F>
inline int64_t bisect(F f, int64_t t0, int64_t t1) {
  while (t1 - t0 > 20) {
    int64_t mid = t0 + (t1 - t0) / 2;
    if (f(mid) < 0) {
      t0 = mid;
    } else {
      t1 = mid;
    }
  }
  return t0 + (t1 - t0) / 2;
}

// Next time the Moon reaches a multiple of 30 degrees (enters a sign) after utc.
inline int64_t nextMoonIngress(int64_t utc) {
  const double target = (std::floor(moonPosition(utc).lon / 30.0) + 1) * 30.0;
  auto f = [&](int64_t t) { return angleDiff(moonPosition(t).lon, target); };
  int64_t t = utc;
  while (f(t + 3600) < 0) {  // the Moon moves ~0.5 degrees an hour
    t += 3600;
  }
  return bisect(f, t, t + 3600);
}

// Previous time the Moon entered its current sign.
inline int64_t prevMoonIngress(int64_t utc) {
  const double target = std::floor(moonPosition(utc).lon / 30.0) * 30.0;
  auto f = [&](int64_t t) { return angleDiff(moonPosition(t).lon, target); };
  int64_t t = utc;
  while (f(t - 3600) >= 0) {
    t -= 3600;
  }
  return bisect(f, t - 3600, t);
}

// Start of the void-of-course period that ends at the next ingress: the time of
// the Moon's last exact Ptolemaic aspect (0, 60, 90, 120, 180 degrees) to the Sun
// or a planet while in its current sign. If it makes none, the whole sign is
// void and this returns the time the Moon entered it.
inline int64_t voidOfCourseStart(int64_t utc, int64_t ingress) {
  static const double ASPECTS[] = {0, 60, 90, 120, 180, 240, 270, 300};
  const int64_t signStart = prevMoonIngress(utc);
  const int64_t step = 3600;

  // Positions are computed once per hour step and reused for every aspect.
  double lon1[BODY_COUNT], lon0[BODY_COUNT];
  for (int b = 0; b < BODY_COUNT; b++) {
    lon1[b] = bodyLongitude(b, ingress);
  }
  for (int64_t t1 = ingress; t1 > signStart; t1 -= step) {
    const int64_t t0 = t1 - step > signStart ? t1 - step : signStart;
    for (int b = 0; b < BODY_COUNT; b++) {
      lon0[b] = bodyLongitude(b, t0);
    }
    int64_t best = -1;
    for (int b = SUN; b <= PLUTO; b++) {
      if (b == MOON) {
        continue;
      }
      for (double asp : ASPECTS) {
        const double f0 = angleDiff(lon0[MOON] - lon0[b], asp);
        const double f1 = angleDiff(lon1[MOON] - lon1[b], asp);
        // The Moon outruns every planet, so a crossing goes from - to +.
        if (f0 < 0 && f1 >= 0 && f1 - f0 < 90) {
          auto f = [&](int64_t t) { return angleDiff(moonPosition(t).lon - bodyLongitude(b, t), asp); };
          const int64_t hit = bisect(f, t0, t1);
          if (hit > best) {
            best = hit;
          }
        }
      }
    }
    if (best >= 0) {
      return best;
    }
    for (int b = 0; b < BODY_COUNT; b++) {
      lon1[b] = lon0[b];
    }
  }
  return signStart;
}

struct Lunation {
  bool full;     // false = new moon, true = full moon
  int64_t time;  // UTC
  double lon;    // the Moon's longitude at that moment
};

// The next new or full moon after utc, whichever comes first.
inline Lunation nextLunation(int64_t utc) {
  const MoonInfo now = moonInfo(utc);
  Lunation l;
  l.full = now.elongation < 180;
  const double target = l.full ? 180 : 0;
  auto f = [&](int64_t t) { return angleDiff(moonInfo(t).elongation, target); };
  int64_t t = utc;
  while (f(t + 6 * 3600) < 0) {  // elongation grows ~3 degrees in 6 hours
    t += 6 * 3600;
  }
  l.time = bisect(f, t, t + 6 * 3600);
  l.lon = moonPosition(l.time).lon;
  return l;
}

// ---------------------------------------------------------------- day and decan

// Planet ruling a weekday (0 = Sunday): Sun, Moon, Mars, Mercury, Jupiter, Venus, Saturn.
inline int dayRuler(int weekday) {
  static const int RULERS[] = {SUN, MOON, MARS, MERCURY, JUPITER, VENUS, SATURN};
  return RULERS[weekday % 7];
}

// The 36 decans of the zodiac (10 degrees each), Chaldean order starting with
// Mars at 0 Aries, and the Golden Dawn's Minor Arcana card for each: the
// cardinal signs take the 2-4, the fixed signs 5-7, the mutable signs 8-10 of
// their element's suit.
struct Decan {
  int sign;       // 0 = Aries .. 11 = Pisces
  int part;       // 1, 2 or 3: which third of the sign
  int ruler;      // Body
  int cardIndex;  // index into DECK (cards.h)
};

inline Decan decanOf(double lon) {
  static const int CHALDEAN[] = {MARS, SUN, VENUS, MERCURY, MOON, SATURN, JUPITER};
  static const int SUIT_BASE[] = {22, 64, 50, 36};  // Wands, Pentacles, Swords, Cups (fire, earth, air, water)
  const int decan = (int)(rev(lon) / 10.0) % 36;
  const int sign = decan / 3;
  const int number = 2 + (sign % 3) * 3 + decan % 3;  // 2..10
  return {sign, decan % 3 + 1, CHALDEAN[decan % 7], SUIT_BASE[sign % 4] + number - 1};
}

}  // namespace astro
