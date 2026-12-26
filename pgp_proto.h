// Pokemon GO Plus protocol logic, without any radio code (host-testable).
// Ported from pgpemu's pgp_handshake.c, pgp_led_handler.c, pgp_autobutton.c
// and sd_secrets.c (BSD licence, see CREDITS.md). pgp_ble.cpp moves the bytes.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "pgp_cert.h"

#define PGP_NAME_LEN 16          // device name incl. terminator
#define PGP_MAX_CONN 2           // phones served at once (NimBLE allows 3)
#define PGP_IDLE_OFF_MS 300000UL // switch off after 5 min with no phone

// one row of secrets.csv: name,icon,mac,key,blob (mac/key/blob in hex). The
// older name,mac,key,blob (pgpemu's secrets_to_csv.py) reads as icon 0.
struct PgpSecrets {
  char name[PGP_NAME_LEN];  // only shown on the board
  uint8_t icon;             // which advertised name (pgpIconName): the app's icon
  uint8_t mac[6];
  uint8_t key[PGP_KEY_LEN];
  uint8_t blob[PGP_BLOB_LEN];
};

// ---- secrets.csv ----------------------------------------------------------
enum PgpCsvKind : uint8_t {
  PGP_CSV_SKIP,  // blank, comment or header: not a device row
  PGP_CSV_ROW,   // a device row, parsed into out
  PGP_CSV_BAD,   // a device row that doesn't parse (still counts as a row)
};
// line is modified. firstLine strips a UTF-8 BOM; header is only accepted
// before the first device row. out may be null to only classify the line.
PgpCsvKind pgpCsvLine(char *line, bool firstLine, bool noRowsYet, PgpSecrets *out);
bool pgpParseHex(const char *str, uint8_t *out, size_t len);

// The names the app accepts; each shows a different device icon on the phone.
#define PGP_ICON_COUNT 3
const char *pgpIconName(uint8_t icon);  // out of range: icon 0

// ---- LED patterns from the app ---------------------------------------------
enum PgpEvent : uint8_t {
  PGP_EV_NONE = 0,
  PGP_EV_LEDS_OFF,
  PGP_EV_BAG_FULL,     // can't spin: bag full
  PGP_EV_BALLS_EMPTY,  // no balls, or the stop went out of range
  PGP_EV_BOX_FULL,     // can't catch: Pokemon storage full
  PGP_EV_MON_NEAR,     // Pokemon in range
  PGP_EV_NEW_MON_NEAR, // not yet registered Pokemon in range
  PGP_EV_STOP_NEAR,    // PokeStop in range
  PGP_EV_CAUGHT,
  PGP_EV_FLED,
  PGP_EV_BALL_UNKNOWN, // ball shook, result unclear
  PGP_EV_SPUN,         // got items from a stop
  PGP_EV_UNKNOWN,      // pattern we don't know
  // not from LEDs, raised by pgp.cpp / pgp_ble.cpp
  PGP_EV_CONNECTED,
  PGP_EV_DISCONNECTED,
  PGP_EV_AUTO_OFF,
  PGP_EV_COUNT
};

struct PgpDecision {
  PgpEvent ev;
  bool press;           // the emulator should press the button
  uint32_t patternMs;   // how long the app shows the pattern
  uint8_t shakes;       // ball shakes (catch / flee)
};

PgpDecision pgpDecodeLed(const uint8_t *buf, size_t len, bool autocatch, bool autospin);
const char *pgpEventName(PgpEvent e);

// delay in ms for a button press (rnd any random number), or -1 if the
// pattern ends before it: same 1000-2500 ms window as pgpemu
int32_t pgpPressDelay(uint32_t rnd, uint32_t patternMs);
// 2-byte button sample mask (10 samples of 50 ms, at least 200 ms pressed)
void pgpButtonPattern(uint32_t rnd1, uint32_t rnd2, uint8_t out[2]);

// ---- handshake --------------------------------------------------------------
enum : uint8_t {
  PGP_HS_START = 0,     // challenge 0 sent, waiting for the app's 20 bytes
  PGP_HS_NEXT = 1,
  PGP_HS_FINAL = 2,
  PGP_HS_RECON1 = 3,
  PGP_HS_RECON2 = 4,
  PGP_HS_RECON3 = 5,
  PGP_HS_DONE = 6,      // connected: LED patterns follow
};

struct PgpClient {
  bool used;
  uint16_t conn;
  uint8_t state;
  bool notify;
  bool hasReconnectKey;
  uint16_t certLen;  // bytes the app reads from SFIDA_TO_CENTRAL
  uint8_t cert[PGP_CHAL0_LEN];
  uint8_t state0Nonce[16];
  uint8_t challenge[16];
  uint8_t mainNonce[16];
  uint8_t outerNonce[16];
  uint8_t sessionKey[16];
  uint8_t reconnectChallenge[32];
};

// what the transport must do after a handshake step
struct PgpHsOut {
  bool notify;          // send notifyData on SFIDA_COMMANDS
  uint8_t notifyData[4];
  bool done;            // handshake just completed (state 6)
};

// the app wrote the SFIDA_COMMANDS CCCD (1 = notify on)
PgpHsOut pgpHsSubscribe(PgpClient &c, bool on, const PgpSecrets &s);
// the app wrote CENTRAL_TO_SFIDA
PgpHsOut pgpHsWrite(PgpClient &c, const uint8_t *data, size_t len);

// connection table (one entry per BLE connection)
struct PgpClients {
  PgpClient c[PGP_MAX_CONN];
  PgpClient *find(uint16_t conn);
  PgpClient *findOrAdd(uint16_t conn);
  void drop(uint16_t conn);
  void clear();
  int done() const;   // connections that finished the handshake
  int used() const;
};

// ---- idle auto-off ----------------------------------------------------------
// since: when the emulator was enabled, resumed, or last lost its last phone
bool pgpIdleExpired(uint32_t now, uint32_t since, bool connected, uint32_t timeoutMs);

// ---- LED on the header --------------------------------------------------------
#define PGP_LED_MIN 5  // %: the slider never leaves it completely dark (the switch does that)
#define PGP_LED_BITS 12

inline uint8_t pgpLedClamp(int pct) { return pct < PGP_LED_MIN ? PGP_LED_MIN : pct > 100 ? 100 : (uint8_t)pct; }
// PWM duty for a brightness in %: squared, because the eye sees the low end much brighter
inline uint32_t pgpLedDuty(uint8_t pct) {
  uint32_t p = pgpLedClamp(pct);
  return p * p * ((1u << PGP_LED_BITS) - 1) / 10000;
}
// brightness for a finger dx pixels along a slider w pixels long
inline uint8_t pgpLedAt(int dx, int w) {
  if (dx <= 0) return PGP_LED_MIN;
  if (dx >= w) return 100;
  return (uint8_t)(PGP_LED_MIN + (dx * (100 - PGP_LED_MIN) + w / 2) / w);
}
