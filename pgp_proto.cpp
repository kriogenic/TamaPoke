// Pokemon GO Plus protocol logic (see pgp_proto.h). Ported from pgpemu.
#include "pgp_proto.h"

#include <ctype.h>
#include <string.h>
#include <strings.h>

// ---- secrets.csv ----------------------------------------------------------
static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// exactly len bytes, ignoring separators and 0x prefixes
bool pgpParseHex(const char *str, uint8_t *out, size_t len) {
  size_t count = 0;
  int high = -1;
  for (const char *p = str; *p; p++) {
    if (*p == '0' && (p[1] == 'x' || p[1] == 'X') && high < 0) {
      p++;
      continue;
    }
    if (*p == ':' || *p == '-' || *p == ' ' || *p == '\t' || *p == '"') continue;
    int v = hexVal(*p);
    if (v < 0) return false;
    if (high < 0) {
      high = v;
    } else {
      if (count >= len) return false;
      out[count++] = (uint8_t)((high << 4) | v);
      high = -1;
    }
  }
  return high < 0 && count == len;
}

static char *trim(char *s) {
  while (isspace((unsigned char)*s)) s++;
  char *end = s + strlen(s);
  while (end > s && isspace((unsigned char)end[-1])) *--end = '\0';
  return s;
}

PgpCsvKind pgpCsvLine(char *line, bool firstLine, bool noRowsYet, PgpSecrets *out) {
  char *s = line;
  if (firstLine && (uint8_t)s[0] == 0xEF && (uint8_t)s[1] == 0xBB && (uint8_t)s[2] == 0xBF) s += 3;
  s = trim(s);
  if (*s == '\0' || *s == '#') return PGP_CSV_SKIP;
  if (noRowsYet && strncasecmp(s, "name", 4) == 0 && (s[4] == ',' || isspace((unsigned char)s[4])))
    return PGP_CSV_SKIP;

  // name,icon,mac,key,blob or, without the icon, name,mac,key,blob
  int commas = 0;
  for (const char *c = s; *c; c++) commas += (*c == ',');
  if (commas != 3 && commas != 4) return PGP_CSV_BAD;
  const int nf = commas + 1;
  char *f[5];
  char *p = s;
  for (int i = 0; i < nf; i++) {
    f[i] = p;
    if (i < nf - 1) {
      char *comma = strchr(p, ',');
      *comma = '\0';
      p = comma + 1;
    }
    f[i] = trim(f[i]);
  }
  uint8_t icon = 0;
  if (nf == 5) {
    const char *ic = f[1];
    if (!isdigit((unsigned char)ic[0]) || ic[1] != '\0' || ic[0] - '0' >= PGP_ICON_COUNT) return PGP_CSV_BAD;
    icon = (uint8_t)(ic[0] - '0');
  }
  char **hexf = &f[nf - 3];  // mac, key, blob

  char *n = f[0];
  size_t nlen = strlen(n);
  if (nlen >= 2 && n[0] == '"' && n[nlen - 1] == '"') {
    n[nlen - 1] = '\0';
    n++;
    nlen -= 2;
  }
  if (nlen == 0 || nlen >= PGP_NAME_LEN) return PGP_CSV_BAD;

  PgpSecrets tmp;
  memset(&tmp, 0, sizeof(tmp));
  memcpy(tmp.name, n, nlen);
  tmp.icon = icon;
  if (!pgpParseHex(hexf[0], tmp.mac, 6) || !pgpParseHex(hexf[1], tmp.key, PGP_KEY_LEN) ||
      !pgpParseHex(hexf[2], tmp.blob, PGP_BLOB_LEN)) {
    memset(&tmp, 0, sizeof(tmp));
    return PGP_CSV_BAD;
  }
  if (out) memcpy(out, &tmp, sizeof(tmp));
  memset(&tmp, 0, sizeof(tmp));
  return PGP_CSV_ROW;
}

// Names the app accepts for an accessory; the index is the icon column of
// secrets.csv. Each fits the 31-byte advert next to the flags and service data.
static const char *const ICON_NAMES[PGP_ICON_COUNT] = {
    "Pokemon GO Plus",  // 0
    "EbisuEbisu test",  // 1
    "Pokemon PBP",      // 2: GO Plus +
};

const char *pgpIconName(uint8_t icon) { return ICON_NAMES[icon < PGP_ICON_COUNT ? icon : 0]; }

// ---- LED patterns -----------------------------------------------------------
PgpDecision pgpDecodeLed(const uint8_t *buf, size_t len, bool autocatch, bool autospin) {
  PgpDecision d = {PGP_EV_NONE, false, 0, 0};
  if (!buf || len < 4) return d;

  int n = buf[3] & 0x1f;
  if ((size_t)(4 + 3 * n) > len) n = (int)((len - 4) / 3);

  int dur = 0, shakes = 0;
  int red = 0, green = 0, blue = 0, yellow = 0, white = 0, off = 0, notoff = 0;
  for (int i = 0; i < n; i++) {
    const uint8_t *pat = &buf[4 + 3 * i];
    uint8_t r = pat[1] & 0xf, g = (pat[1] >> 4) & 0xf, b = pat[2] & 0xf;
    dur += pat[0];
    if (!r && !g && !b) {
      off++;
      continue;
    }
    notoff++;
    // blinking white at the start is the ball shaking (up to 3 x 3 entries)
    if (i <= 9 && r && g && b) shakes++;
    if (r && !g && !b) red++;
    else if (!r && g && !b) green++;
    else if (!r && !g && b) blue++;
    else if (r && g && !b) yellow++;
    else if (r && g && b) white++;
  }
  d.patternMs = (uint32_t)dur * 50;
  d.shakes = (uint8_t)(shakes > 255 ? 255 : shakes);

  if (off && !notoff) {
    d.ev = PGP_EV_LEDS_OFF;
  } else if (white && white == notoff) {
    d.ev = PGP_EV_BAG_FULL;
  } else if (red && off && red == notoff) {
    d.ev = PGP_EV_BALLS_EMPTY;
  } else if (red && !off && red == notoff) {
    d.ev = PGP_EV_BOX_FULL;
  } else if (green && green == notoff) {
    d.ev = PGP_EV_MON_NEAR;
    d.press = autocatch;
  } else if (yellow && yellow == notoff) {
    d.ev = PGP_EV_NEW_MON_NEAR;
    d.press = true;  // as pgpemu: new species are always caught
  } else if (blue && blue == notoff) {
    d.ev = PGP_EV_STOP_NEAR;
    d.press = autospin;
  } else if (shakes) {
    if (blue && green) d.ev = PGP_EV_CAUGHT;
    else if (red) d.ev = PGP_EV_FLED;
    else d.ev = PGP_EV_BALL_UNKNOWN;
  } else if (red && green && blue && !off) {
    d.ev = PGP_EV_SPUN;
  } else {
    d.ev = PGP_EV_UNKNOWN;
    d.press = autocatch || autospin;
  }
  // shakes only mean something for a ball throw (bag full is all white too)
  if (d.ev != PGP_EV_CAUGHT && d.ev != PGP_EV_FLED && d.ev != PGP_EV_BALL_UNKNOWN) d.shakes = 0;
  return d;
}

const char *pgpEventName(PgpEvent e) {
  static const char *const N[PGP_EV_COUNT] = {
      "none", "leds_off", "bag_full", "balls_empty", "box_full", "mon_near", "new_mon_near",
      "stop_near", "caught", "fled", "ball_unknown", "spun", "unknown", "connected",
      "disconnected", "auto_off"};
  return e < PGP_EV_COUNT ? N[e] : "?";
}

int32_t pgpPressDelay(uint32_t rnd, uint32_t patternMs) {
  int32_t delay = 1000 + (int32_t)(rnd % 1501);
  return (uint32_t)delay < patternMs ? delay : -1;
}

void pgpButtonPattern(uint32_t rnd1, uint32_t rnd2, uint8_t out[2]) {
  int start = (int)(rnd1 % 6);                     // sample 0-5
  int last = start + 4 + (int)(rnd2 % (10 - start - 4));
  uint16_t pat = 0;
  for (int i = 0; i < 10; i++) {
    pat <<= 1;
    if (i >= start && i <= last) pat |= 1;
  }
  pat &= 0x03ff;
  out[0] = (pat >> 8) & 0x03;
  out[1] = pat & 0xff;
}

// ---- handshake --------------------------------------------------------------
static void setCert(PgpClient &c, const uint8_t *data, uint16_t len) {
  memcpy(c.cert, data, len);
  c.certLen = len;
}

PgpHsOut pgpHsSubscribe(PgpClient &c, bool on, const PgpSecrets &s) {
  PgpHsOut o;
  memset(&o, 0, sizeof(o));
  c.notify = on;
  if (!on) return o;

  if (c.hasReconnectKey) {
    o.notifyData[0] = 3;
    memset(c.cert, 0, 36);
    c.cert[0] = 3;
    memcpy(c.cert + 4, c.reconnectChallenge, 32);
    c.certLen = 36;
    c.state = PGP_HS_RECON1;
  } else {
    pgpRandomFill(c.challenge, 16);
    pgpRandomFill(c.mainNonce, 16);
    pgpRandomFill(c.sessionKey, 16);
    pgpRandomFill(c.outerNonce, 16);
    pgpGenChal0(s.mac, s.key, s.blob, c.challenge, c.mainNonce, c.sessionKey, c.outerNonce,
                (PgpChallengeData *)c.cert);
    c.certLen = PGP_CHAL0_LEN;
    c.state = PGP_HS_START;
  }
  o.notify = true;
  return o;
}

PgpHsOut pgpHsWrite(PgpClient &c, const uint8_t *data, size_t len) {
  PgpHsOut o;
  memset(&o, 0, sizeof(o));
  // pgpemu reads 52 bytes whatever the app sent; pad short writes with zeros
  uint8_t in[PGP_NEXT_LEN];
  memset(in, 0, sizeof(in));
  if (data && len) memcpy(in, data, len < sizeof(in) ? len : sizeof(in));
  switch (c.state) {
    case PGP_HS_START: {
      if (len != 20) break;
      pgpRandomFill(c.state0Nonce, 16);
      uint8_t tmp[PGP_NEXT_LEN];
      memset(tmp, 0, sizeof(tmp));
      pgpGenNextChal(nullptr, c.sessionKey, c.state0Nonce, (PgpNextChallenge *)tmp);
      tmp[0] = 0x01;
      setCert(c, tmp, PGP_NEXT_LEN);
      o.notify = true;
      o.notifyData[0] = 0x01;
      c.state = PGP_HS_NEXT;
      break;
    }
    case PGP_HS_NEXT:
    case PGP_HS_FINAL: {
      uint8_t tmp[20];
      memset(tmp, 0, sizeof(tmp));
      pgpDecryptNext(in, c.sessionKey, tmp + 4);
      if (c.state == PGP_HS_NEXT) {
        tmp[0] = 0x02;
        setCert(c, tmp, 20);
        o.notify = true;
        o.notifyData[0] = 0x02;
        c.state = PGP_HS_FINAL;
      } else {
        c.hasReconnectKey = true;
        pgpRandomFill(c.reconnectChallenge, 32);
        o.notify = true;
        o.notifyData[0] = 0x04;
        o.notifyData[2] = 0x23;
        o.done = true;
        c.state = PGP_HS_DONE;
      }
      break;
    }
    case PGP_HS_RECON1:
      if (len != 20) break;
      o.notify = true;
      o.notifyData[0] = 0x04;
      o.notifyData[2] = 0x01;
      c.state = PGP_HS_RECON2;
      break;
    case PGP_HS_RECON2:
      memset(c.cert, 0, 20);
      pgpReconnectResponse(c.sessionKey, in + 4, c.cert + 4);
      c.cert[0] = 5;
      c.certLen = 20;
      o.notify = true;
      o.notifyData[0] = 0x05;
      c.state = PGP_HS_RECON3;
      break;
    case PGP_HS_RECON3:
      if (len != 5) break;
      o.notify = true;
      o.notifyData[0] = 0x04;
      o.notifyData[2] = 0x02;
      o.done = true;
      c.state = PGP_HS_DONE;
      break;
    default:
      break;
  }
  return o;
}

PgpClient *PgpClients::find(uint16_t conn) {
  for (auto &x : c)
    if (x.used && x.conn == conn) return &x;
  return nullptr;
}

PgpClient *PgpClients::findOrAdd(uint16_t conn) {
  PgpClient *f = find(conn);
  if (f) return f;
  for (auto &x : c) {
    if (!x.used) {
      memset(&x, 0, sizeof(x));
      x.used = true;
      x.conn = conn;
      return &x;
    }
  }
  return nullptr;
}

void PgpClients::drop(uint16_t conn) {
  // as pgpemu: the state (and reconnect key) goes, a reconnect does the full handshake
  PgpClient *f = find(conn);
  if (f) memset(f, 0, sizeof(*f));
}

void PgpClients::clear() { memset(c, 0, sizeof(c)); }

int PgpClients::done() const {
  int n = 0;
  for (auto &x : c)
    if (x.used && x.state == PGP_HS_DONE) n++;
  return n;
}

int PgpClients::used() const {
  int n = 0;
  for (auto &x : c)
    if (x.used) n++;
  return n;
}

// ---- idle auto-off ----------------------------------------------------------
bool pgpIdleExpired(uint32_t now, uint32_t since, bool connected, uint32_t timeoutMs) {
  if (connected) return false;
  // `since` can be a few ms after `now` when it was set during this loop pass
  // (now is sampled at the top of loop()); that is "just started", not 49 days.
  int32_t el = (int32_t)(now - since);
  return el >= 0 && (uint32_t)el >= timeoutMs;
}
