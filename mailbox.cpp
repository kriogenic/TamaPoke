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
  int8_t guestCaps;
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
static bool wantNow = false;
static uint32_t lastSync = 0;
static bool synced = false;
// la hora de pared la pone el bucle principal (mailTick): leer el RTC por I2C desde la tarea de red
// chocaria con el tactil
static uint32_t wallNow = 0;
static uint32_t lastPollWall = 0;  // la hora de pared al empezar la ultima recogida buena (los regalos caducados)

static void lock() { if (mx) xSemaphoreTake(mx, portMAX_DELAY); }
static void unlock() { if (mx) xSemaphoreGive(mx); }
void mailTick(uint32_t wall) { lock(); wallNow = wall; unlock(); }
void mailLock() { lock(); }
void mailUnlock() { unlock(); }

static void boxKey(uint64_t pid, char *k) {  // NVS key (15 at most): "b" + 12 hex
  snprintf(k, 15, "b%012llx", (unsigned long long)(pid & 0xFFFFFFFFFFFFull));
}

static bool saveOut() {
  Preferences p;
  p.begin("mail", false);
  bool ok = p.putBytes("out", outq, sizeof(outq)) == sizeof(outq);
  p.end();
  return ok;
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
  lock();
  Preferences p;
  p.begin("mail", false);
  p.getString("box", myBox, sizeof(myBox));
  cursor = p.getUInt("cur", 0);
  if (p.getBytes("out", outq, sizeof(outq)) != sizeof(outq)) memset(outq, 0, sizeof(outq));
  if (p.getBytes("in", inq, sizeof(inq)) != sizeof(inq)) memset(inq, 0, sizeof(inq));
  inN = p.getUChar("inN", 0);
  if (inN > MAIL_INQ) inN = 0;
  if (p.getBytes("seen", &seen, sizeof(seen)) != sizeof(seen)) seen = MailSeen();
  if (seen.repair()) Serial.println("mail: seen list corrupted, emptied");
  if (!p.isKey("gk")) {  // the stay byte was padding in the old queues
    for (auto &m : inq) m.gx = 0;
    for (auto &o : outq) o.msg.gx = 0;
    if (p.putBytes("in", inq, sizeof(inq)) == sizeof(inq) &&
        p.putBytes("out", outq, sizeof(outq)) == sizeof(outq))
      p.putUChar("gk", 1);
  }
  p.end();
  Preferences l;
  l.begin("link", true);
  self = l.getULong64("pid", 0);
  l.end();
  unlock();
  mailRefreshFriends();
}

bool mailWipe() {
  lock();
  Preferences p;
  bool ok = p.begin("mail", false) && p.clear();
  if (ok) {
    p.putUChar("gk", 1);  // nothing from the old queues to convert (mailBegin)
    memset(outq, 0, sizeof(outq));
    memset(inq, 0, sizeof(inq));
    inN = 0;
    seen = MailSeen();
    cursor = 0;
    myBox[0] = 0;  // letters still on their way to the old mailbox don't reach the new game
  }
  p.end();
  unlock();
  mailRefreshFriends();
  return ok;
}

void mailRefreshFriends() {
  linkFriendsLoad();
  lock();
  Friend tmp[MAIL_FRIENDS] = {};
  uint8_t n = 0;
  Preferences p;
  p.begin("mail", true);
  for (uint8_t i = 0; i < linkFriendCount() && n < MAIL_FRIENDS; i++) {
    if (linkFriendRam(i)) continue;  // test only (LINK PAIRTEST): no mail
    const LinkFriend &f = linkFriendAt(i);
    Friend &d = tmp[n++];
    d.pid = f.pid;
    d.guestCaps = -1;
    for (int j = 0; j < frN; j++)
      if (fr[j].pid == d.pid) d.guestCaps = fr[j].guestCaps;
    memcpy(d.key, f.key, LINK_KEY);
    char k[16];
    boxKey(f.pid, k);
    d.hasBox = p.getBytes(k, &d.box, sizeof(d.box)) == sizeof(d.box) && mailBoxValid(d.box.box);
  }
  p.end();
  // otra clave con un amigo (se volvieron a emparejar): lo que aun no confirmo iba cerrado con la vieja y alli
  // ya no se abre. Sale otra vez ya, con la nueva (si no, esperaba al reintento de 4 h y el plazo pasaba)
  bool resend = false;
  for (uint8_t n2 = 0; n2 < n; n2++)
    for (uint8_t j = 0; j < frN; j++)
      if (fr[j].pid == tmp[n2].pid && memcmp(fr[j].key, tmp[n2].key, LINK_KEY))
        for (auto &o : outq)
          if (o.on && o.to == tmp[n2].pid && o.msg.type != MT_ACK) {
            o.nextAt = 0;
            resend = true;
          }
  if (resend) {
    saveOut();
    wantNow = true;
  }
  if (!self) {
    Preferences l;
    l.begin("link", true);
    self = l.getULong64("pid", 0);
    l.end();
  }
  memcpy(fr, tmp, sizeof(Friend) * n);
  frN = n;
  unlock();
}

uint64_t mailSelf() {
  lock();
  uint64_t pid = self;
  unlock();
  return pid;
}

void mailMyBox(MailBox &b) {
  lock();
  if (!myBox[0]) {  // la primera vez (con la radio encendida: esp_random es aleatorio de verdad)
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
  unlock();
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
  lock();
  char k[16];
  boxKey(pid, k);
  Preferences p;
  p.begin("mail", false);
  MailBox old;
  bool igual = p.getBytes(k, &old, sizeof(old)) == sizeof(old) && !memcmp(&old, &b, sizeof(b));
  if (!igual) p.putBytes(k, &b, sizeof(b));  // only if it changed (NVS freezes while writing)
  p.end();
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

int8_t mailFriendGuestCaps(uint64_t pid) {
  lock();
  int8_t caps = -1;
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) caps = fr[i].guestCaps;
  unlock();
  return caps;
}

// si guardar la cola falla (NVS llena), no se vuelve a intentar enseguida: las respuestas de estancias se
// reintentan solas en cada vuelta del bucle y reescribian la NVS sin parar
static uint32_t outFailAt = 0;  // cuando fallo (0: no fallo); se compara sin signo, sin problema al dar la vuelta

bool mailSend(uint64_t to, MailMsg m, uint32_t *sentId, bool control) {
  lock();
  uint32_t now = wallNow;
  int slot = -1, free = 0;
  for (int i = 0; i < MAIL_OUTQ; i++)
    if (!outq[i].on) {
      if (slot < 0) slot = i;
      free++;
    }
  // postales a un amigo apagado llenaban la cola y luego no se podia contestar a una invitacion
  if (!control && free <= MAIL_OUT_RESERVE) slot = -1;
  if (outFailAt && millis() - outFailAt >= 10000) outFailAt = 0;
  if (slot >= 0 && outFailAt) slot = -1;
  bool ok = false;
  if (slot >= 0) {
    m.from = self;
    do m.id = esp_random(); while (!m.id);
    MailOut &o = outq[slot];
    o = MailOut();
    o.on = true;
    o.to = to;
    o.firstAt = o.nextAt = now;
    o.msg = m;
    ok = saveOut();
    if (ok) {
      if (sentId) *sentId = m.id;
      wantNow = true;
      outFailAt = 0;
    } else {
      o.on = false;
      outFailAt = millis();
      if (!outFailAt) outFailAt = 1;
    }
  }
  unlock();
  return ok;
}

uint8_t mailOutCount(uint64_t to) {
  lock();
  uint8_t n = 0;
  for (auto &o : outq)
    if (o.on && o.to == to && o.msg.type != MT_ACK) n++;
  unlock();
  return n;
}

// Se llama con el cerrojo cogido.
static MailOut *findOut(uint32_t id) {
  for (auto &o : outq)
    if (o.on && o.msg.id == id) return &o;
  return nullptr;
}

bool mailOutHas(uint32_t id) {
  lock();
  bool found = findOut(id) != nullptr;
  unlock();
  return found;
}

bool mailOutCancel(uint32_t id) {
  lock();
  MailOut *o = findOut(id);
  bool ok = false;
  if (o) {
    o->on = false;
    ok = saveOut();
    if (!ok) o->on = true;
  }
  unlock();
  return ok;
}

bool mailFindArrival(uint8_t kind, MailMsg &m, uint8_t skip) {
  lock();
  int i = mailArrivalIndex(inq, inN, kind, skip);
  if (i >= 0) m = inq[i];
  unlock();
  return i >= 0;
}

bool mailPeekArrival(MailMsg &m, uint8_t at) {
  lock();
  bool ok = at < inN;
  if (ok) m = inq[at];
  unlock();
  return ok;
}

static void popAt(int i) {
  memmove(inq + i, inq + i + 1, sizeof(MailMsg) * (inN - i - 1));
  inN--;
  saveIn();
}

void mailPopArrival() {
  lock();
  if (inN) popAt(0);
  unlock();
}

bool mailPopArrivalId(uint32_t id) {
  lock();
  int i = 0;
  while (i < inN && inq[i].id != id) i++;
  bool found = i < inN;
  if (found) popAt(i);
  unlock();
  return found;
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
  lock();
  uint32_t now = wallNow;
  if (!now) { unlock(); return false; }
  bool got = false, recolocado = false;
  for (auto &o : outq) recolocado |= mailOutFixClock(o, now);
  if (recolocado) saveOut();
  for (auto &o : outq) {
    if (!mailOutRefundReady(o, now, lastPollWall)) continue;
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

void mailSyncSoon() { lock(); wantNow = true; unlock(); }
void mailSyncCancel() { lock(); wantNow = false; unlock(); }
bool mailSyncDue(bool usb) {
  lock();
  bool due = wantNow || (usb && (!synced || millis() - lastSync >= MAIL_EVERY_USB_MS));
  unlock();
  return due;
}
bool mailSyncWanted() { return mailSyncDue(false); }

// ---------- the network ----------

// The response body, read by hand. HTTPClient::getString() waits for the data spinning
// without yielding the CPU (delay(0)): in the network task (CPU 0) the watchdog fires after 5 s and
// reboots the board, and on power-up it starts all over. Here it really waits, at most
// MAIL_BODY_MS; if it doesn't arrive whole only the complete lines are kept (the rest, next time).
#define MAIL_BODY_MS 8000
#define MAIL_BODY_MAX 16384
#define MAIL_LOOKBACK_S 120  // segundos que se vuelven a pedir antes del cursor (ver mailNetSync)
static bool leerCuerpo(HTTPClient &h, String &out) {  // true: llego entero
  out = "";
  int len = h.getSize();  // -1: no Content-Length, until they close (HTTP/1.0: never chunked)
  WiFiClient *st = h.getStreamPtr();
  if (!st) return len <= 0;  // ya cerrada y sin nada pendiente: vacia (un buzon sin nada nuevo), entera
  // mas de MAIL_BODY_MAX (el Worker guarda 30 dias y la primera vez lo da todo): antes no se leia
  // nada, el cursor no avanzaba y el buzon se quedaba atascado para siempre. Ahora se leen los
  // primeros MAIL_BODY_MAX (las lineas enteras) y lo demas, la proxima vez desde el nuevo cursor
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
  return entero;
}

static int http(bool post, const String &url, const char *auth, const String &body, String *resp, bool *whole = nullptr) {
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
  if (resp && code == 200) {
    bool e = leerCuerpo(h, *resp);
    if (whole) *whole = e;
  }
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
    bool due = mailOutDue(o, now) && !mailOutExpired(o, now);  // un regalo caducado ya no sale: espera a la recogida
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
  fr[who].guestCaps = (m.gx & 0x80) ? 1 : 0;
  if (!mailMsgUsable(m, ITEM_COUNT, PET_DEX_MAX)) {  // de un firmware mas nuevo: sin acuse, que no se pierda
    unlock();
    Serial.printf("mail: type %u from %08lx with something this board doesn't have: not acknowledged\n", m.type,
                  (unsigned long)(m.from >> 32));
    return;
  }
  bool cambio = false;
  if (m.type == MT_ACK) {
    for (auto &o : outq)
      if (o.to == m.from) cambio |= mailOutAcked(o, m.ackOf);
    if (cambio) saveOut();
    unlock();
    return;
  }
  bool nuevo = !seen.seen(m.id);
  if (!nuevo && otraVez) {
    unlock();
    return;
  }
  if (nuevo && mailInboxRoom(inN, MAIL_INQ, m)) {  // las postales dejan sitio a las de estancias (plazo de horas)
    seen.add(m.id);
    inq[inN++] = m;
    saveIn();
    Serial.printf("mail: type %u arrives from %08lx\n", m.type, (unsigned long)(m.from >> 32));
  }
  // acuse (tambien a un repetido: se perdio el anterior). Sin su buzon no saldria nunca y llenaba la cola de
  // salida (14 dias): se guarda igual y se confirma cuando lo repita, ya con el buzon (al veros)
  if (m.type != MT_VISIT && fr[who].hasBox && (!nuevo || seen.seen(m.id))) {
    uint32_t id;
    do id = esp_random(); while (!id);
    if (mailQueueAck(outq, MAIL_OUTQ, m.from, self, m.id, id, now) > 0) saveOut();
  }
  unlock();
}

void mailNetSync() {
  lock();
  wantNow = false;
  lastSync = millis();
  synced = true;
  bool ready = self && frN;
  bool inbox = myBox[0];
  uint32_t now = wallNow, lastCursor = cursor;
  unlock();
  if (!ready || WiFi.status() != WL_CONNECTED) return;
  uint8_t fallos = 0;
  sendDue(now, fallos);
  // lo mio: lo que haya en mi buzon desde la ultima vez (incluida esa hora: los repetidos se reconocen)
  if (inbox) {
    MailBox me;
    mailMyBox(me);
    String resp;
    // un poco antes del cursor: la lista del buzon (Cloudflare KV) tarda en enseñar lo recien escrito,
    // y una visita de hora anterior al cursor que aun no salia se saltaba para siempre (las visitas no
    // se reenvian). Lo repetido ya se reconoce (seen) y no se vuelve a entregar
    uint32_t desde = lastCursor > MAIL_LOOKBACK_S ? lastCursor - MAIL_LOOKBACK_S : lastCursor;
    String url = boxUrl(me) + "/json?poll=1&since=" + (lastCursor ? String(desde) : String("all"));
    bool whole = false;
    int code = http(false, url, me.auth, String(), &resp, &whole);
    uint32_t maxT = lastCursor;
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
      received(now, msg, lastCursor && t <= lastCursor);
      if (t > maxT) maxT = t;
    }
    if (maxT != lastCursor) {
      lock();
      cursor = maxT;
      saveCursor();
      unlock();
    }
    if (code == 200) {
      lock();
      if (mailPollComplete(code, whole, lines)) lastPollWall = now;  // los acuses que habia ya se vieron
      else if (maxT != lastCursor) wantNow = true;  // queda mas: otra recogida ya, desde el cursor nuevo
      // (sin avanzar nada, la de siempre: si no, se repetia sin parar)
      unlock();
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
