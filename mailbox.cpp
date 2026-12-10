#include "mailbox.h"
#include "link.h"
#include "config.h"
#include "pet.h"  // ITEM_COUNT, PET_DEX_MAX: whatever arrives has to exist on this board
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>

// See mailbox.h. The lock protects everything below: the network task (core 0) and the main
// loop (core 1) both touch it.

struct Friend {
  uint64_t pid;
  uint8_t key[LINK_KEY];
  MailBox box;
  bool hasBox;
};

static SemaphoreHandle_t mx = nullptr;
static Friend fr[MAIL_FRIENDS];
static uint8_t frN = 0;
static MailOut outq[MAIL_OUTQ];
static MailMsg inq[MAIL_INQ];
static uint8_t inN = 0;
static MailSeen seen;
static uint32_t cursor = 0;  // the (mailbox) time of the last collected message
static char myBox[MAIL_BOX_MAX] = "";
static uint64_t self = 0;
static volatile bool wantNow = false;
static uint32_t lastSync = 0;
static bool synced = false;
// the wall time is set by the main loop (mailTick): reading the RTC over I2C from the network task
// would clash with the touch panel
static volatile uint32_t wallNow = 0;

void mailTick(uint32_t wall) { wallNow = wall; }

static void lock() { if (mx) xSemaphoreTake(mx, portMAX_DELAY); }
static void unlock() { if (mx) xSemaphoreGive(mx); }
void mailLock() { lock(); }
void mailUnlock() { unlock(); }

static void boxKey(uint64_t pid, char *k) {  // NVS key (15 at most): "b" + 12 hex
  snprintf(k, 15, "b%012llx", (unsigned long long)(pid & 0xFFFFFFFFFFFFull));
}

static void saveOut() {
  Preferences p;
  p.begin("mail", false);
  p.putBytes("out", outq, sizeof(outq));
  p.end();
}

static void saveIn() {
  Preferences p;
  p.begin("mail", false);
  p.putBytes("in", inq, sizeof(inq));
  p.putUChar("inN", inN);
  p.putBytes("seen", &seen, sizeof(seen));
  p.end();
}

static void saveCursor() {
  Preferences p;
  p.begin("mail", false);
  p.putUInt("cur", cursor);
  p.end();
}

void mailBegin() {
  if (!mx) mx = xSemaphoreCreateMutex();
  Preferences p;
  p.begin("mail", true);
  p.getString("box", myBox, sizeof(myBox));
  cursor = p.getUInt("cur", 0);
  if (p.getBytes("out", outq, sizeof(outq)) != sizeof(outq)) memset(outq, 0, sizeof(outq));
  if (p.getBytes("in", inq, sizeof(inq)) != sizeof(inq)) memset(inq, 0, sizeof(inq));
  inN = p.getUChar("inN", 0);
  if (inN > MAIL_INQ) inN = 0;
  if (p.getBytes("seen", &seen, sizeof(seen)) != sizeof(seen)) seen = MailSeen();
  if (seen.repair()) Serial.println("mail: seen list corrupted, emptied");
  p.end();
  Preferences l;
  l.begin("link", true);
  self = l.getULong64("pid", 0);
  l.end();
  mailRefreshFriends();
}

void mailRefreshFriends() {
  linkFriendsLoad();
  Friend tmp[MAIL_FRIENDS];
  uint8_t n = 0;
  Preferences p;
  p.begin("mail", true);
  for (uint8_t i = 0; i < linkFriendCount() && n < MAIL_FRIENDS; i++) {
    if (linkFriendRam(i)) continue;  // test only (LINK PAIRTEST): no mail
    const LinkFriend &f = linkFriendAt(i);
    Friend &d = tmp[n++];
    d.pid = f.pid;
    memcpy(d.key, f.key, LINK_KEY);
    char k[16];
    boxKey(f.pid, k);
    d.hasBox = p.getBytes(k, &d.box, sizeof(d.box)) == sizeof(d.box) && mailBoxValid(d.box.box);
  }
  p.end();
  if (!self) {
    Preferences l;
    l.begin("link", true);
    self = l.getULong64("pid", 0);
    l.end();
  }
  lock();
  memcpy(fr, tmp, sizeof(Friend) * n);
  frN = n;
  unlock();
}

uint64_t mailSelf() { return self; }

void mailMyBox(MailBox &b) {
  if (!myBox[0]) {  // the first time (with the radio on: esp_random is truly random)
    snprintf(myBox, sizeof(myBox), "tp%08lx%08lx%04lx", (unsigned long)esp_random(), (unsigned long)esp_random(),
             (unsigned long)(esp_random() & 0xFFFF));
    Preferences p;
    p.begin("mail", false);
    p.putString("box", myBox);
    p.end();
  }
  memset(&b, 0, sizeof(b));
  strncpy(b.url, MAILBOX_URL, sizeof(b.url) - 1);
  strncpy(b.box, myBox, sizeof(b.box) - 1);
  strncpy(b.auth, MAILBOX_KEY, sizeof(b.auth) - 1);
}

// over Meet: url\0box\0auth\0
size_t mailBoxToWire(const MailBox &b, uint8_t *out, size_t cap) {
  size_t n = 0;
  for (const char *s : { b.url, b.box, b.auth }) {
    size_t l = strlen(s) + 1;
    if (n + l > cap) return 0;
    memcpy(out + n, s, l);
    n += l;
  }
  return n;
}

bool mailBoxFromWire(const uint8_t *b, size_t n, MailBox &out) {
  memset(&out, 0, sizeof(out));
  char *dst[3] = { out.url, out.box, out.auth };
  size_t cap[3] = { sizeof(out.url), sizeof(out.box), sizeof(out.auth) };
  size_t pos = 0;
  for (int f = 0; f < 3; f++) {
    size_t l = 0;
    while (pos + l < n && b[pos + l]) l++;
    if (pos + l >= n || l >= cap[f]) return false;  // without the trailing 0 or too long
    memcpy(dst[f], b + pos, l);
    pos += l + 1;
  }
  bool http = !strncmp(out.url, "https://", 8) || !strncmp(out.url, "http://", 7);
  return http && mailBoxValid(out.box);
}

void mailSetFriendBox(uint64_t pid, const MailBox &b) {
  char k[16];
  boxKey(pid, k);
  Preferences p;
  p.begin("mail", false);
  MailBox old;
  bool igual = p.getBytes(k, &old, sizeof(old)) == sizeof(old) && !memcmp(&old, &b, sizeof(b));
  if (!igual) p.putBytes(k, &b, sizeof(b));  // only if it changed (NVS freezes while writing)
  p.end();
  lock();
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) {
      fr[i].box = b;
      fr[i].hasBox = true;
    }
  unlock();
  // without the address: your own Worker's belongs to that friend (MAIL INFO shows it if needed)
  if (!igual) Serial.printf("mail: a friend's mailbox noted (%s)\n", strncmp(b.url, "https://ntfy.sh", 15) ? "own" : "ntfy.sh");
}

bool mailFriendReady(uint64_t pid) {
  lock();
  bool ok = false;
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) ok = fr[i].hasBox;
  unlock();
  return ok;
}

bool mailSend(uint64_t to, MailMsg m) {
  uint32_t now = wallNow;
  lock();
  int slot = -1;
  for (int i = 0; i < MAIL_OUTQ; i++)
    if (!outq[i].on) { slot = i; break; }
  if (slot >= 0) {
    m.from = self;
    do m.id = esp_random(); while (!m.id);
    MailOut &o = outq[slot];
    o = MailOut();
    o.on = true;
    o.to = to;
    o.firstAt = o.nextAt = now;
    o.msg = m;
    saveOut();
  }
  unlock();
  if (slot < 0) return false;
  wantNow = true;  // send it as soon as possible
  return true;
}

uint8_t mailOutCount(uint64_t to) {
  lock();
  uint8_t n = 0;
  for (auto &o : outq)
    if (o.on && o.to == to && o.msg.type != MT_ACK) n++;
  unlock();
  return n;
}

bool mailPeekArrival(MailMsg &m) {
  lock();
  bool ok = inN > 0;
  if (ok) m = inq[0];
  unlock();
  return ok;
}

void mailPopArrival() {
  lock();
  if (inN) {
    memmove(&inq[0], &inq[1], sizeof(MailMsg) * (inN - 1));
    inN--;
    saveIn();
  }
  unlock();
}

bool mailFakeArrival(const MailMsg &m) {
  lock();
  bool ok = inN < MAIL_INQ;
  if (ok) inq[inN++] = m;  // not saved: just to see it
  unlock();
  return ok;
}

// in the main loop: whatever has gone 14 days without an acknowledgement is dropped; a gift goes back to the bag.
// First, deadlines of things sent with no time (0) or with the clock ahead are reset to now
bool mailTakeRefund(uint8_t &item) {
  uint32_t now = wallNow;
  if (!now) return false;
  bool got = false, recolocado = false;
  lock();
  for (auto &o : outq) recolocado |= mailOutFixClock(o, now);
  if (recolocado) saveOut();
  for (auto &o : outq) {
    if (!mailOutExpired(o, now)) continue;
    o.on = false;
    if (o.msg.type == MT_GIFT && !got) {
      item = o.msg.item;
      got = true;
    }
    saveOut();
    if (got) break;
  }
  unlock();
  return got;
}

void mailSyncSoon() { wantNow = true; }
void mailSyncCancel() { wantNow = false; }
bool mailSyncWanted() { return wantNow; }
bool mailSyncDue(bool usb) {
  if (wantNow) return true;
  return usb && (!synced || millis() - lastSync >= MAIL_EVERY_USB_MS);
}

// ---------- the network ----------

// The response body, read by hand. HTTPClient::getString() waits for the data spinning
// without yielding the CPU (delay(0)): in the network task (CPU 0) the watchdog fires after 5 s and
// reboots the board, and on power-up it starts all over. Here it really waits, at most
// MAIL_BODY_MS; if it doesn't arrive whole only the complete lines are kept (the rest, next time).
#define MAIL_BODY_MS 8000
#define MAIL_BODY_MAX 16384
#define MAIL_LOOKBACK_S 120  // seconds asked for again before the cursor (see mailNetSync)
static void leerCuerpo(HTTPClient &h, String &out) {
  out = "";
  int len = h.getSize();  // -1: no Content-Length, until they close (HTTP/1.0: never chunked)
  WiFiClient *st = h.getStreamPtr();
  if (!st) return;
  // more than MAIL_BODY_MAX (the Worker keeps 30 days and the first time it gives everything): before, nothing
  // was read, the cursor didn't move and the mailbox stayed stuck forever. Now the first
  // MAIL_BODY_MAX are read (the whole lines) and the rest, next time from the new cursor
  if (len > 0) out.reserve(len < MAIL_BODY_MAX ? len : MAIL_BODY_MAX + 256);
  uint8_t buf[256];
  uint32_t t0 = millis();
  while (len != 0 && millis() - t0 < MAIL_BODY_MS && out.length() <= MAIL_BODY_MAX) {
    int n = st->available();
    if (n <= 0) {
      if (!st->connected()) break;  // nothing more is coming
      delay(10);
      continue;
    }
    if (n > (int)sizeof(buf)) n = sizeof(buf);
    if (len > 0 && n > len) n = len;
    n = st->read(buf, n);
    if (n <= 0) {
      delay(1);
      continue;
    }
    out.concat((const char *)buf, n);
    if (len > 0) len -= n;
  }
  bool entero = len == 0 || (len < 0 && !st->connected());
  Serial.printf("mail: %u B in %lu ms%s\n", out.length(), (unsigned long)(millis() - t0), entero ? "" : " (incomplete)");
  if (!entero) {
    int k = out.lastIndexOf('\n');
    out = k >= 0 ? out.substring(0, k + 1) : String();
  }
}

static int http(bool post, const String &url, const char *auth, const String &body, String *resp) {
  bool tls = url.startsWith("https://");
  WiFiClientSecure sc;
  WiFiClient pc;
  if (tls) sc.setInsecure();  // it doesn't matter who answers: the content is encrypted and signed
  HTTPClient h;
  h.setTimeout(8000);
  h.setUserAgent("TamaPoke/2026.11 (+https://github.com/kriogenic/TamaPoke)");
  if (resp) h.useHTTP10(true);  // the response is read by hand (leerCuerpo): whole, no chunks
  if (!h.begin(tls ? (WiFiClient &)sc : pc, url)) return -1;
  if (auth && *auth) h.addHeader("X-Key", auth);
  int code;
  if (post) {
    h.addHeader("Content-Type", "text/plain");
    code = h.POST(body);
  } else {
    code = h.GET();
  }
  if (resp && code == 200) leerCuerpo(h, *resp);
  h.end();
  return code;
}

static String boxUrl(const MailBox &b) {
  String u = b.url;
  if (!u.endsWith("/")) u += "/";
  return u + b.box;
}

// sends whatever is due (copied outside the lock: the network is slow). fallos: what already failed in this pass,
// which isn't retried in the same one (each unanswered attempt takes up to 8 s holding the radio); without a
// connection to the mailbox, nothing more until the next pass
static_assert(MAIL_OUTQ <= 8, "fallos is a uint8_t: one bit per message");
static void sendDue(uint32_t now, uint8_t &fallos) {
  for (int i = 0; i < MAIL_OUTQ; i++) {
    if (fallos & (1u << i)) continue;
    lock();
    MailOut o = outq[i];
    bool due = mailOutDue(o, now);
    Friend f;
    bool found = false;
    for (uint8_t k = 0; k < frN && due; k++)
      if (fr[k].pid == o.to && fr[k].hasBox) {
        f = fr[k];
        found = true;
      }
    unlock();
    if (!due || !found) continue;
    uint8_t plain[MAIL_MSG_LEN], nonce[MAIL_NONCE], sealed[MAIL_SEALED_MAX];
    mailEncode(plain, o.msg);
    for (int k = 0; k < MAIL_NONCE; k += 4) linkPut32(nonce + k, esp_random());
    size_t sn = mailSeal(f.key, nonce, plain, sizeof(plain), sealed);
    char b64[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
    if (!sn || !b64Encode(sealed, sn, b64, sizeof(b64))) continue;
    int code = http(true, boxUrl(f.box), f.box.auth, String(b64), nullptr);
    Serial.printf("mail: sending type %u to %08lx: http %d\n", o.msg.type, (unsigned long)(o.to >> 32), code);
    if (code != 200) {
      fallos |= (uint8_t)(1u << i);
      if (WiFi.status() != WL_CONNECTED) {  // no network: nothing more this pass
        fallos = 0xFF;
      } else if (code < 0) {  // that friend's mailbox isn't answering: the rest for them, next pass
        lock();             // (only theirs: one mailbox down doesn't leave the other friends without mail)
        for (int j = i + 1; j < MAIL_OUTQ; j++)
          if (outq[j].on && outq[j].to == o.to) fallos |= (uint8_t)(1u << j);
        unlock();
      }
      continue;
    }
    lock();
    if (outq[i].on && outq[i].msg.id == o.msg.id) {
      mailOutSent(outq[i], now);
      saveOut();
    }
    unlock();
  }
}

// a collected message: which friend it's from (the key that opens it) and what to do. "otraVez": it's from the cursor's
// time, which was already collected last time (since includes it): if it had been seen, nothing (not even an acknowledgement)
static void received(uint32_t now, const char *b64, bool otraVez) {
  uint8_t sealed[MAIL_SEALED_MAX], plain[64];
  size_t sn = b64Decode(b64, sealed, sizeof(sealed)), pn = 0;
  if (!sn) return;
  lock();
  MailMsg m;
  int who = -1;
  for (uint8_t k = 0; k < frN && who < 0; k++)
    if (mailOpen(fr[k].key, sealed, sn, plain, pn) && mailDecode(plain, pn, m) && m.from == fr[k].pid) who = k;
  if (who < 0) {  // from nobody known (or corrupted): ignored
    unlock();
    return;
  }
  if (!mailMsgUsable(m, ITEM_COUNT, PET_DEX_MAX)) {  // from a newer firmware: no acknowledgement, so it isn't lost
    unlock();
    Serial.printf("mail: type %u from %08lx with something this board doesn't have: not acknowledged\n", m.type,
                  (unsigned long)(m.from >> 32));
    return;
  }
  bool cambio = false;
  if (m.type == MT_ACK) {
    for (auto &o : outq) cambio |= mailOutAcked(o, m.ackOf);
    if (cambio) saveOut();
    unlock();
    return;
  }
  bool nuevo = !seen.seen(m.id);
  if (!nuevo && otraVez) {
    unlock();
    return;
  }
  if (nuevo && inN < MAIL_INQ) {
    seen.add(m.id);
    inq[inN++] = m;
    saveIn();
    Serial.printf("mail: type %u arrives from %08lx\n", m.type, (unsigned long)(m.from >> 32));
  }
  if (m.type != MT_VISIT && (!nuevo || seen.seen(m.id))) {  // acknowledgement (also to a repeat: the previous one was lost)
    uint32_t id;
    do id = esp_random(); while (!id);
    if (mailQueueAck(outq, MAIL_OUTQ, m.from, self, m.id, id, now) > 0) saveOut();
  }
  unlock();
}

void mailNetSync() {
  wantNow = false;
  lastSync = millis();
  synced = true;
  lock();
  uint8_t n = frN;
  unlock();
  if (!self || !n || WiFi.status() != WL_CONNECTED) return;
  uint32_t now = wallNow;
  uint8_t fallos = 0;
  sendDue(now, fallos);
  // mine: whatever is in my mailbox since last time (including that time: repeats are recognised)
  if (myBox[0]) {
    MailBox me;
    mailMyBox(me);
    String resp;
    // a little before the cursor: the mailbox listing (Cloudflare KV) takes a while to show what was just written,
    // and a visit timed before the cursor that hadn't come out yet was skipped forever (visits aren't
    // resent). Repeats are already recognised (seen) and not delivered again
    uint32_t desde = cursor > MAIL_LOOKBACK_S ? cursor - MAIL_LOOKBACK_S : cursor;
    String url = boxUrl(me) + "/json?poll=1&since=" + (cursor ? String(desde) : String("all"));
    int code = http(false, url, me.auth, String(), &resp);
    uint32_t maxT = cursor;
    int lines = 0;
    for (int a = 0; a < (int)resp.length();) {
      int b = resp.indexOf('\n', a);
      if (b < 0) b = resp.length();
      String line = resp.substring(a, b);
      a = b + 1;
      uint32_t t;
      char msg[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
      if (!mailParseLine(line.c_str(), t, msg, sizeof(msg))) continue;
      lines++;
      received(now, msg, cursor && t <= cursor);
      if (t > maxT) maxT = t;
    }
    if (maxT != cursor) {
      cursor = maxT;
      saveCursor();
    }
    Serial.printf("mail: collect http %d, %d messages\n", code, lines);
  }
  sendDue(now, fallos);  // the acknowledgements for what just arrived (what failed above, next pass)
}

void mailInfo() {
  lock();
  Serial.printf("mail: me %08lx mailbox %s at %s%s, cursor %lu, %u friends, %u to see\n", (unsigned long)(self >> 32),
                myBox[0] ? myBox : "(not yet)", MAILBOX_URL, MAILBOX_KEY[0] ? " (with key)" : "", (unsigned long)cursor,
                frN, inN);
  for (uint8_t i = 0; i < frN; i++)
    Serial.printf("  friend %08lx: %s\n", (unsigned long)(fr[i].pid >> 32), fr[i].hasBox ? fr[i].box.url : "(no mailbox: meet once)");
  for (auto &o : outq)
    if (o.on)
      Serial.printf("  out type %u to %08lx, tries %u, id %08lx\n", o.msg.type, (unsigned long)(o.to >> 32), o.tries,
                    (unsigned long)o.msg.id);
  unlock();
}
