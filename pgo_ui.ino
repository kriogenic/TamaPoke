// Pokemon GO Plus (pgp.h): the page to turn it on, have it catch and spin by itself and pick which
// /secrets.csv device it uses, with today's counts. And what the pet does with each catch: it cheers up, sometimes
// the stop brings something and, if the screen was off, it tells you in a speech bubble when you come back.
// The accounting (capped points, items) is in Pet::pgoEvent (pet.cpp).
// (a TamaPoke.ino tab: Arduino appends it after the main file)

#define PGO_TOG_W 180
#define PGO_TOG_H 56
#define PGO_TOG_Y 84
#define PGO_PILL_Y 186
#define PGO_PILL_H 44
#define PGO_PILL_W 155
#define PGO_PILL_XL 73
#define PGO_PILL_XR 238
#define PGO_DEV_Y 246
#define PGO_FULL_SAY_MS (10UL * 60 * 1000)  // "the bag is full": at most every 10 min

static int8_t pgoDevN = 0;  // rows in secrets.csv (read on opening: the SD card is slow)

// what happened with the screen off: told when you come back
static uint16_t pgoAwayCatch = 0, pgoAwaySpin = 0;
static bool pgoAwayOff = false;
static uint32_t pgoNextFullSay = 0;
static char pgoMsg[64];     // the item notice (toast keeps the pointer)
static char pgoBubble[64];  // the speech bubble (bubbleBuf belongs to pickBubble)

void openPgo() {
  if (pet.ceremony) return;
  pgoOpen = true;
  pgoDevN = (int8_t)pgpDeviceCount();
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
    } else if (pts) {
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

static void pgoPill(int x, bool on, const char *t) {
  gfx->fillRoundRect(x, PGO_PILL_Y, PGO_PILL_W, PGO_PILL_H, 18, on ? C565(0xb8, 0xf0, 0xb8) : UI_TRACK);
  gfx->drawRoundRect(x, PGO_PILL_Y, PGO_PILL_W, PGO_PILL_H, 18, UI_INK);
  gfx->setTextColor(on ? UI_INK : UI_HINT);
  setSize(2);
  setCur(x + (PGO_PILL_W - textW(t, 2)) / 2, PGO_PILL_Y + 14);
  printT(t);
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

  pgoPill(PGO_PILL_XL, pgpAutoCatch(), T(S_PGO_CATCH));
  pgoPill(PGO_PILL_XR, pgpAutoSpin(), T(S_PGO_SPIN));

  // the device (from secrets.csv): tapping moves to the next one
  char l[48];
  if (pgoDevN > 0) {
    snprintf(l, sizeof(l), T(S_PGO_DEVICE_FMT), pgpDeviceName(pgpDevice() < pgoDevN ? pgpDevice() : 0));
    gfx->setTextColor(UI_INK);
    setCur(centerX(l, 2), PGO_DEV_Y);
    printT(l);
    if (pgoDevN > 1) {
      setCur(80, PGO_DEV_Y);
      printT("<");
      setCur(374, PGO_DEV_Y);
      printT(">");
    }
  }

  // today's counts
  pet.pgoRollDay();
  gfx->setTextColor(C565(0x3c, 0x8a, 0x4c));
  snprintf(l, sizeof(l), T(S_PGO_TODAY_FMT), pet.pgoCatch, pet.pgoSpin, pet.pgoFled);
  setCur(centerX(l, 2), 288);
  printT(l);
  snprintf(l, sizeof(l), T(S_PGO_PTS_FMT), pet.pgoPts, PGO_PTS_MAX, pet.pgoItems, PGO_ITEMS_MAX);
  setCur(centerX(l, 2), 312);
  printT(l);

  // with no phone it turns itself off; and while on it uses more battery (the CPU doesn't sleep)
  gfx->setTextColor(UI_HINT);
  uint32_t left = pgpIdleLeftMs(now);
  if (on && left) {
    uint32_t sec = (left + 999) / 1000;
    snprintf(l, sizeof(l), T(S_PGO_IDLE_FMT), (unsigned)(sec / 60), (unsigned)(sec % 60));
    setCur(centerX(l, 2), 346);
    printT(l);
  } else if (on) {
    setCur(centerX(T(S_PGO_BATTERY), 2), 346);
    printT(T(S_PGO_BATTERY));
  }
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 392);
  printT(T(S_SWIPE_R_BACK));
  drawToast();
  gfx->flush();
}

void pgoTap(int16_t x, int16_t y) {
  if (y >= PGO_TOG_Y && y < PGO_TOG_Y + PGO_TOG_H + 20 && x >= CX - PGO_TOG_W / 2 - 10 && x < CX + PGO_TOG_W / 2 + 10) {
    bool on = !pgpEnabled();
    sfxPlay(on ? SFX_TAP : SFX_DENY);
    pgpSetEnabled(on);  // if it doesn't start, the state says why (no SD, no secrets.csv...)
    pgoDevN = (int8_t)pgpDeviceCount();  // the card may have changed
    return;
  }
  if (y >= PGO_PILL_Y && y < PGO_PILL_Y + PGO_PILL_H) {
    if (x >= PGO_PILL_XL && x < PGO_PILL_XL + PGO_PILL_W) {
      sfxPlay(SFX_TAP);
      pgpSetAutoCatch(!pgpAutoCatch());
    } else if (x >= PGO_PILL_XR && x < PGO_PILL_XR + PGO_PILL_W) {
      sfxPlay(SFX_TAP);
      pgpSetAutoSpin(!pgpAutoSpin());
    }
    return;
  }
  if (y >= PGO_DEV_Y - 14 && y < PGO_DEV_Y + 30 && pgoDevN > 1) {
    sfxPlay(SFX_TAP);
    pgpSetDevice((pgpDevice() + 1) % pgoDevN);  // with the emulator on, it re-advertises as the other one
  }
}

void pgoSwipe(int dir) {
  if (dir > 0) closePgo();  // to the right: back to activities
}
