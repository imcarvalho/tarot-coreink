#pragma once
// Geometric line-art symbols. The dotted rings decorate the sleep screen and the
// wheel is currently unused; the Major Arcana symbols and the symbol page are kept for a
// possible future card page and are not used at the moment.

// An eight-spoked wheel of radius r centered on (cx, cy).
void drawWheel(int cx, int cy, float r);

// A center dot and `rings` rings of dots, `spacing` pixels apart.
void drawDottedRings(int cx, int cy, int rings, float spacing);

// The symbol of Major Arcana card idx (0-21); other cards get dotted rings.
// With flip (reversed card) the drawing is rotated 180 degrees.
void drawSymbol(int idx, int cx, int cy, float r, bool flip);

// Old second card page: numeral, symbol, name and short meaning. Unused for now.
void drawSymbolPage(int idx, bool reversed);
