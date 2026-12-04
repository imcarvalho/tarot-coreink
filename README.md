# Tarot CoreInk

A one-card-a-day tarot deck for the [M5Stack CoreInk](https://docs.m5stack.com/en/core/coreink) e-ink device.

Press a button to turn a card: the card image appears on the left, with its name and meaning on the right. Press again for a details page with a short reading. Cards can come up reversed (the image is shown upside down, with the reversed meaning). You get one draw per day: until midnight, the device keeps showing today's card.

![All 78 cards as they look on the e-ink display](art/preview/_all.png)

## Controls

| Button | Action |
| --- | --- |
| Top button or pressing the wheel | Home -> card -> details -> home (the first press of the day draws the card) |
| Rolling the wheel up or down | On a card: switch between the card and its details. On the home screen: open The Heavens (press to go back) |
| Power button (side) | Turn off. Press again to turn on |

After 60 seconds without input it turns itself off. On battery the power is really cut; on USB the chip goes into deep sleep and the power button wakes it.

## The Heavens

Roll the wheel on the home screen to see tonight's moon: a drawing of its current phase, the date and how much of it is lit, the phase name, the zodiac sign the Moon is in (tropical), and moonrise and moonset times in Porto.

The calculations live in `src/astro.h` (Paul Schlyter's method for the Sun and Moon). `tools/test_astro.py` compiles them on your computer and compares them with [PyEphem](https://rhodesmill.org/pyephem/) day by day; for 2026-2030 the Moon's position is within 0.1 degrees and rise/set times within 1 minute.

```sh
pip install ephem
python3 tools/test_astro.py 2026 2030
```

To use another place, change `PORTO_LAT` / `PORTO_LON` in `src/astro.h` (and `lisbonOffset()` if it is in another time zone).

## How the daily draw works

- The draw (card, orientation and date) is saved in flash, so it survives power off.
- The date comes from the CoreInk's RTC, which keeps running while the device is off. The RTC holds UTC and the firmware converts it to Porto time, including summer time, so the day rolls over at local midnight. If the clock was never set or lost power, it is set from the time the firmware was built (`BUILD_EPOCH` in `platformio.ini`).
- If the battery ever runs completely flat, re-upload the firmware to set the clock again.

## Building

Requires [PlatformIO](https://platformio.org/) (the VS Code extension works).

```sh
pio run -t upload      # build and flash
pio device monitor     # serial log (shows the RTC date on boot)
```

## Card images

The images are the 1909 Rider-Waite-Smith deck by Pamela Colman Smith (public domain), from [Wikimedia Commons](https://commons.wikimedia.org/wiki/Category:Rider-Waite_tarot_deck_(Roses_%26_Lilies)). The originals are in `art/rws/`, named in deck order (`00_Fool.jpg` to `77_Pentacles_14.jpg`).

`tools/convert_cards.py` turns them into 104x180 1-bit bitmaps (Atkinson dithering) in `src/card_images.h`, and writes previews to `art/preview/`:

```sh
pip install pillow
python3 tools/convert_cards.py            # default: art/rws
python3 tools/convert_cards.py my/deck    # use your own art
```

To use your own deck, put one image per card in a folder, named so they sort in the same order as `DECK` in `src/cards.h`. The firmware refuses to build if the image count does not match the card count.

## Files

- `src/main.cpp` - screens, daily draw logic, power handling
- `src/cards.h` - the 78 cards: numeral, name, upright and reversed meanings
- `src/card_details.h` - the longer upright and reversed readings for the details page
- `src/card_images.h` - generated bitmaps (do not edit by hand)
- `src/astro.h` - dates, Porto time and the Moon (phase, sign, rise and set)
- `tools/convert_cards.py` - image converter
- `tools/test_astro.py`, `tools/astro_dump.cpp` - checks `src/astro.h` against PyEphem
- `tools/check_layout.py` - checks that every card's text fits on screen (run it after editing the texts; needs one `pio run` first for the fonts)
