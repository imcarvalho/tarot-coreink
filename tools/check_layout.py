#!/usr/bin/env python3
"""Check that every card's text fits on screen, without flashing the device.

Uses the same word-wrapping as src/ui.cpp and the real glyph widths of the
fonts (read from the M5GFX library that PlatformIO downloaded into .pio/).
Run it after editing src/cards.h or src/card_details.h:

    python3 tools/check_layout.py

Keep the numbers below in sync with the layout constants in src/screens_cards.cpp.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / ".pio/libdeps/m5stack-coreink/M5GFX/src/lgfx/Fonts/GFXFF"

# Card page (Font0, 6 px per character, uppercase)
CARD_COL_W = 76
CARD_TEXT_BOTTOM = 176

# Details page
TITLE_MAX_W = 180       # FreeSerif12pt7b, falls back to FreeSerif9pt7b
BODY_MAX_W = 176        # FreeSerif9pt7b
BODY_MAX_LINES = 7


def load_gfx_font(name: str) -> dict[str, int]:
    path = FONTS / f"{name}.h"
    if not path.exists():
        sys.exit(f"{path} not found: build the project once (pio run) first")
    src = path.read_text()
    glyphs = re.findall(r"\{\s*\d+,\s*\d+,\s*\d+,\s*(\d+),\s*-?\d+,\s*-?\d+\s*\}", src)
    return {chr(0x20 + i): int(adv) for i, adv in enumerate(glyphs)}


def width_fn(font: dict[str, int] | None):
    if font is None:  # Font0
        return lambda s: len(s) * 6
    return lambda s: sum(font.get(c, 0) for c in s)


def wrap(text: str, max_w: int, width) -> list[str]:
    """Mirror of wrapLines() in src/ui.cpp."""
    lines, line = [], ""
    for word in text.split(" "):
        while width(word) > max_w:
            if line:
                lines.append(line)
                line = ""
            cut = (len(word) + 1) // 2
            while cut > 1 and width(word[:cut] + "-") > max_w:
                cut -= 1
            lines.append(word[:cut] + "-")
            word = word[cut:]
        trial = f"{line} {word}" if line else word
        if line and width(trial) > max_w:
            lines.append(line)
            line = word
        else:
            line = trial
    if line:
        lines.append(line)
    return lines


def title_case(name: str) -> str:
    small = {"of"}
    return " ".join(w if w.lower() in small and i else w.capitalize()
                    for i, w in enumerate(name.lower().split(" ")))


def main() -> None:
    cards = re.findall(r'\{"([^"]+)",\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\}',
                       (ROOT / "src/cards.h").read_text())
    details = re.findall(r'\{\s*"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)"\}',
                         (ROOT / "src/card_details.h").read_text())
    font0 = width_fn(None)
    serif9 = width_fn(load_gfx_font("FreeSerif9pt7b"))
    serif12 = width_fn(load_gfx_font("FreeSerif12pt7b"))
    problems = []

    if len(details) != len(cards):
        problems.append(f"{len(cards)} cards but {len(details)} details")

    for (num, name, up, rev), det in zip(cards, details):
        # Card page, right column
        n = len(wrap(name.upper(), CARD_COL_W, font0))
        for reversed_, meaning in ((False, up), (True, rev)):
            lines = wrap(meaning.upper(), CARD_COL_W, font0)
            y = 40 + n * 11 + (13 if reversed_ else 0) + 11 + len(lines) * 12
            if y > CARD_TEXT_BOTTOM:
                problems.append(f"{name}: card page meaning too long")
            if any(l.endswith("-") for l in lines):
                problems.append(f"{name}: hyphenated meaning {lines}")

        # Details page
        title = title_case(name)
        if serif12(title) > TITLE_MAX_W and serif9(title) > TITLE_MAX_W:
            problems.append(f"{name}: title too wide")
        for label, text in zip(("upright", "reversed"), det):
            if not text.isascii():
                problems.append(f"{name} {label}: non-ASCII character")
            lines = wrap(text, BODY_MAX_W, serif9)
            if len(lines) > BODY_MAX_LINES:
                problems.append(f"{name} {label}: {len(lines)} lines (max {BODY_MAX_LINES})")
            if any(l.endswith("-") for l in lines):
                problems.append(f"{name} {label}: hyphenated word")

    longest = max(len(wrap(t, BODY_MAX_W, serif9)) for d in details for t in d)
    print(f"{len(cards)} cards checked, longest details paragraph: {longest} lines")
    for p in problems:
        print("PROBLEM:", p)
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
