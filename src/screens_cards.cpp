// The tarot screens: home, card, details and sleep.

#include "screens.h"

#include "card_details.h"
#include "card_images.h"
#include "cards.h"
#include "symbols.h"
#include "ui.h"

static_assert(CARD_IMAGE_COUNT == CARD_COUNT,
              "card_images.h does not match cards.h: rerun tools/convert_cards.py");
static_assert(sizeof(DETAILS) / sizeof(DETAILS[0]) == CARD_COUNT,
              "card_details.h must have one entry per card in cards.h");

void drawHome(bool drawnToday) {
  auto& d = M5.Display;
  beginFrame();
  drawBorder();

  // A field of small crosses around the wheel.
  const int wx = CX, wy = 72, wr = 34;
  for (int y = 18; y <= 130; y += 14) {
    for (int x = 16; x <= 184; x += 14) {
      int dx = x - wx, dy = y - wy;
      if (dx * dx + dy * dy < (wr + 12) * (wr + 12)) {
        continue;
      }
      d.drawFastHLine(x - 2, y, 5, TFT_BLACK);
      d.drawFastVLine(x, y - 2, 5, TFT_BLACK);
    }
  }
  drawWheel(wx, wy, wr);

  d.setTextSize(2);
  if (drawnToday) {
    d.drawString("TODAY'S CARD", CX, 148);
    divider(168, 40);
    d.drawString("SCROLL TO SEE", CX, 174);
  } else {
    d.drawString("THE CARD WAITS", CX, 148);
    divider(168, 40);
    d.drawString("SCROLL TO TURN", CX, 174);
  }
  endFrame();
}

// 1-bit bitmap (bit set = black); reversed rotates it 180 degrees.
static void drawCardImage(int idx, int x0, int y0, bool flip) {
  auto& d = M5.Display;
  const uint8_t* img = CARD_IMAGES[idx];
  const int rowBytes = (CARD_IMG_W + 7) / 8;
  for (int y = 0; y < CARD_IMG_H; y++) {
    for (int x = 0; x < CARD_IMG_W; x++) {
      uint8_t b = pgm_read_byte(&img[y * rowBytes + x / 8]);
      if (!(b & (0x80 >> (x & 7)))) {
        continue;
      }
      int px = flip ? CARD_IMG_W - 1 - x : x;
      int py = flip ? CARD_IMG_H - 1 - y : y;
      d.drawPixel(x0 + px, y0 + py, TFT_BLACK);
    }
  }
  d.drawRect(x0 - 1, y0 - 1, CARD_IMG_W + 2, CARD_IMG_H + 2, TFT_BLACK);
}

// Image on the left, name and meaning on the right, the date of the draw below.
void drawCardPage(int idx, bool reversed, uint32_t drawnDay) {
  auto& d = M5.Display;
  const Card& c = DECK[idx];
  beginFrame();
  drawBorder();

  const int imgX = 10, imgY = (W - CARD_IMG_H) / 2;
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

  char date[12];
  snprintf(date, sizeof(date), "%d %s", (int)(drawnDay % 100),
           MONTH_ABBR[(drawnDay / 100 % 100 + 11) % 12]);
  d.setTextSize(1);
  d.drawString(date, colX, 180);
  endFrame();
}

// "THE HANGED MAN" -> "The Hanged Man", "KNIGHT OF CUPS" -> "Knight of Cups".
static String titleCase(const char* name) {
  String s(name);
  s.toLowerCase();
  bool wordStart = true;
  for (unsigned i = 0; i < s.length(); i++) {
    if (wordStart && !(s.substring(i, i + 3) == "of " && i > 0)) {
      s.setCharAt(i, toupper(s[i]));
    }
    wordStart = s[i] == ' ';
  }
  return s;
}

// Title, a short reading, and the way back.
void drawDetailsPage(int idx, bool reversed) {
  auto& d = M5.Display;
  beginFrame();
  drawBorder();

  String title = titleCase(DECK[idx].name);
  d.setFont(&fonts::FreeSerif12pt7b);
  if (d.textWidth(title.c_str()) > 180) {
    d.setFont(&fonts::FreeSerif9pt7b);
  }
  d.drawString(title.c_str(), CX, 14);

  d.setFont(&fonts::Font0);
  if (reversed) {
    d.drawString("- REVERSED -", CX, 41);
  } else {
    divider(44, 30);
  }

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
  d.drawString("SCROLL FOR SKY", CX, 174);
  endFrame();
}

void drawSleeping() {
  auto& d = M5.Display;
  beginFrame(true);
  drawBorder();
  drawDottedRings(CX, 72, 5, 9);
  d.setTextSize(2);
  d.drawString("THE CARD SLEEPS", CX, 148);
  divider(168, 40);
  d.drawString("PRESS POWER", CX, 174);
  endFrame();
}
