#include "symbols.h"

#include "cards.h"
#include "ui.h"

// Coordinates are relative to the symbol's center; with flip (reversed card)
// the drawing is rotated 180 degrees.
struct SymbolCtx {
  int cx, cy;
  bool flip;
};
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

void drawWheel(int cx, int cy, float r) {
  S = {cx, cy, false};
  wheel(r);
}

void drawDottedRings(int cx, int cy, int rings, float spacing) {
  S = {cx, cy, false};
  dottedRings(rings, spacing);
}

void drawSymbol(int idx, int cx, int cy, float r, bool flip) {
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
      for (float x : {-r * 0.75f, -r * 0.6f, r * 0.6f, r * 0.75f}) {
        sLine(x, -r, x, r);
      }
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
      for (float x : {-r, r}) {
        for (float y : {-r * 0.85f, r * 0.85f}) {
          sCircle(x, y, 3);
        }
      }
      break;
    default:
      dottedRings(4, r / 4);
      break;
  }
}

void drawSymbolPage(int idx, bool reversed) {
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
