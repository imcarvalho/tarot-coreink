// Tarot on the M5Stack CoreInk - v2
//
// Top button or pressing the wheel: home -> card -> details -> home.
// Rolling the wheel (up/down) on a card switches between the card and its details.
// One card per day: once drawn, today's card stays until midnight (RTC date,
// saved in flash so it survives power off). The next day a new one can be drawn.
// Power button (side): turns off right away. Press power again to turn on.
// After IDLE_TIMEOUT_MS with no input it turns itself off.
// On battery "off" really cuts the power; on USB the power can't be cut, so the
// chip goes into deep sleep instead and the power button wakes it.

#include <M5Unified.h>
#include <Preferences.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <vector>
#include "cards.h"
#include "card_images.h"
#include "card_details.h"

static constexpr int W = 200;
static constexpr int CX = W / 2;
static constexpr uint32_t IDLE_TIMEOUT_MS = 60 * 1000;
static constexpr int FULL_REFRESH_EVERY = 5;   // clears e-ink "ghosting"
static constexpr uint8_t REVERSED_CHANCE = 77; // out of 256, ~30%

enum class Screen { Waiting, Card, Details, Sleeping };
static Screen screen = Screen::Waiting;
static uint32_t lastInput = 0;
static uint32_t bootMs = 0;
static int frames = 0;
static int curCard = 0;
static bool curReversed = false;

static_assert(CARD_IMAGE_COUNT == CARD_COUNT,
              "card_images.h does not match cards.h: rerun tools/convert_cards.py");
static_assert(sizeof(DETAILS) / sizeof(DETAILS[0]) == CARD_COUNT,
              "card_details.h must have one entry per card in cards.h");

// Today's draw, persisted in NVS flash.
static Preferences prefs;
static uint32_t drawnDay = 0;  // YYYYMMDD of the last draw, 0 = never

// ---------------------------------------------------------------- drawing basics

static void beginFrame(bool forceFull = false) {
  auto& d = M5.Display;
  bool full = forceFull || (frames++ % FULL_REFRESH_EVERY == 0);
  d.setEpdMode(full ? epd_mode_t::epd_quality : epd_mode_t::epd_fast);
  d.startWrite();
  d.fillScreen(TFT_WHITE);
  d.setFont(&fonts::Font0);
  d.setTextColor(TFT_BLACK, TFT_WHITE);
  d.setTextDatum(textdatum_t::top_center);
}

static void endFrame() {
  M5.Display.endWrite();
  M5.Display.waitDisplay();
}

static void drawBorder() {
  M5.Display.drawRect(3, 3, 194, 194, TFT_BLACK);
  M5.Display.drawRect(6, 6, 188, 188, TFT_BLACK);
}

static void divider(int y, int halfWidth = 30) {
  M5.Display.drawFastHLine(CX - halfWidth, y, halfWidth * 2, TFT_BLACK);
}

// Word-wraps text to maxW pixels using the current font. A word too long for a
// line on its own is split near the middle with a hyphen.
// Mirrored by tools/check_layout.py: keep the two in sync.
static std::vector<String> wrapLines(const String& s, int maxW) {
  auto& d = M5.Display;
  std::vector<String> lines;
  String line;
  int start = 0;
  while (start <= (int)s.length()) {
    int end = s.indexOf(' ', start);
    if (end < 0) end = s.length();
    String word = s.substring(start, end);
    while (d.textWidth(word.c_str()) > maxW) {
      if (line.length()) {
        lines.push_back(line);
        line = "";
      }
      int cut = (word.length() + 1) / 2;
      while (cut > 1 && d.textWidth((word.substring(0, cut) + "-").c_str()) > maxW) cut--;
      lines.push_back(word.substring(0, cut) + "-");
      word = word.substring(cut);
    }
    String trial = line.length() ? line + " " + word : word;
    if (line.length() && d.textWidth(trial.c_str()) > maxW) {
      lines.push_back(line);
      line = word;
    } else {
      line = trial;
    }
    start = end + 1;
  }
  if (line.length()) lines.push_back(line);
  return lines;
}

// Centered, uppercase Font0 text wrapped by words. Returns the next y.
static int drawWrapped(const char* text, int y, int size, int maxW, int lineGap,
                       int cx = CX) {
  auto& d = M5.Display;
  d.setTextSize(size);
  String s(text);
  s.toUpperCase();
  for (const String& line : wrapLines(s, maxW)) {
    d.drawString(line.c_str(), cx, y);
    y += 8 * size + lineGap;
  }
  return y;
}

// ---------------------------------------------------------------- symbols
// Coordinates are relative to the symbol's center; with flip (reversed card)
// the drawing is rotated 180 degrees.

struct SymbolCtx { int cx, cy; bool flip; };
static SymbolCtx S;

static int sx(float x) { return S.cx + (int)lroundf(S.flip ? -x : x); }
static int sy(float y) { return S.cy + (int)lroundf(S.flip ? -y : y); }

static void sLine(float x0, float y0, float x1, float y1) {
  M5.Display.drawLine(sx(x0), sy(y0), sx(x1), sy(y1), TFT_BLACK);
}
static void sCircle(float x, float y, float r) {
  M5.Display.drawCircle(sx(x), sy(y), (int)lroundf(r), TFT_BLACK);
}
static void sDisc(float x, float y, float r, int color = TFT_BLACK) {
  M5.Display.fillCircle(sx(x), sy(y), (int)lroundf(r), color);
}
static void sThickCircle(float x, float y, float r) {
  sCircle(x, y, r);
  sCircle(x, y, r - 1);
}

static void vertex(int i, int n, float r, float start, float& x, float& y) {
  float a = start + 2.0f * PI * i / n;
  x = cosf(a) * r;
  y = sinf(a) * r;
}

static void polygon(int n, float r, float start) {
  for (int i = 0; i < n; i++) {
    float x0, y0, x1, y1;
    vertex(i, n, r, start, x0, y0);
    vertex(i + 1, n, r, start, x1, y1);
    sLine(x0, y0, x1, y1);
  }
}

static void starPolygon(int n, int step, float r, float start) {
  for (int k = 0; k < n; k++) {
    float x0, y0, x1, y1;
    vertex((k * step) % n, n, r, start, x0, y0);
    vertex(((k + 1) * step) % n, n, r, start, x1, y1);
    sLine(x0, y0, x1, y1);
  }
}

static void spokes(int n, float r0, float r1, float start) {
  for (int i = 0; i < n; i++) {
    float a = start + 2.0f * PI * i / n;
    sLine(cosf(a) * r0, sinf(a) * r0, cosf(a) * r1, sinf(a) * r1);
  }
}

static void wheel(float r) {
  sThickCircle(0, 0, r);
  spokes(8, 0, r - 3, 0.17f);
}

static void dottedRings(int rings, float spacing) {
  sDisc(0, 0, 2);
  for (int k = 1; k <= rings; k++) {
    float r = k * spacing;
    int dots = 6 * k;
    for (int i = 0; i < dots; i++) {
      float a = 2.0f * PI * i / dots;
      M5.Display.fillRect(sx(cosf(a) * r), sy(sinf(a) * r), 2, 2, TFT_BLACK);
    }
  }
}

static void drawSymbol(int idx, int cx, int cy, float r, bool flip) {
  S = {cx, cy, flip};
  const float up = -PI / 2;
  switch (idx) {
    case 0:  // Fool: the zero and the leap
      sThickCircle(0, 0, r * 0.7f);
      sDisc(r * 0.78f, -r * 0.78f, 4);
      break;
    case 1:  // Magician: infinity
      sThickCircle(-r * 0.4f, 0, r * 0.4f);
      sThickCircle(r * 0.4f, 0, r * 0.4f);
      break;
    case 2:  // High Priestess: two pillars and the moon
      for (float x : {-r * 0.75f, -r * 0.6f, r * 0.6f, r * 0.75f}) sLine(x, -r, x, r);
      sCircle(0, 0, r * 0.3f);
      sDisc(r * 0.12f, 0, r * 0.28f, TFT_WHITE);
      break;
    case 3:  // Empress: Venus
      sThickCircle(0, -r * 0.3f, r * 0.45f);
      sLine(0, r * 0.15f, 0, r);
      sLine(-r * 0.35f, r * 0.55f, r * 0.35f, r * 0.55f);
      break;
    case 4:  // Emperor: square within a square
      polygon(4, r * 0.9f, PI / 4);
      polygon(4, r * 0.5f, 0);
      break;
    case 5:  // Hierophant: triple cross
      sLine(0, -r, 0, r);
      sLine(-r * 0.3f, -r * 0.6f, r * 0.3f, -r * 0.6f);
      sLine(-r * 0.5f, -r * 0.25f, r * 0.5f, -r * 0.25f);
      sLine(-r * 0.7f, r * 0.1f, r * 0.7f, r * 0.1f);
      break;
    case 6:  // Lovers: vesica piscis
      sThickCircle(-r * 0.3f, 0, r * 0.6f);
      sThickCircle(r * 0.3f, 0, r * 0.6f);
      break;
    case 7:  // Chariot: heptagram
      starPolygon(7, 3, r, up);
      break;
    case 8:  // Strength: concentric circles with a core
      sThickCircle(0, 0, r);
      sCircle(0, 0, r * 0.65f);
      sDisc(0, 0, r * 0.3f);
      break;
    case 9:  // Hermit: the lantern's star
      polygon(3, r, up);
      polygon(3, r, PI / 2);
      sCircle(0, 0, r * 0.25f);
      break;
    case 10:  // Wheel of Fortune
      wheel(r);
      sCircle(0, 0, r * 0.3f);
      break;
    case 11: {  // Justice: scales
      float b = -r * 0.55f;
      sLine(0, -r, 0, r);
      sLine(-r * 0.85f, b, r * 0.85f, b);
      for (float s : {-1.0f, 1.0f}) {
        float x = s * r * 0.85f;
        sLine(x, b, x - r * 0.3f, r * 0.1f);
        sLine(x, b, x + r * 0.3f, r * 0.1f);
        sLine(x - r * 0.3f, r * 0.1f, x + r * 0.3f, r * 0.1f);
      }
      sLine(-r * 0.4f, r, r * 0.4f, r);
      break;
    }
    case 12:  // Hanged Man: gallows and inverted triangle
      sLine(-r * 0.6f, -r, r * 0.6f, -r);
      sLine(0, -r, 0, -r * 0.55f);
      polygon(3, r * 0.75f, PI / 2);
      break;
    case 13: {  // Death: sun setting on the horizon
      float h = r * 0.35f;
      sThickCircle(0, h, r * 0.65f);
      M5.Display.fillRect(min(sx(-r), sx(r)), min(sy(h + 1), sy(r)), (int)(2 * r) + 1,
                          (int)(r - h), TFT_WHITE);
      sLine(-r, h, r, h);
      sLine(-r * 0.6f, h + r * 0.3f, r * 0.6f, h + r * 0.3f);
      sLine(-r * 0.25f, h + r * 0.6f, r * 0.25f, h + r * 0.6f);
      break;
    }
    case 14:  // Temperance: hourglass of triangles
      sLine(-r * 0.6f, -r, r * 0.6f, -r);
      sLine(-r * 0.6f, r, r * 0.6f, r);
      sLine(-r * 0.6f, -r, r * 0.6f, r);
      sLine(r * 0.6f, -r, -r * 0.6f, r);
      break;
    case 15:  // Devil: inverted pentagram
      sThickCircle(0, 0, r);
      starPolygon(5, 2, r - 3, PI / 2);
      break;
    case 16:  // Tower: tower and lightning bolt
      sLine(-r * 0.3f, -r * 0.5f, -r * 0.3f, r);
      sLine(r * 0.3f, -r * 0.5f, r * 0.3f, r);
      sLine(-r * 0.6f, r, r * 0.6f, r);
      sLine(-r * 0.4f, -r * 0.5f, r * 0.4f, -r * 0.5f);
      sLine(-r * 0.4f, -r * 0.5f, 0, -r * 0.85f);
      sLine(r * 0.4f, -r * 0.5f, 0, -r * 0.85f);
      sLine(r, -r, r * 0.55f, -r * 0.55f);
      sLine(r * 0.55f, -r * 0.55f, r * 0.8f, -r * 0.45f);
      sLine(r * 0.8f, -r * 0.45f, r * 0.35f, -r * 0.05f);
      break;
    case 17: {  // Star: 8-pointed star
      const int n = 16;
      for (int i = 0; i < n; i++) {
        float r0 = (i % 2) ? r * 0.4f : r;
        float r1 = (i % 2) ? r : r * 0.4f;
        float x0, y0, x1, y1;
        vertex(i, n, r0, up, x0, y0);
        vertex(i + 1, n, r1, up, x1, y1);
        sLine(x0, y0, x1, y1);
      }
      break;
    }
    case 18:  // Moon: crescent
      sDisc(0, 0, r * 0.85f);
      sDisc(r * 0.4f, -r * 0.15f, r * 0.75f, TFT_WHITE);
      break;
    case 19:  // Sun: disc and rays
      sThickCircle(0, 0, r * 0.45f);
      sDisc(0, 0, r * 0.15f);
      spokes(12, r * 0.6f, r, 0);
      break;
    case 20:  // Judgement: rising arrow and the trumpet's sound
      sLine(0, r, 0, -r);
      sLine(0, -r, -r * 0.25f, -r * 0.7f);
      sLine(0, -r, r * 0.25f, -r * 0.7f);
      for (int i = 0; i < 3; i++) {
        float y = r * (0.6f - i * 0.4f);
        sLine(-r * 0.85f, y, -r * 0.4f, y);
        sLine(r * 0.4f, y, r * 0.85f, y);
      }
      break;
    case 21:  // World: wreath and the four corners
      M5.Display.drawEllipse(cx, cy, (int)(r * 0.55f), (int)r, TFT_BLACK);
      M5.Display.drawEllipse(cx, cy, (int)(r * 0.55f) - 1, (int)r - 1, TFT_BLACK);
      for (float x : {-r, r})
        for (float y : {-r * 0.85f, r * 0.85f}) sCircle(x, y, 3);
      break;
    default:
      dottedRings(4, r / 4);
      break;
  }
}

// ---------------------------------------------------------------- date

static uint32_t todayKey() {
  auto dt = M5.Rtc.getDateTime();
  return dt.date.year * 10000u + dt.date.month * 100u + dt.date.date;
}

static bool drawnToday() { return drawnDay != 0 && drawnDay == todayKey(); }

// The RTC keeps running while the CoreInk is off. If it was never set, or lost
// power, set it from the time this firmware was compiled (the computer's local
// time), so the day rolls over at local midnight.
static void initClock() {
  static const char MONTHS[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = {0};
  int day, year, hh, mm, ss;
  sscanf(__DATE__, "%3s %d %d", mon, &day, &year);
  sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);
  int month = (strstr(MONTHS, mon) - MONTHS) / 3 + 1;
  uint32_t buildKey = year * 10000u + month * 100u + day;

  if (M5.Rtc.getVoltLow() || todayKey() < buildKey) {
    m5::rtc_datetime_t dt;
    dt.date = {(int16_t)year, (int8_t)month, (int8_t)day, 0};
    dt.time = {(int8_t)hh, (int8_t)mm, (int8_t)ss};
    M5.Rtc.setDateTime(dt);
    Serial.println("RTC set from build time");
  }
  auto now = M5.Rtc.getDateTime();
  Serial.printf("RTC: %04d-%02d-%02d %02d:%02d:%02d\n", now.date.year, now.date.month,
                now.date.date, now.time.hours, now.time.minutes, now.time.seconds);
}

// ---------------------------------------------------------------- screens

static void drawWaiting() {
  auto& d = M5.Display;
  beginFrame();
  drawBorder();

  const int wx = CX, wy = 72, wr = 34;
  for (int y = 18; y <= 130; y += 14) {
    for (int x = 16; x <= 184; x += 14) {
      int dx = x - wx, dy = y - wy;
      if (dx * dx + dy * dy < (wr + 12) * (wr + 12)) continue;
      d.drawFastHLine(x - 2, y, 5, TFT_BLACK);
      d.drawFastVLine(x, y - 2, 5, TFT_BLACK);
    }
  }
  S = {wx, wy, false};
  wheel(wr);

  d.setTextSize(2);
  if (drawnToday()) {
    d.drawString("TODAY'S CARD", CX, 148);
    divider(168, 40);
    d.drawString("PRESS TO SEE", CX, 174);
  } else {
    d.drawString("THE CARD WAITS", CX, 148);
    divider(168, 40);
    d.drawString("PRESS TO TURN", CX, 174);
  }
  endFrame();
  screen = Screen::Waiting;
}

// 1-bit bitmap (bit set = black); reversed rotates it 180 degrees.
static void drawCardImage(int idx, int x0, int y0, bool flip) {
  auto& d = M5.Display;
  const uint8_t* img = CARD_IMAGES[idx];
  const int rowBytes = (CARD_IMG_W + 7) / 8;
  for (int y = 0; y < CARD_IMG_H; y++) {
    for (int x = 0; x < CARD_IMG_W; x++) {
      uint8_t b = pgm_read_byte(&img[y * rowBytes + x / 8]);
      if (!(b & (0x80 >> (x & 7)))) continue;
      int px = flip ? CARD_IMG_W - 1 - x : x;
      int py = flip ? CARD_IMG_H - 1 - y : y;
      d.drawPixel(x0 + px, y0 + py, TFT_BLACK);
    }
  }
  d.drawRect(x0 - 1, y0 - 1, CARD_IMG_W + 2, CARD_IMG_H + 2, TFT_BLACK);
}

// Image on the left, name and meaning on the right.
static void drawCardImagePage(int idx, bool reversed) {
  auto& d = M5.Display;
  const Card& c = DECK[idx];
  beginFrame();
  drawBorder();

  const int imgX = 10, imgY = (200 - CARD_IMG_H) / 2;
  drawCardImage(idx, imgX, imgY, reversed);

  const int colL = imgX + CARD_IMG_W + 3, colR = 193;  // 76 px = 12 chars
  const int colW = colR - colL, colX = (colL + colR) / 2;

  // Long numerals (KNIGHT, QUEEN) drop to the small font.
  d.setTextSize(2);
  if (d.textWidth(c.numeral) > colW) {
    d.setTextSize(1);
    d.drawString(c.numeral, colX, 18);
  } else {
    d.drawString(c.numeral, colX, 14);
  }
  d.drawFastHLine(colX - 14, 33, 28, TFT_BLACK);
  int y = drawWrapped(c.name, 40, 1, colW, 3, colX);
  if (reversed) {
    d.setTextSize(1);
    d.drawString("REVERSED", colX, y + 2);
    y += 13;
  }
  d.drawFastHLine(colX - 14, y + 3, 28, TFT_BLACK);
  drawWrapped(reversed ? c.reversed : c.upright, y + 11, 1, colW, 4, colX);

  static const char* const MON[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  char date[12];
  snprintf(date, sizeof(date), "%d %s", (int)(drawnDay % 100),
           MON[(drawnDay / 100 % 100 + 11) % 12]);
  d.setTextSize(1);
  d.drawString(date, colX, 180);
  endFrame();
}

// Old second page (geometric symbol), unused for now. Symbols only exist for
// the Major Arcana; other cards fall back to dotted rings.
[[maybe_unused]] static void drawSymbolPage(int idx, bool reversed) {
  auto& d = M5.Display;
  const Card& c = DECK[idx];
  beginFrame();
  drawBorder();

  d.setTextSize(2);
  d.drawString(c.numeral, CX, 13);
  divider(32, 20);
  if (reversed) {
    d.setTextSize(1);
    d.drawString("- REVERSED -", CX, 37);
  }

  drawSymbol(idx, CX, 78, 28, reversed);

  int y = drawWrapped(c.name, 114, 2, 176, 2);
  divider(y + 2, 20);
  drawWrapped(reversed ? c.reversed : c.upright, y + 9, 1, 172, 3);

  endFrame();
}

// "THE HANGED MAN" -> "The Hanged Man", "KNIGHT OF CUPS" -> "Knight of Cups".
static String titleCase(const char* name) {
  String s(name);
  s.toLowerCase();
  bool wordStart = true;
  for (unsigned i = 0; i < s.length(); i++) {
    if (wordStart && !(s.substring(i, i + 3) == "of " && i > 0)) s.setCharAt(i, toupper(s[i]));
    wordStart = s[i] == ' ';
  }
  return s;
}

// Details page: title, a short reading, and the way back.
static void drawDetailsPage(int idx, bool reversed) {
  auto& d = M5.Display;
  beginFrame();
  drawBorder();

  String title = titleCase(DECK[idx].name);
  d.setFont(&fonts::FreeSerif12pt7b);
  if (d.textWidth(title.c_str()) > 180) d.setFont(&fonts::FreeSerif9pt7b);
  d.drawString(title.c_str(), CX, 14);

  d.setFont(&fonts::Font0);
  if (reversed) d.drawString("- REVERSED -", CX, 41);
  else divider(44, 30);

  // Body, vertically centered between the header and the footer.
  d.setFont(&fonts::FreeSerif9pt7b);
  const char* text = reversed ? DETAILS[idx].reversed : DETAILS[idx].upright;
  auto lines = wrapLines(String(text), 176);
  const int lineH = 16, top = 52, bottom = 164;
  int y = top + (bottom - top - (int)lines.size() * lineH) / 2;
  for (const String& line : lines) {
    d.drawString(line.c_str(), CX, y);
    y += lineH;
  }

  d.setFont(&fonts::Font0);
  divider(168, 40);
  d.setTextSize(2);
  d.drawString("PRESS TO RETURN", CX, 174);
  endFrame();
}

static void showCard() {
  drawCardImagePage(curCard, curReversed);
  screen = Screen::Card;
}

static void showDetails() {
  drawDetailsPage(curCard, curReversed);
  screen = Screen::Details;
}

static void drawSleeping() {
  auto& d = M5.Display;
  beginFrame(true);
  drawBorder();
  S = {CX, 72, false};
  dottedRings(5, 9);
  d.setTextSize(2);
  d.drawString("THE CARD SLEEPS", CX, 148);
  divider(168, 40);
  d.drawString("PRESS POWER", CX, 174);
  endFrame();
}

// ---------------------------------------------------------------- logic

static void turnCard() {
  if (drawnToday()) {  // already drawn: show the same card again
    showCard();
    return;
  }
  // The exact moment of the press shuffles the generator, like cutting the deck.
  uint32_t seed = esp_random() ^ micros();
  int idx = seed % CARD_COUNT;
  if (drawnDay && idx == curCard)  // never the same card as the previous draw
    idx = (idx + 1 + (seed >> 8) % (CARD_COUNT - 1)) % CARD_COUNT;
  curCard = idx;
  curReversed = ((esp_random() ^ (seed >> 16)) & 0xFF) < REVERSED_CHANCE;
  drawnDay = todayKey();
  prefs.putUInt("day", drawnDay);
  prefs.putUChar("card", curCard);
  prefs.putBool("rev", curReversed);
  showCard();
}

static constexpr gpio_num_t PWR_BTN = GPIO_NUM_27;  // CoreInk power button, active low

static void sleepNow() {
  drawSleeping();
  screen = Screen::Sleeping;
  // M5Unified arms no wake-up source on the CoreInk. On battery that's fine (the
  // power is cut and the button powers it back on in hardware), but on USB the
  // chip would deep-sleep forever. Let the power button wake it.
  while (digitalRead(PWR_BTN) == LOW) delay(10);  // don't wake on the same press
  rtc_gpio_pullup_en(PWR_BTN);
  rtc_gpio_pulldown_dis(PWR_BTN);
  esp_sleep_enable_ext0_wakeup(PWR_BTN, 0);
  M5.Power.powerOff();
}

void setup() {
  auto cfg = M5.config();
  cfg.internal_spk = false;  // buzzer off
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.setRotation(0);
  initClock();
  prefs.begin("tarot", false);
  drawnDay = prefs.getUInt("day", 0);
  curCard = prefs.getUChar("card", 0) % CARD_COUNT;
  curReversed = prefs.getBool("rev", false);
  bootMs = millis();
  drawWaiting();
  lastInput = millis();
}

void loop() {
  M5.update();
  uint32_t now = millis();

  if (M5.BtnEXT.wasPressed() || M5.BtnB.wasPressed()) {
    lastInput = now;
    if (screen == Screen::Card) showDetails();
    else if (screen == Screen::Details) drawWaiting();
    else turnCard();
  }

  // Rolling the wheel flips between the card and its details.
  if (M5.BtnA.wasPressed() || M5.BtnC.wasPressed()) {
    lastInput = now;
    if (screen == Screen::Card) showDetails();
    else if (screen == Screen::Details) showCard();
  }

  // Ignore the power press that turned the device on.
  if (now - bootMs > 2000 && M5.BtnPWR.wasClicked()) {
    sleepNow();
  }

  if (screen != Screen::Sleeping && now - lastInput > IDLE_TIMEOUT_MS) {
    sleepNow();
  }

  M5.delay(10);
}
