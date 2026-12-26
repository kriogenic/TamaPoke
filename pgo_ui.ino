// Pokemon GO Plus (pgp.h): the page to turn it on, with its state and today's counts.
// Catch, spin, the LED switch and which /secrets.csv device are set on the Wi-Fi setup page (wifisync.cpp). And what the pet does with each catch: it cheers up, sometimes
// the stop brings something and, if the screen was off, it tells you in a speech bubble when you come back.
// The accounting (points, capped items) is in Pet::pgoEvent (pet.cpp).
// (a TamaPoke.ino tab: Arduino appends it after the main file)

#define PGO_TOG_W 180
#define PGO_TOG_H 56
#define PGO_TOG_Y 84
#define PGO_LED_W 220  // the LED's brightness slider
#define PGO_LED_X (CX - PGO_LED_W / 2)
#define PGO_LED_Y 354
#define PGO_FULL_SAY_MS (10UL * 60 * 1000)  // "the bag is full": at most every 10 min

// what happened with the screen off: told when you come back
static uint16_t pgoAwayCatch = 0, pgoAwaySpin = 0;
static bool pgoAwayOff = false;
static uint32_t pgoNextFullSay = 0;
static char pgoMsg[64];     // the item notice (toast keeps the pointer)
static char pgoBubble[64];  // the speech bubble (bubbleBuf belongs to pickBubble)

void openPgo() {
  if (pet.ceremony) return;
  pgoOpen = true;
}

static void closePgo() { pgoOpen = false; }

// ---------- reactions ----------

// someone is looking: screen on and not dimmed
static bool pgoAwake() { return !screenOff && dimStage == 0; }

static void pgoSay(const char *t, uint32_t now, uint32_t ms) {
  if (!mainScreenFree() || pet.isEgg() || pet.vacant || pet.sleeping) return;
  bubbleText = t;
  bubbleUntil = now + ms;
}

// a notice from the emulator (or the console: PGO EV). Never turns the screen on (it's usually in a pocket)
static void pgoHandle(PgpEvent ev, uint8_t shakes, uint32_t now) {
  bool mira = pgoAwake(), principal = mira && mainScreenFree();
  if (ev == PGP_EV_CAUGHT || ev == PGP_EV_FLED || ev == PGP_EV_SPUN) {
    uint8_t item;
    uint8_t pts = pet.pgoEvent(ev, item);
    if (principal && !pet.isEgg() && !pet.vacant && !pet.sleeping)
      showEmote(ev == PGP_EV_CAUGHT ? EMO_HEART : ev == PGP_EV_FLED ? EMO_SWEAT : EMO_SPARK, 1500);
    if (!mira) {  // told when you come back
      if (ev == PGP_EV_CAUGHT && pgoAwayCatch < 9999) pgoAwayCatch++;
      if (ev == PGP_EV_SPUN && pgoAwaySpin < 9999) pgoAwaySpin++;
    } else if (item < ITEM_COUNT) {
      snprintf(pgoMsg, sizeof(pgoMsg), T(S_PGO_ITEM_FMT), T(ITEM_NAME[item]));
      toast(pgoMsg);
      sfxPlay(SFX_HEART);
    } else if (ev == PGP_EV_CAUGHT) {  // not on every stop: it'd never be quiet
      sfxPlay(SFX_MEDAL);
    }
    Serial.printf("go+: %s (%u) +%u pts, caught %u spun %u\n", pgpEventName(ev), shakes, pts, pet.pgoCatch, pet.pgoSpin);
  } else if (ev == PGP_EV_BAG_FULL || ev == PGP_EV_BOX_FULL || ev == PGP_EV_BALLS_EMPTY) {
    if (principal && (int32_t)(now - pgoNextFullSay) >= 0) {
      pgoNextFullSay = now + PGO_FULL_SAY_MS;
      pgoSay(T(ev == PGP_EV_BAG_FULL ? S_SAY_PGO_BAG : ev == PGP_EV_BOX_FULL ? S_SAY_PGO_BOX : S_SAY_PGO_BALLS), now, 4000);
    }
  } else if (ev == PGP_EV_CONNECTED) {
    if (principal) {
      pgoSay(T(S_SAY_PGO_HI), now, 4000);
      if (!pet.isEgg() && !pet.vacant && !pet.sleeping) showEmote(EMO_EXCLAIM, 1500);
    }
  } else if (ev == PGP_EV_AUTO_OFF) {
    if (!screenOff) toast(T(S_PGO_AUTO_OFF));
    else pgoAwayOff = true;
  }
}

// console (PGO EV): as if it came from the phone
void pgoInject(uint8_t ev) {
  if (ev < PGP_EV_COUNT) pgoHandle((PgpEvent)ev, ev == PGP_EV_CAUGHT ? 3 : 0, millis());
}

// loop(): what arrives from the emulator, and what happened while nobody was looking
void pgoTick(uint32_t now) {
  // turned on or off (page, console or auto-off): the caught/spun/fled counts start again
  static int8_t lastOn = -1;
  bool on = pgpEnabled();
  if (lastOn >= 0 && on != (bool)lastOn) pet.pgoResetCounts();
  lastOn = on;
  PgpEvent ev;
  uint8_t shakes;
  while (pgpTake(ev, shakes)) pgoHandle(ev, shakes, now);
  // back again: what it did meanwhile
  if (pgoAwayOff && !screenOff) {
    pgoAwayOff = false;
    toast(T(S_PGO_AUTO_OFF));
  }
  if ((pgoAwayCatch || pgoAwaySpin) && pgoAwake() && !bubbleUntil && mainScreenFree() && !pet.sleeping &&
      !pet.isEgg() && !pet.vacant) {
    snprintf(pgoBubble, sizeof(pgoBubble), T(S_SAY_PGO_AWAY_FMT), pgoAwayCatch, pgoAwaySpin);
    pgoAwayCatch = pgoAwaySpin = 0;
    pgoSay(pgoBubble, now, 6000);
    showEmote(EMO_HEART, 2000);
  }
}

// in the top status row (render.ino drawStatusRow) while it's on: the ball with a dot on its
// corner (green = phone connected, yellow = waiting or pairing, red = failed)
#define PGO_STATUS_W 20
int pgoStatusW() { return pgpEnabled() ? PGO_STATUS_W : 0; }

void drawPgoStatus(int x, int y) {
  drawMap(SPR_ICON_PGO, 16, x, y, 1, false);
  PgpState st = pgpState();
  uint16_t c = st == PGP_ST_CONNECTED ? UI_BAR_OK : st >= PGP_ST_WAITING ? UI_BAR_WARN : UI_BAR_BAD;
  gfx->fillCircle(x + 15, y + 13, 4, c);
  gfx->drawCircle(x + 15, y + 13, 4, UI_INK);
}

// ---------- the page ----------

static uint16_t pgoStateColor(PgpState st) {
  if (st == PGP_ST_CONNECTED) return UI_BAR_OK;
  if (st == PGP_ST_WAITING || st == PGP_ST_HANDSHAKE || st == PGP_ST_PAUSED) return UI_BAR_WARN;
  if (st == PGP_ST_OFF) return UI_TRACK;
  return UI_BAR_BAD;
}

void renderPgo() {
  uint32_t now = millis();
  bool on = pgpEnabled();
  PgpState st = pgpState();
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_HUB_PGO), 3), 50);
  printT(T(S_HUB_PGO));

  // the switch
  int tx = CX - PGO_TOG_W / 2;
  gfx->fillRoundRect(tx, PGO_TOG_Y, PGO_TOG_W, PGO_TOG_H, PGO_TOG_H / 2, on ? UI_BAR_OK : UI_TRACK);
  gfx->drawRoundRect(tx, PGO_TOG_Y, PGO_TOG_W, PGO_TOG_H, PGO_TOG_H / 2, UI_INK);
  int kx = on ? tx + PGO_TOG_W - PGO_TOG_H / 2 : tx + PGO_TOG_H / 2;  // the knob, on the matching side
  gfx->fillCircle(kx, PGO_TOG_Y + PGO_TOG_H / 2, PGO_TOG_H / 2 - 6, UI_WHITE);
  gfx->drawCircle(kx, PGO_TOG_Y + PGO_TOG_H / 2, PGO_TOG_H / 2 - 6, UI_INK);
  const char *lbl = T(on ? S_PGO_ON : S_PGO_OFF);
  gfx->setTextColor(on ? UI_WHITE : UI_HINT);
  setSize(3);
  setCur((on ? tx + 22 : tx + PGO_TOG_W - 22 - textW(lbl, 3)), PGO_TOG_Y + 17);
  printT(lbl);

  // its state
  const char *s = T((StrId)(S_PGO_ST_OFF + (int)st));
  setSize(2);
  int sw = textW(s, 2), sx = CX - (sw + 20) / 2;
  gfx->fillCircle(sx + 6, 159, 6, pgoStateColor(st));
  gfx->setTextColor(UI_INK);
  setCur(sx + 20, 152);
  printT(s);

  // today's counts
  char l[48];
  pet.pgoRollDay();
  gfx->setTextColor(C565(0x3c, 0x8a, 0x4c));
  snprintf(l, sizeof(l), T(S_PGO_TODAY_FMT), pet.pgoCatch, pet.pgoSpin, pet.pgoFled);
  setCur(centerX(l, 2), 222);
  printT(l);
  snprintf(l, sizeof(l), T(S_PGO_PTS_FMT), pet.pgoPts, pet.pgoItems, PGO_ITEMS_MAX);
  setCur(centerX(l, 2), 246);
  printT(l);

  // with no phone it turns itself off; and while on it uses more battery (the CPU doesn't sleep)
  gfx->setTextColor(UI_HINT);
  uint32_t left = pgpIdleLeftMs(now);
  if (on && left) {
    uint32_t sec = (left + 999) / 1000;
    snprintf(l, sizeof(l), T(S_PGO_IDLE_FMT), (unsigned)(sec / 60), (unsigned)(sec % 60));
    setCur(centerX(l, 2), 290);
    printT(l);
  } else if (on) {
    setCur(centerX(T(S_PGO_BATTERY), 2), 290);
    printT(T(S_PGO_BATTERY));
  }

  // the LED on the header (if it's switched on in the Wi-Fi setup page)
  if (pgpLed()) {
    uint8_t pct = pgpLedLevel();
    int kn = PGO_LED_X + (pct - PGP_LED_MIN) * PGO_LED_W / (100 - PGP_LED_MIN);
    gfx->setTextColor(UI_INK);
    snprintf(l, sizeof(l), "LED %u%%", pct);
    setCur(centerX(l, 2), 318);
    printT(l);
    gfx->fillRoundRect(PGO_LED_X - 6, PGO_LED_Y - 6, PGO_LED_W + 12, 12, 6, UI_TRACK);
    gfx->fillRoundRect(PGO_LED_X - 6, PGO_LED_Y - 6, kn - PGO_LED_X + 12, 12, 6, UI_BAR_OK);
    gfx->drawRoundRect(PGO_LED_X - 6, PGO_LED_Y - 6, PGO_LED_W + 12, 12, 6, UI_INK);
    gfx->fillCircle(kn, PGO_LED_Y, 14, UI_WHITE);
    gfx->drawCircle(kn, PGO_LED_Y, 14, UI_INK);
    gfx->setTextColor(UI_HINT);
  }
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 392);
  printT(T(S_SWIPE_R_BACK));
  drawToast();
  gfx->flush();
}

// a finger landing here moves the slider (touch.ino): that gesture is no longer a tap or a swipe
bool pgoOnSlider(int16_t x, int16_t y) {
  return pgoOpen && pgpLed() && !wifiPortalActive() && !shopOpen && !farmOpen && !chOpen && !gymsOpen && !funOpen &&
         !linkOpen && abs(y - PGO_LED_Y) <= 24 && x >= PGO_LED_X - 30 && x <= PGO_LED_X + PGO_LED_W + 30;
}

void pgoSlide(int16_t x) {
  uint8_t pct = pgpLedAt(x - PGO_LED_X, PGO_LED_W);
  if (pct != pgpLedLevel()) pgpSetLedLevel(pct);  // the LED changes right away; it's saved on lifting
}

void pgoTap(int16_t x, int16_t y) {
  if (y >= PGO_TOG_Y && y < PGO_TOG_Y + PGO_TOG_H + 20 && x >= CX - PGO_TOG_W / 2 - 10 && x < CX + PGO_TOG_W / 2 + 10) {
    bool on = !pgpEnabled();
    sfxPlay(on ? SFX_TAP : SFX_DENY);
    pgpSetEnabled(on);  // if it doesn't start, the state says why (no SD, no secrets.csv...)
  }
}

void pgoSwipe(int dir) {
  if (dir > 0) closePgo();  // to the right: back to activities
}
