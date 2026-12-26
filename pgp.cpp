// Pokemon GO Plus emulator service (see pgp.h).
#include "pgp.h"

#include <Arduino.h>
#include <Preferences.h>
#include <SD_MMC.h>

#include "pgp_ble.h"
#include "pin_config.h"

static const char *NS = "pgp";
static const char *SECRETS_PATH = "/secrets.csv";

static bool gOn = false;
static bool gPaused = false;
static bool gCatch = true, gSpin = true;
static uint8_t gDev = 0;
static PgpState gFail = PGP_ST_OFF;  // why it isn't running while on
static uint32_t gSince = 0;          // idle countdown start
static uint32_t gIdleMs = PGP_IDLE_OFF_MS;
static bool gAutoOffPending = false;
static bool gLed = false;  // there is an LED on GO_LED_PIN (off: the pin isn't touched)
static uint8_t gLedPct = 50, gLedSaved = 50;

static char gNames[PGP_MAX_DEVICES][PGP_NAME_LEN];
static uint8_t gIcons[PGP_MAX_DEVICES];  // icon column: which name it advertises
static int gNameCount = 0;

static void saveBool(const char *k, bool v) {
  Preferences p;
  if (p.begin(NS, false)) {
    p.putBool(k, v);
    p.end();
  }
}

// the LED follows the state: lit while running (also paused for Meet), dark if off or it couldn't start.
// In those dark states the CPU may light sleep, which stops the PWM: the pin is let go
static void ledApply() {
  static uint32_t cur = 0;  // duty now; 0 = the pin is free
  uint32_t want = gLed && pgpState() >= PGP_ST_PAUSED ? pgpLedDuty(gLedPct) : 0;
  if (want == cur) return;
  if (!cur && !ledcAttach(GO_LED_PIN, 5000, PGP_LED_BITS)) log_e("pgp: no PWM for the LED");
  if (want) {
    ledcWrite(GO_LED_PIN, want);
  } else {
    ledcDetach(GO_LED_PIN);
    pinMode(GO_LED_PIN, INPUT);
  }
  cur = want;
}

static bool sdPresent() { return SD_MMC.cardType() != CARD_NONE; }

// reads secrets.csv: device `slot` into out (may be null), names into gNames.
// returns the number of device rows.
static int readCsv(int slot, PgpSecrets *out, bool *found) {
  if (found) *found = false;
  gNameCount = 0;
  if (!sdPresent()) return 0;
  File f = SD_MMC.open(SECRETS_PATH, FILE_READ);
  if (!f) return 0;

  static char line[1200];  // a row is ~600 chars; longer lines are skipped
  int rows = 0;
  bool first = true;
  while (f.available()) {
    size_t n = 0;
    bool tooLong = false;
    int c;
    while ((c = f.read()) >= 0 && c != '\n') {
      if (n < sizeof(line) - 1) line[n++] = (char)c;
      else tooLong = true;
    }
    line[n] = '\0';
    if (tooLong) {
      rows++;  // as pgpemu: a broken row still counts
      first = false;
      continue;
    }
    PgpSecrets row;
    PgpCsvKind k = pgpCsvLine(line, first, rows == 0, &row);
    first = false;
    if (k == PGP_CSV_SKIP) continue;
    if (rows < PGP_MAX_DEVICES) {
      if (k == PGP_CSV_ROW) strlcpy(gNames[rows], row.name, PGP_NAME_LEN);
      else strlcpy(gNames[rows], "?", PGP_NAME_LEN);
      gIcons[rows] = k == PGP_CSV_ROW ? row.icon : 0;
      gNameCount = rows + 1;
    }
    if (k == PGP_CSV_ROW && rows == slot && out) {
      memcpy(out, &row, sizeof(row));
      if (found) *found = true;
    }
    memset(&row, 0, sizeof(row));
    rows++;
  }
  f.close();
  memset(line, 0, sizeof(line));
  return rows;
}

static bool startRadio() {
  if (!sdPresent()) {
    gFail = PGP_ST_NO_SD;
    return false;
  }
  PgpSecrets s;
  bool found = false;
  readCsv(gDev, &s, &found);
  if (!found) {
    gFail = PGP_ST_NO_SECRETS;
    return false;
  }
  bool ok = pgpBleStart(s, 1, gCatch, gSpin);
  memset(&s, 0, sizeof(s));
  gFail = ok ? PGP_ST_OFF : PGP_ST_FAILED;
  return ok;
}

void pgpBegin() {
  Preferences p;
  if (p.begin(NS, true)) {
    gOn = p.getBool("on", false);
    gCatch = p.getBool("catch", true);
    gSpin = p.getBool("spin", true);
    gDev = p.getUChar("dev", 0);
    gLed = p.getBool("led", false);
    gLedPct = gLedSaved = pgpLedClamp(p.getUChar("ledpct", 50));
    p.end();
  }
  if (gOn) {
    startRadio();
    gSince = millis();
  }
}

bool pgpSetEnabled(bool on) {
  if (on == gOn) return !on || pgpBleRunning() || gPaused;
  gOn = on;
  saveBool("on", on);
  gAutoOffPending = false;
  if (!on) {
    pgpBleStop();
    gPaused = false;
    gFail = PGP_ST_OFF;
    return true;
  }
  gSince = millis();
  if (gPaused) return true;
  return startRadio();
}

bool pgpEnabled() { return gOn; }

bool pgpActive() { return gOn && !gPaused && pgpBleRunning(); }

PgpState pgpState() {
  if (!gOn) return PGP_ST_OFF;
  if (gPaused) return PGP_ST_PAUSED;
  if (!pgpBleRunning()) return gFail == PGP_ST_OFF ? PGP_ST_FAILED : gFail;
  if (pgpBleConnected() > 0) return PGP_ST_CONNECTED;
  if (pgpBleLinks() > 0) return PGP_ST_HANDSHAKE;
  return PGP_ST_WAITING;
}

void pgpLoop(uint32_t now) {
  ledApply();
  if (!gOn || gPaused) return;
  bool connected = pgpBleConnected() > 0;
  if (connected) gSince = now;  // after a disconnect the countdown starts again
  if (pgpIdleExpired(now, gSince, connected, gIdleMs)) {
    log_i("pgp: no phone for %u s, switching off", (unsigned)(gIdleMs / 1000));
    pgpSetEnabled(false);
    gAutoOffPending = true;
  }
}

bool pgpTake(PgpEvent &ev, uint8_t &shakes) {
  if (gAutoOffPending) {
    gAutoOffPending = false;
    ev = PGP_EV_AUTO_OFF;
    shakes = 0;
    return true;
  }
  PgpBleEvent e;
  if (!pgpBleTake(e)) return false;
  ev = e.ev;
  shakes = e.shakes;
  return true;
}

void pgpPause() {
  if (!gOn || gPaused) return;
  gPaused = true;
  pgpBleStop();
}

void pgpResume() {
  if (!gPaused) return;
  gPaused = false;
  if (!gOn) return;
  gSince = millis();  // time on the friends page doesn't count as idle
  startRadio();
}

bool pgpAutoCatch() { return gCatch; }
bool pgpAutoSpin() { return gSpin; }

void pgpSetAutoCatch(bool on) {
  gCatch = on;
  saveBool("catch", on);
  pgpBleSetAuto(gCatch, gSpin);
}

void pgpSetAutoSpin(bool on) {
  gSpin = on;
  saveBool("spin", on);
  pgpBleSetAuto(gCatch, gSpin);
}

bool pgpLed() { return gLed; }

void pgpSetLed(bool on) {
  if (on == gLed) return;
  gLed = on;
  saveBool("led", on);
  ledApply();
}

uint8_t pgpLedLevel() { return gLedPct; }

void pgpSetLedLevel(uint8_t pct) {
  gLedPct = pgpLedClamp(pct);
  ledApply();
}

void pgpSaveLedLevel() {
  if (gLedPct == gLedSaved) return;
  Preferences p;
  if (p.begin(NS, false)) {
    p.putUChar("ledpct", gLedPct);
    p.end();
    gLedSaved = gLedPct;
  }
}

int pgpDeviceCount() {
  readCsv(-1, nullptr, nullptr);
  return gNameCount;
}

const char *pgpDeviceName(int i) { return (i >= 0 && i < gNameCount) ? gNames[i] : ""; }
const char *pgpDeviceAdvName(int i) { return pgpIconName((i >= 0 && i < gNameCount) ? gIcons[i] : 0); }

int pgpDevice() { return gDev; }

void pgpSetDevice(int i) {
  if (i < 0 || i > 255 || i == gDev) return;
  gDev = (uint8_t)i;
  Preferences p;
  if (p.begin(NS, false)) {
    p.putUChar("dev", gDev);
    p.end();
  }
  if (gOn && !gPaused) {
    pgpBleStop();
    startRadio();
    gSince = millis();
  }
}

void pgpSetIdleTimeout(uint32_t ms) { gIdleMs = ms ? ms : PGP_IDLE_OFF_MS; }

uint32_t pgpIdleLeftMs(uint32_t now) {
  if (!gOn || gPaused || pgpBleConnected() > 0) return 0;
  int32_t d = (int32_t)(now - gSince);
  uint32_t el = d < 0 ? 0 : (uint32_t)d;  // gSince may be just after now
  return el >= gIdleMs ? 0 : gIdleMs - el;
}

void pgpStatusLine(char *buf, int len) {
  static const char *const ST[] = {"off", "no SD", "no secrets", "failed", "paused",
                                   "waiting", "handshake", "connected"};
  uint8_t a[6];
  pgpBleAddr(a);
  snprintf(buf, len,
           "PGO %s dev=%d catch=%d spin=%d led=%d/%u%% links=%d done=%d adv=%d adv_err=%d idle_left=%us "
           "mac=%02x:%02x:%02x:%02x:%02x:%02x heap=%u",
           ST[pgpState()], gDev, gCatch, gSpin, gLed, gLedPct, pgpBleLinks(), pgpBleConnected(),
           pgpBleAdvertising(), pgpBleAdvError(), (unsigned)(pgpIdleLeftMs(millis()) / 1000), a[0], a[1], a[2], a[3],
           a[4], a[5], (unsigned)ESP.getFreeHeap());
}
