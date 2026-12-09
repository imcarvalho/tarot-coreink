# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Firmware for the M5Stack CoreInk (ESP32, 200x200 1-bit e-ink): a one-card-a-day tarot deck plus a moon page and an astrological almanac page, all computed on-device for Porto. PlatformIO + Arduino + M5Unified.

## Commands

```sh
pio run                     # build
pio run -t upload           # build and flash (device on USB)
pio device monitor          # serial log, 115200; send 'm' / 's' to jump to the moon / sky page

python3 tools/check_layout.py          # every card's text fits on screen (needs one `pio run` first: reads fonts from .pio/)
python3 tools/test_astro.py 2026 2030  # compare src/astro.h with PyEphem (pip install ephem)
python3 tools/convert_cards.py [dir]   # regenerate src/card_images.h from art/rws (pip install pillow)
```

There is no unit-test framework or linter. The two checks above are the tests: run `check_layout.py` after editing card texts or the card/details page layout, and `test_astro.py` after touching `src/astro.h`.

## Architecture

- **`src/main.cpp` owns all state and navigation.** A `Screen` enum, `show(Screen)` to draw one, and a `PAGES[]` array that the wheel walks in a loop (card -> details -> moon -> sky). Boot calls `turnCard()`, which draws today's card or reshows it. Screen functions in `screens_*.cpp` are stateless: they take what they need as arguments and draw one full frame between `beginFrame()` / `endFrame()` (`src/ui.h`).
- **One draw per day**, persisted in NVS (`Preferences`, namespace `tarot`: keys `day` as YYYYMMDD, `card`, `rev`). "Today" is the Porto local date from `clock.cpp`; the RTC holds UTC and is seeded from `BUILD_EPOCH` (injected by `platformio.ini` at build time) if it was never set.
- **`src/astro.h` is header-only, plain C++17 with no Arduino dependencies** (only `<cmath>`, `<cstdint>`). This is required: `tools/astro_dump.cpp` includes it and compiles it on the host for `test_astro.py`. Keep it that way. Porto coordinates and the Lisbon time-zone rule live there.
- **The deck has three parallel tables indexed by card number** (`DECK` in `cards.h`, `DETAILS` in `card_details.h`, `CARD_IMAGES` in `card_images.h`), guarded by `static_assert`s in `screens_cards.cpp`. `card_images.h` is generated; never edit it by hand. Minor Arcana indices are computed arithmetically in `astro::decanOf` (suit bases 22/36/50/64), so the deck order matters.
- **Text layout is mirrored in Python.** `wrapLines()` in `src/ui.cpp` and the layout constants in `src/screens_cards.cpp` have copies in `tools/check_layout.py`; change both together. Font0 is 6 px per character at size 1, and the inner border leaves about 186 px of usable width.
- **Power:** on battery `M5.Power.powerOff()` really cuts power; on USB it falls back to deep sleep, so `sleepNow()` arms ext0 wake-up on the power button (GPIO 27). Idle timeout is 60 s.
- `symbols.cpp` holds line-art symbols; most of it (the Major Arcana symbol page, `drawWheel`) is currently unused but kept on purpose.

## Conventions

- C/C++: every `if` / `else` gets braces, even one-liners.
- Comments and UI text are in English; on-screen text is uppercase Font0 or FreeSerif.
- Keep `README.md` (controls table, file list) in step with behaviour changes.
