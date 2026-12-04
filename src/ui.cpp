#include "ui.h"

static constexpr int FULL_REFRESH_EVERY = 5;  // clears e-ink "ghosting"
static int frames = 0;

const char* const MONTH_ABBR[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
const char* const WEEKDAY_ABBR[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

void beginFrame(bool forceFull) {
  auto& d = M5.Display;
  bool full = forceFull || (frames++ % FULL_REFRESH_EVERY == 0);
  d.setEpdMode(full ? epd_mode_t::epd_quality : epd_mode_t::epd_fast);
  d.startWrite();
  d.fillScreen(TFT_WHITE);
  d.setFont(&fonts::Font0);
  d.setTextColor(TFT_BLACK, TFT_WHITE);
  d.setTextDatum(textdatum_t::top_center);
}

void endFrame() {
  M5.Display.endWrite();
  M5.Display.waitDisplay();
}

void drawBorder() {
  M5.Display.drawRect(3, 3, 194, 194, TFT_BLACK);
  M5.Display.drawRect(6, 6, 188, 188, TFT_BLACK);
}

void divider(int y, int halfWidth) {
  M5.Display.drawFastHLine(CX - halfWidth, y, halfWidth * 2, TFT_BLACK);
}

std::vector<String> wrapLines(const String& s, int maxW) {
  auto& d = M5.Display;
  std::vector<String> lines;
  String line;
  int start = 0;
  while (start <= (int)s.length()) {
    int end = s.indexOf(' ', start);
    if (end < 0) {
      end = s.length();
    }
    String word = s.substring(start, end);
    while (d.textWidth(word.c_str()) > maxW) {
      if (line.length()) {
        lines.push_back(line);
        line = "";
      }
      int cut = (word.length() + 1) / 2;
      while (cut > 1 && d.textWidth((word.substring(0, cut) + "-").c_str()) > maxW) {
        cut--;
      }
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
  if (line.length()) {
    lines.push_back(line);
  }
  return lines;
}

int drawWrapped(const char* text, int y, int size, int maxW, int lineGap, int cx) {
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
