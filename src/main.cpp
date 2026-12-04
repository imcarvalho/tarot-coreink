// Tarot on the M5Stack CoreInk - v2
//
// Every page is one step of a single loop, walked by rolling the wheel:
// home -> card -> details -> The Heavens (moon) -> sky -> home again.
// Roll down (or press the top button) for the next page, roll up for the previous.
// Pressing the wheel goes straight back home (on home it turns the card).
// One card per day: once drawn, today's card stays until midnight (Porto time,
// saved in flash so it survives power off). The next day a new one can be drawn.
// The Heavens shows tonight's moon phase, its zodiac sign, and moonrise/moonset
// in Porto; the sky page shows void of course, retrogrades, next lunation, day
// ruler and the Sun's decan card.
// Power button (side): turns off right away. Press power again to turn on.
// After IDLE_TIMEOUT_MS with no input it turns itself off.
// On battery "off" really cuts the power; on USB the power can't be cut, so the
// chip goes into deep sleep instead and the power button wakes it.
//
// Files: ui (drawing basics), symbols (line-art symbols), clock (RTC and Porto
// date), screens_cards / screens_sky (every screen), astro.h (astronomy),
// cards.h / card_details.h / card_images.h (the deck).

#include <M5Unified.h>
#include <Preferences.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "cards.h"
#include "clock.h"
#include "screens.h"

static constexpr uint32_t IDLE_TIMEOUT_MS = 60 * 1000;
static constexpr uint8_t REVERSED_CHANCE = 77;      // out of 256, ~30%
static constexpr gpio_num_t PWR_BTN = GPIO_NUM_27;  // CoreInk power button, active low

enum class Screen { Home, Card, Details, Moon, Sky, Sleeping };
static Screen screen = Screen::Home;
static uint32_t lastInput = 0;
static uint32_t bootMs = 0;

// Today's draw, persisted in NVS flash.
static Preferences prefs;
static uint32_t drawnDay = 0;  // YYYYMMDD of the last draw (Porto date), 0 = never
static int curCard = 0;
static bool curReversed = false;

static bool drawnToday() { return drawnDay != 0 && drawnDay == todayKey(); }

// ---------------------------------------------------------------- navigation

static void show(Screen s) {
  switch (s) {
    case Screen::Home: drawHome(drawnToday()); break;
    case Screen::Card: drawCardPage(curCard, curReversed, drawnDay); break;
    case Screen::Details: drawDetailsPage(curCard, curReversed); break;
    case Screen::Moon: drawMoonPage(); break;
    case Screen::Sky: drawSkyPage(); break;
    case Screen::Sleeping: drawSleeping(); break;
  }
  screen = s;
}

// Draws today's card, or shows it again if it was already drawn today.
static void turnCard() {
  if (drawnToday()) {
    show(Screen::Card);
    return;
  }
  // The exact moment of the press shuffles the generator, like cutting the deck.
  uint32_t seed = esp_random() ^ micros();
  int idx = seed % CARD_COUNT;
  if (drawnDay && idx == curCard) {  // never the same card as the previous draw
    idx = (idx + 1 + (seed >> 8) % (CARD_COUNT - 1)) % CARD_COUNT;
  }
  curCard = idx;
  curReversed = ((esp_random() ^ (seed >> 16)) & 0xFF) < REVERSED_CHANCE;
  drawnDay = todayKey();
  prefs.putUInt("day", drawnDay);
  prefs.putUChar("card", curCard);
  prefs.putBool("rev", curReversed);
  show(Screen::Card);
}

// The pages in scroll order; the loop wraps around at both ends.
static constexpr Screen PAGES[] = {Screen::Home, Screen::Card, Screen::Details,
                                   Screen::Moon, Screen::Sky};
static constexpr int PAGE_COUNT = sizeof(PAGES) / sizeof(PAGES[0]);

// Shows the page `step` places away from the current one (+1 next, -1 previous).
// Landing on the card draws it if today's card wasn't drawn yet.
static void scroll(int step) {
  int cur = 0;
  for (int i = 0; i < PAGE_COUNT; i++) {
    if (PAGES[i] == screen) {
      cur = i;
    }
  }
  Screen next = PAGES[(cur + step + PAGE_COUNT) % PAGE_COUNT];
  if (next == Screen::Card) {
    turnCard();
  } else {
    show(next);
  }
}

// Wheel press: back home from anywhere; on home it turns the card.
static void onPress() {
  if (screen == Screen::Home) {
    scroll(+1);
  } else {
    show(Screen::Home);
  }
}

// ---------------------------------------------------------------- power

static void sleepNow() {
  show(Screen::Sleeping);
  // M5Unified arms no wake-up source on the CoreInk. On battery that's fine (the
  // power is cut and the button powers it back on in hardware), but on USB the
  // chip would deep-sleep forever. Let the power button wake it.
  while (digitalRead(PWR_BTN) == LOW) {  // don't wake on the same press
    delay(10);
  }
  rtc_gpio_pullup_en(PWR_BTN);
  rtc_gpio_pulldown_dis(PWR_BTN);
  esp_sleep_enable_ext0_wakeup(PWR_BTN, 0);
  M5.Power.powerOff();
}

// ---------------------------------------------------------------- main loop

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
  show(Screen::Home);
  lastInput = millis();
}

void loop() {
  M5.update();
  uint32_t now = millis();

  if (M5.BtnB.wasPressed()) {
    lastInput = now;
    onPress();
  }

  // Wheel down or top button: next page. Wheel up: previous page.
  if (M5.BtnC.wasPressed() || M5.BtnEXT.wasPressed()) {
    lastInput = now;
    scroll(+1);
  }

  if (M5.BtnA.wasPressed()) {
    lastInput = now;
    scroll(-1);
  }

  // Debug over USB serial: 'm' opens the moon page, 's' the sky page.
  if (Serial.available()) {
    int c = Serial.read();
    if (c == 'm') {
      lastInput = now;
      show(Screen::Moon);
    } else if (c == 's') {
      lastInput = now;
      show(Screen::Sky);
    }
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
