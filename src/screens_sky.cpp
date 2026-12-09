// The sky screens: The Heavens (moon page) and the almanac (sky page).
// All times are Porto time.

#include "screens.h"

#include "astro.h"
#include "cards.h"
#include "clock.h"
#include "ui.h"

// The Moon with its lit part white and its dark part a 50% gray dither.
// elongation: Moon - Sun longitude (0 new, 90 first quarter, 180 full, 270 last).
// Waxing moons are lit on the right, as seen from the northern hemisphere.
static void drawMoon(int cx, int cy, int r, double elongation) {
  auto& d = M5.Display;
  const double c = cos(elongation * astro::DEG);
  const bool waxing = elongation < 180;
  for (int y = -r; y <= r; y++) {
    const double w = sqrt((double)r * r - (double)y * y);
    // Lit span along this row: [w*c, w] when waxing, [-w, -w*c] when waning.
    const double litL = waxing ? w * c : -w, litR = waxing ? w : -w * c;
    for (int x = (int)-w; x <= (int)w; x++) {
      bool lit = x >= litL && x <= litR;
      if (!lit && ((x + y) & 1)) {
        d.drawPixel(cx + x, cy + y, TFT_BLACK);
      }
    }
  }
  d.drawCircle(cx, cy, r, TFT_BLACK);
}

static void dottedCircle(int cx, int cy, int r, int dots) {
  for (int i = 0; i < dots; i++) {
    float a = 2.0f * PI * i / dots;
    M5.Display.fillRect(cx + (int)lroundf(cosf(a) * r), cy + (int)lroundf(sinf(a) * r), 2, 2,
                        TFT_BLACK);
  }
}

// "21:14", or "--:--" when there is no such event that day (minutes < 0).
static void formatTime(char* out, size_t n, int minutes) {
  if (minutes < 0) {
    snprintf(out, n, "--:--");
  } else {
    snprintf(out, n, "%02d:%02d", minutes / 60, minutes % 60);
  }
}

// "SAT 08:12" in Porto time.
static void formatWhen(char* out, size_t n, int64_t utc) {
  astro::Civil c = astro::lisbonTime(utc);
  snprintf(out, n, "%s %02d:%02d", WEEKDAY_ABBR[c.weekday], c.hour, c.minute);
}

void drawMoonPage() {
  auto& d = M5.Display;
  const int64_t utc = nowUtc();
  const astro::Civil today = astro::lisbonTime(utc);
  const astro::MoonInfo moon = astro::moonInfo(utc);
  const astro::RiseSet rs = astro::moonRiseSet(today.year, today.month, today.day);

  beginFrame();
  drawBorder();

  const int mx = CX, my = 52;
  dottedCircle(mx, my, 37, 48);
  dottedCircle(mx, my, 43, 60);
  drawMoon(mx, my, 27, moon.elongation);

  divider(101, 40);
  d.setTextSize(2);
  d.drawString("THE HEAVENS", CX, 106);

  char line[48];
  d.setTextSize(1);
  snprintf(line, sizeof(line), "%d %s %d  -  %d%% LIT", today.day, MONTH_ABBR[today.month - 1],
           today.year, (int)lround(moon.illumination * 100));
  d.drawString(line, CX, 126);

  d.setTextSize(2);
  d.drawString(astro::phaseName(moon.phase), CX, 140);
  snprintf(line, sizeof(line), "IN %s", astro::signName(moon.sign));
  d.drawString(line, CX, 159);

  char rise[12], set[12];
  formatTime(rise, sizeof(rise), rs.rise);
  formatTime(set, sizeof(set), rs.set);
  snprintf(line, sizeof(line), "RISE %s   SET %s", rise, set);
  d.setTextSize(1);
  d.drawString(line, CX, 182);
  endFrame();
}

// The Moon's course through its sign, retrogrades, the next lunation, the
// day's ruler and the Sun's decan card.
void drawSkyPage() {
  auto& d = M5.Display;
  const uint32_t t0 = millis();
  const int64_t utc = nowUtc();
  const astro::Civil now = astro::lisbonTime(utc);
  const astro::MoonInfo moon = astro::moonInfo(utc);
  const int64_t ingress = astro::nextMoonIngress(utc);
  const int64_t voidFrom = astro::voidOfCourseStart(utc, ingress);
  const unsigned rx = astro::retrogradeMask(utc);
  const astro::Lunation lun = astro::nextLunation(utc);
  const astro::Decan decan = astro::decanOf(astro::bodyLongitude(astro::SUN, utc));
  Serial.printf("sky computed in %lu ms\n", (unsigned long)(millis() - t0));

  beginFrame();
  drawBorder();
  char line[48], when[16];

  d.setTextSize(2);
  snprintf(line, sizeof(line), "TODAY %02d:%02d", now.hour, now.minute);
  d.drawString(line, CX, 11);
  d.setTextSize(1);
  d.drawString("PORTO", CX, 30);
  divider(43, 40);

  d.drawString("MOON IN", CX, 48);
  d.setTextSize(2);
  d.drawString(astro::signName(moon.sign), CX, 59);
  d.setTextSize(1);
  snprintf(line, sizeof(line), "%s %d%%", astro::phaseName(moon.phase),
           (int)lround(moon.illumination * 100));
  d.drawString(line, CX, 79);
  formatWhen(when, sizeof(when), ingress);
  snprintf(line, sizeof(line), "UNTIL %s", when);
  d.drawString(line, CX, 90);
  formatWhen(when, sizeof(when), voidFrom);
  snprintf(line, sizeof(line), "VOID FROM %s", when);
  d.drawString(line, CX, 101);

  String rxLine = "RX:";
  for (int b = astro::MERCURY; b <= astro::PLUTO; b++) {
    if (rx & (1u << b)) {
      rxLine += String(" ") + astro::bodyAbbr(b);
    }
  }
  if (!rx) {
    rxLine += " NONE";
  }
  d.drawString(rxLine.c_str(), CX, 112);
  divider(125, 40);

  astro::Civil lc = astro::lisbonTime(lun.time);
  snprintf(line, sizeof(line), "%s %d %s", lun.full ? "FULL MOON" : "NEW MOON", lc.day,
           MONTH_ABBR[lc.month - 1]);
  d.drawString(line, CX, 130);
  snprintf(line, sizeof(line), "AT %d %s %02d:%02d", (int)fmod(lun.lon, 30.0),
           astro::signName((int)(lun.lon / 30)), lc.hour, lc.minute);
  d.drawString(line, CX, 141);

  snprintf(line, sizeof(line), "DAY OF %s", astro::bodyName(astro::dayRuler(now.weekday)));
  d.drawString(line, CX, 152);
  static const char* const PART[] = {"I", "II", "III"};
  snprintf(line, sizeof(line), "SUN IN %s %s: %s", astro::signName(decan.sign),
           PART[decan.part - 1], astro::bodyName(decan.ruler));
  d.drawString(line, CX, 163);
  d.drawString(DECK[decan.cardIndex].name, CX, 174);
  endFrame();
}
