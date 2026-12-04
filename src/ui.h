#pragma once
// Drawing basics shared by every screen: frames, borders, dividers, text.

#include <M5Unified.h>
#include <vector>

constexpr int W = 200;       // the CoreInk display is 200 x 200
constexpr int CX = W / 2;

extern const char* const MONTH_ABBR[12];    // "JAN" ... "DEC"
extern const char* const WEEKDAY_ABBR[7];   // "SUN" ... "SAT"

// Starts drawing a new screen: white background, Font0, centered text.
// Every FULL_REFRESH_EVERY frames (or when forced) the e-ink does a slow full
// refresh to clear ghosting; otherwise a fast partial one.
void beginFrame(bool forceFull = false);
void endFrame();

void drawBorder();
void divider(int y, int halfWidth = 30);

// Word-wraps text to maxW pixels using the current font. A word too long for a
// line on its own is split near the middle with a hyphen.
// Mirrored by tools/check_layout.py: keep the two in sync.
std::vector<String> wrapLines(const String& s, int maxW);

// Centered, uppercase Font0 text wrapped by words. Returns the next y.
int drawWrapped(const char* text, int y, int size, int maxW, int lineGap, int cx = CX);
