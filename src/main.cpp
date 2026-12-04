// Tarot on the M5Stack CoreInk - v2
//
// Top button or pressing the wheel: home -> card -> details -> home.
// Rolling the wheel (up/down) on a card switches between the card and its details.
// One card per day: once drawn, today's card stays until midnight (Porto time,
// saved in flash so it survives power off). The next day a new one can be drawn.
// Rolling the wheel on the home screen opens The Heavens: tonight's moon phase,
// its zodiac sign, and moonrise/moonset in Porto. Roll again for the sky page
// (void of course, retrogrades, next lunation, day ruler, the Sun's decan card).
// Press to go back home.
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

// Press (top button or wheel): home -> card -> details -> home; moon/sky -> home.
static void onPress() {
  switch (screen) {
    case Screen::Card: show(Screen::Details); break;
    case Screen::Details:
    case Screen::Moon:
    case Screen::Sky: show(Screen::Home); break;
    default: turnCard(); break;
  }
}

// Roll (wheel up or down): card <-> details, home -> moon, moon <-> sky.
static void onRoll() {
  switch (screen) {
    case Screen::Card: show(Screen::Details); break;
    case Screen::Details: show(Screen::Card); break;
    case Screen::Home: show(Screen::Moon); break;
    case Screen::Moon: show(Screen::Sky); break;
    case Screen::Sky: show(Screen::Moon); break;
    default: break;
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

  if (M5.BtnEXT.wasPressed() || M5.BtnB.wasPressed()) {
    lastInput = now;
    onPress();
  }

  if (M5.BtnA.wasPressed() || M5.BtnC.wasPressed()) {
    lastInput = now;
    onRoll();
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
