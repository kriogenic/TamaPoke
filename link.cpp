#include "link.h"
#include "pgp.h"  // the Pokemon GO Plus lets go of the radio meanwhile
#include "wifisync.h"
#include "rtcbat.h"
#include "config.h"
#include "friendmsg.h"  // FRIEND_CAPS
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include <esp_mac.h>
#include <Preferences.h>

// See link.h. Packets arrive in the Wi-Fi task (onRecv): they're copied to a queue and
// processed in the main loop (linkLoop), which is what touches the state and the screen.

#define LINK_HELLO_MS 300       // how often "here I am" is said (+ up to 100 ms at random)
#define LINK_RETRY_MS 200       // no ACK within this time: resend
#define LINK_TRIES 3            // retries (4 sends in total)
#define LINK_CARD_TRIES 10      // the name, already encrypted: the other may take LINK_SETTLE_MS to encrypt
// the request: if the other still has us encrypted (we lost their key), it won't hear it until it sees we don't
// answer encrypted (~4.5 s, LINK_KEEP_MS x LINK_CHECKS): it's repeated for longer than that
#define LINK_REQ_TRIES 30
#define LINK_CHECK_MS 600       // check ping to a friend
#define LINK_CHECKS 3           // no answer after these: it doesn't understand our key
#define LINK_KEEP_MS 1500       // to a friend that already answered: a ping now and then (still there and with the key)
#define LINK_RXQ 8
#define LINK_OUTS 3
#define LINK_REC_VER 2  // 2: + playDay/photoDay

// the same on every board: ESP-NOW uses it to encrypt each pair's keys (16 bytes)
static const uint8_t PMK[16] = { 'T', 'a', 'm', 'a', 'P', 'o', 'k', 'e', 'L', 'i', 'n', 'k', 'P', 'M', 'K', '1' };
static const uint8_t BCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

struct RxItem {
  uint8_t mac[6];
  int8_t rssi;
  uint8_t len;
  uint8_t data[LINK_PKT_MAX];
};
struct Out {  // message waiting for an ACK
  bool on;
  uint8_t mac[6];
  uint64_t to;
  uint16_t seq;
  uint8_t type, tries, maxTries;
  uint32_t next;
  uint8_t len;
  uint8_t buf[LINK_PKT_MAX];
};

static bool active = false;
static QueueHandle_t rxQ = nullptr;
static volatile uint32_t rxDrops = 0;
static uint64_t self = 0;
static uint8_t myMajor = LINK_VER_MAJOR, myMinor = LINK_VER_MINOR;
static uint16_t seqNext = 0;
static uint32_t helloAt = 0, lastTouch = 0, idleMax = LINK_IDLE_MS;
static LinkHello me;
static LinkPeer near[LINK_NEARBY];
static uint8_t nearN = 0;
static LinkFriend fr[LINK_FRIENDS];
static bool frRam[LINK_FRIENDS], frSeen[LINK_FRIENDS];
static uint8_t frN = 0;
static Out outs[LINK_OUTS];
static LinkPair pair;
static uint8_t pairMac[6];
static char pairName[LINK_NAME + 1];
static bool pairRam = false;  // LINK PAIRTEST: the new friend only in RAM
static bool sameIdWarned = false;
static LinkGameFn gameFn = nullptr;
// ping test (LINK PING)
static struct {
  uint16_t n = 0, len = 0, sent = 0, got = 0, bad = 0;
  uint16_t seq = 0;
  bool waiting = false;
  uint32_t at = 0, rttMin = 0, rttMax = 0, rttSum = 0;
  int8_t fi = -1;
} pt;

// ---------- utilities ----------

static void macStr(const uint8_t *m, char *s) {
  snprintf(s, 18, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

static void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (!rxQ || len <= 0 || len > LINK_PKT_MAX) return;
  RxItem it;
  memcpy(it.mac, info->src_addr, 6);
  it.rssi = info->rx_ctrl ? (int8_t)info->rx_ctrl->rssi : -127;
  it.len = (uint8_t)len;
  memcpy(it.data, data, len);
  if (xQueueSend(rxQ, &it, 0) != pdTRUE) rxDrops = rxDrops + 1;
}

// the ESP-NOW peer for that MAC, encrypted with key (nullptr = unencrypted)
static bool setPeer(const uint8_t mac[6], const uint8_t *key) {
  esp_now_peer_info_t p = {};
  memcpy(p.peer_addr, mac, 6);
  p.channel = 0;  // the channel the radio is on (LINK_CHANNEL)
  p.ifidx = WIFI_IF_STA;
  p.encrypt = key != nullptr;
  if (key) memcpy(p.lmk, key, LINK_KEY);
  esp_err_t e = esp_now_is_peer_exist(mac) ? esp_now_mod_peer(&p) : esp_now_add_peer(&p);
  if (e != ESP_OK) Serial.printf("link: peer %s failed (%d)\n", key ? "encrypted" : "", (int)e);
  return e == ESP_OK;
}

static bool rawSend(const uint8_t mac[6], const uint8_t *buf, size_t n) {
  if (memcmp(mac, BCAST, 6) && !esp_now_is_peer_exist(mac) && !setPeer(mac, nullptr)) return false;
  return esp_now_send(mac, buf, n) == ESP_OK;
}

static bool sendMsg(const uint8_t mac[6], uint8_t type, const uint8_t *body, uint16_t len, uint8_t flags = 0,
                    uint16_t *seqOut = nullptr) {
  LinkHdr h;
  h.major = myMajor;
  h.minor = myMinor;
  h.type = type;
  h.flags = flags;
  h.seq = seqNext++;
  h.len = len;
  h.from = self;
  uint8_t buf[LINK_PKT_MAX];
  size_t n = linkEncode(buf, sizeof(buf), h, body);
  if (!n) return false;
  if (seqOut) *seqOut = h.seq;
  if (flags & LF_ACKREQ) {  // stored so it can be resent
    Out *o = nullptr;
    for (auto &x : outs)
      if (!x.on) { o = &x; break; }
    if (!o) {
      Serial.println("link: send queue full");
      return false;
    }
    o->on = true;
    memcpy(o->mac, mac, 6);
    o->to = 0;
    o->seq = h.seq;
    o->type = type;
    o->tries = 0;
    o->maxTries = type == LT_CARD ? LINK_CARD_TRIES : type == LT_PAIR_REQ ? LINK_REQ_TRIES : LINK_TRIES;
    o->next = millis() + LINK_RETRY_MS;
    o->len = (uint8_t)n;
    memcpy(o->buf, buf, n);
  }
  return rawSend(mac, buf, n);
}

static bool sendReliable(const uint8_t mac[6], uint64_t to, uint8_t type, const uint8_t *body, uint16_t len) {
  uint16_t seq;
  if (!sendMsg(mac, type, body, len, LF_ACKREQ, &seq)) return false;
  for (auto &o : outs)
    if (o.on && o.seq == seq) o.to = to;
  return true;
}

static void sendAck(const uint8_t mac[6], uint16_t seq) {
  uint8_t b[2];
  linkPut16(b, seq);
  sendMsg(mac, LT_ACK, b, 2);
}

static void sendNak(const uint8_t mac[6], uint16_t seq, uint8_t why) {
  uint8_t b[3];
  linkPut16(b, seq);
  b[2] = why;
  sendMsg(mac, LT_NAK, b, 3);
}

static void newNonce(uint8_t n[LINK_NONCE]) {  // with the radio on, esp_random is truly random
  for (int i = 0; i < LINK_NONCE; i += 4) linkPut32(n + i, esp_random());
}

static int nearOf(uint64_t pid) {
  for (int i = 0; i < nearN; i++)
    if (near[i].pid == pid) return i;
  return -1;
}

static int friendOf(uint64_t pid) {
  for (int i = 0; i < frN; i++)
    if (fr[i].pid == pid) return i;
  return -1;
}

static void dropNear(int i) {
  if (memcmp(near[i].mac, BCAST, 6)) esp_now_del_peer(near[i].mac);
  near[i] = near[--nearN];
}

// ---------- friends in NVS ----------

static void frKey(uint8_t i, char *k) { snprintf(k, 4, "f%u", i); }

static void loadFriends() {
  Preferences p;
  p.begin("link", true);
  frN = 0;
  for (uint8_t i = 0; i < LINK_FRIENDS; i++) {
    char k[4];
    frKey(i, k);
    LinkFriend f;
    if (p.getBytes(k, &f, sizeof(f)) != sizeof(f) || f.ver != LINK_REC_VER || !f.pid) continue;
    f.name[LINK_NAME] = 0;
    fr[frN] = f;
    frRam[frN] = frSeen[frN] = false;
    frN++;
  }
  p.end();
}

// rewrites them all (4 at most): that way a deleted gap leaves nothing behind
static void saveFriends() {
  Preferences p;
  p.begin("link", false);
  uint8_t k = 0;
  for (uint8_t i = 0; i < frN; i++) {
    if (frRam[i]) continue;
    char key[4];
    frKey(k++, key);
    p.putBytes(key, &fr[i], sizeof(LinkFriend));
  }
  for (; k < LINK_FRIENDS; k++) {
    char key[4];
    frKey(k, key);
    p.remove(key);
  }
  p.end();
}

static uint64_t loadSelf() {
  Preferences p;
  p.begin("link", false);
  uint64_t id = p.getULong64("pid", 0);
  if (!id) {
    while (!id) id = ((uint64_t)esp_random() << 32) | esp_random();
    p.putULong64("pid", id);
    Serial.println("link: new player number");
  }
  p.end();
  return id;
}

// ---------- start / stop ----------

bool linkStart(uint32_t idleMs) {
  idleMax = idleMs;
  lastTouch = millis();
  if (active) return true;
  // the Pokemon GO Plus lets go of the radio: ESP-NOW wants Wi-Fi without power saving, and with Bluetooth
  // on, Wi-Fi won't start without it (linkStop takes it back)
  pgpPause();
  netRadioTake();  // Stack-chan, the phone server and the home network stop
  WiFi.setSleep(false);  // no power saving: otherwise the radio sleeps and packets are lost
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, true);  // no connecting to home meanwhile
  if (esp_wifi_set_channel(LINK_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK) Serial.println("link: could not set the channel");
  if (esp_now_init() != ESP_OK) {
    Serial.println("link: esp_now_init failed");
    WiFi.setSleep(true);
    WiFi.mode(WIFI_OFF);
    netRadioGive();
    pgpResume();
    return false;
  }
  esp_now_set_pmk(PMK);
  rxQ = xQueueCreate(LINK_RXQ, sizeof(RxItem));
  if (!rxQ) {
    Serial.println("link: no memory for the queue");
    esp_now_deinit();
    WiFi.setSleep(true);
    WiFi.mode(WIFI_OFF);
    netRadioGive();
    pgpResume();
    return false;
  }
  esp_now_register_recv_cb(onRecv);
  setPeer(BCAST, nullptr);
  self = loadSelf();
  pair.reset();
  pair.self = self;
  loadFriends();
  nearN = 0;
  memset(outs, 0, sizeof(outs));
  seqNext = (uint16_t)esp_random();
  helloAt = 0;
  pt.n = 0;
  pairRam = false;
  active = true;
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char ms[18];
  macStr(mac, ms);
  Serial.printf("link: active on channel %u, %s, version %u.%u, %u friends\n", LINK_CHANNEL, ms, myMajor, myMinor,
                frN);
  return true;
}

void linkStop() {
  if (!active) return;
  sendMsg(BCAST, LT_BYE, nullptr, 0);
  delay(20);
  // the friends seen: their last MAC and when (one write, on exit: NVS freezes ~1 s)
  bool cambio = false;
  uint32_t ahora = rtcEpoch();
  for (uint8_t i = 0; i < frN; i++)
    if (frSeen[i] && !frRam[i]) {
      fr[i].seenAt = ahora;
      cambio = true;
    }
  if (cambio) saveFriends();
  esp_now_unregister_recv_cb();
  esp_now_deinit();
  if (rxQ) {  // ~2 KB of internal RAM: only while it's open
    QueueHandle_t q = rxQ;
    rxQ = nullptr;
    vQueueDelete(q);
  }
  active = false;
  nearN = 0;
  WiFi.setSleep(true);  // the usual for the home network
  WiFi.mode(WIFI_OFF);
  netRadioGive();
  Serial.printf("link: stopped (%lu packets dropped from the queue)\n", (unsigned long)rxDrops);
  rxDrops = 0;
  pgpResume();  // the Pokemon GO Plus comes back, if it was on
}

bool linkActive() { return active; }
void linkTouch() { lastTouch = millis(); }
uint64_t linkSelfId() { return self; }

void linkSetSelf(int16_t species, bool shiny, uint16_t level) {
  me.species = species;
  me.shiny = shiny;
  me.level = level;
}

// ---------- pairing ----------

static void pairFailed() {
  int i = nearOf(pair.peer);
  if (i >= 0 && near[i].fr < 0) setPeer(near[i].mac, nullptr);  // talks to it unencrypted again
  for (auto &o : outs)
    if (o.on && o.to == pair.peer) o.on = false;
  pairRam = false;
  Serial.println("link: pairing failed");
}

static void pairDone() {
  int f = friendOf(pair.peer);
  if (f < 0) {
    if (frN >= LINK_FRIENDS) {  // shouldn't happen: checked before starting
      pair.fail();
      pairFailed();
      return;
    }
    f = frN++;
  }
  LinkFriend &x = fr[f];
  memset(&x, 0, sizeof(x));
  x.ver = LINK_REC_VER;
  x.pid = pair.peer;
  memcpy(x.mac, pairMac, 6);
  memcpy(x.key, pair.key, LINK_KEY);
  strncpy(x.name, pairName, LINK_NAME);
  x.pairedAt = x.seenAt = rtcEpoch();
  frRam[f] = pairRam;
  frSeen[f] = true;
  if (!pairRam) saveFriends();
  int i = nearOf(pair.peer);
  if (i >= 0) {
    near[i].fr = (int8_t)f;
    near[i].fstate = LFS_OK;
    near[i].pings = 0;  // unanswered pings with the old key no longer count
    near[i].pingAt = millis();
  }
  Serial.printf("link: friends with %s, code %04u%s\n", x.name, pair.code(), pairRam ? " (RAM only)" : "");
  pairRam = false;
}

static uint8_t pairAsk(uint64_t pid) {
  int i = nearOf(pid);
  if (!active || i < 0) return LINK_ASK_GONE;
  if (near[i].major != myMajor) return LINK_ASK_OLD;
  if (friendOf(pid) < 0 && frN >= LINK_FRIENDS) return LINK_ASK_FULL;
  uint8_t n[LINK_NONCE];
  newNonce(n);
  uint8_t r = pair.ask(pid, n, millis());
  if (r == LPA_BUSY) return r;
  memcpy(pairMac, near[i].mac, 6);
  pairName[0] = 0;
  setPeer(pairMac, nullptr);  // if it was a friend and the key was lost, start unencrypted
  if (near[i].fr >= 0) near[i].fstate = LFS_LOST;
  sendReliable(pairMac, pid, r == LPA_OK ? LT_PAIR_OK : LT_PAIR_REQ, pair.mine, LINK_NONCE);
  Serial.printf("link: %s\n", r == LPA_OK ? "accepting" : "asking to be friends");
  return r;
}

static bool pairAnswer(bool yes) {
  if (pair.st != LP_PROMPT) return true;
  lastTouch = millis();
  if (!yes) {
    pair.decline();
    sendMsg(pairMac, LT_PAIR_NO, nullptr, 0);
    return true;
  }
  if (friendOf(pair.peer) < 0 && frN >= LINK_FRIENDS) {  // el otro vera "lista llena", no "dijo que no"
    pair.decline();
    uint8_t b = LNAK_FULL;
    sendMsg(pairMac, LT_PAIR_NO, &b, 1);
    return false;
  }
  uint8_t n[LINK_NONCE];
  newNonce(n);
  if (pair.accept(n, millis())) sendReliable(pairMac, pair.peer, LT_PAIR_OK, pair.mine, LINK_NONCE);
  return true;  // false es solo "mi lista esta llena"
}

// from the page: the friend is saved (LINK PAIRTEST uses pairAsk/pairAnswer with pairRam)
uint8_t linkPairAsk(uint64_t pid) {
  pairRam = false;
  return pairAsk(pid);
}

bool linkPairAnswer(bool yes) {
  pairRam = false;
  return pairAnswer(yes);
}

const LinkPair &linkPairing() { return pair; }
int linkPairNearby() { return pair.st == LP_IDLE ? -1 : nearOf(pair.peer); }
const char *linkPairName() { return pairName; }
void linkPairClear() {
  if (!pair.busy()) pair.reset();
}

// ---------- receive ----------

static void onAcked(Out &o) {
  o.on = false;
  if (o.to != pair.peer) return;
  if (o.type == LT_PAIR_REQ || o.type == LT_PAIR_OK) pair.ackedMine();
  else if (o.type == LT_CARD && pair.onCardAcked()) pairDone();
}

static void handle(const RxItem &it, uint32_t now) {
  LinkHdr h;
  const uint8_t *b;
  if (linkDecode(it.data, it.len, h, b) != LINK_OK) return;  // not ours
  if (h.from == self) {
    if (!sameIdWarned) Serial.println("link: WARNING, another board with my player number (cloned save?)");
    sameIdWarned = true;
    return;
  }
  int i = nearOf(h.from);
  if (i < 0) {
    if (nearN >= LINK_NEARBY) {  // full: out goes the one not heard from the longest (not the one pairing)
      int viejo = -1;
      for (int k = 0; k < nearN; k++)
        if (near[k].pid != pair.peer && (viejo < 0 || near[k].heardAt < near[viejo].heardAt)) viejo = k;
      if (viejo < 0) return;
      dropNear(viejo);
    }
    i = nearN++;
    LinkPeer &n = near[i];
    memset(&n, 0, sizeof(n));
    n.pid = h.from;
    n.rssi = it.rssi;
    n.fr = (int8_t)friendOf(h.from);
    n.fstate = LFS_NONE;
  }
  LinkPeer &p = near[i];
  if (memcmp(p.mac, it.mac, 6)) {  // new MAC (another board with the same save, or the first time)
    if (p.mac[0] | p.mac[1] | p.mac[2]) esp_now_del_peer(p.mac);
    memcpy(p.mac, it.mac, 6);
    if (p.fstate != LFS_NONE) p.fstate = LFS_NONE;  // checked again
  }
  p.rssi = (int8_t)((3 * p.rssi + it.rssi) / 4);
  p.heardAt = now;
  p.major = h.major;
  p.minor = h.minor;
  if (h.type == LT_HELLO) {
    LinkHello hl;
    if (linkGetHello(b, h.len, hl)) {
      p.caps = hl.caps;
      p.species = hl.species;
      p.shiny = hl.shiny;
      p.level = hl.level;
    }
    return;
  }
  if (h.type == LT_BYE) {
    if (pair.busy() && pair.peer == p.pid) {  // se fue a medias: aqui tampoco sigue (una pregunta de 30 s
      if (pair.st == LP_PROMPT) pair.decline();  // de alguien que ya no esta; si volvia, codigos distintos)
      else {
        pair.fail();
        pairFailed();  // antes de dropNear: busca al otro en near
      }
    }
    dropNear(i);
    return;
  }
  if (h.major != myMajor) {  // we don't understand each other: just tell them
    if (h.type != LT_ACK && h.type != LT_NAK) sendNak(p.mac, h.seq, LNAK_VERSION);
    return;
  }
  // a friend asking to pair no longer has our key: it's answered unencrypted (the ACK too)
  if (h.type == LT_PAIR_REQ && p.fr >= 0 && p.fstate != LFS_LOST) {
    p.fstate = LFS_LOST;
    setPeer(p.mac, nullptr);
  }
  // what is going to be handled is confirmed (a repeat too: its ACK may have been lost). The name
  // (already encrypted) only if pairing with them or already friends: otherwise let them repeat it
  bool juego = h.type >= LT_GAME0 && h.type <= LT_GAME1 && p.fr >= 0 && gameFn;  // from a friend: encrypted
  bool conocido = h.type == LT_PAIR_REQ || h.type == LT_PAIR_OK || h.type == LT_PAIR_NO || juego ||
                  (h.type == LT_CARD && ((pair.peer == p.pid && (pair.st == LP_CARDS || pair.st == LP_DONE)) || p.fr >= 0));
  bool rep = false;
  if ((h.flags & LF_ACKREQ) && conocido) {
    rep = p.dd.dup(h.seq);
    sendAck(p.mac, h.seq);
    if (h.type == LT_PAIR_REQ || h.type == LT_PAIR_OK) pair.ackSent(now);
  }
  switch (h.type) {
    case LT_ACK:
      if (h.len >= 2)
        for (auto &o : outs)
          if (o.on && o.to == p.pid && o.seq == linkGet16(b)) onAcked(o);
      break;
    case LT_NAK:
      if (h.len >= 3) {
        Serial.printf("link: rejected (%u)\n", b[2]);
        for (auto &o : outs)
          if (o.on && o.to == p.pid && o.seq == linkGet16(b)) {
            o.on = false;
            if (o.to == pair.peer && pair.busy()) {
              pair.fail();
              pairFailed();
            }
          }
      }
      break;
    case LT_PAIR_REQ: {
      if (rep || h.len < LINK_NONCE) break;
      uint8_t r = pair.onReq(p.pid, b, now);
      if (r == LPQ_BUSY) {
        uint8_t why = LNAK_BUSY;
        sendMsg(p.mac, LT_PAIR_NO, &why, 1);
      } else if (r == LPQ_PROMPT) {
        memcpy(pairMac, p.mac, 6);
        pairName[0] = 0;
        Serial.println("link: another board wants to be friends (asking on screen)");
      }
      break;
    }
    case LT_PAIR_OK:
      if (!rep && h.len >= LINK_NONCE && pair.onOk(p.pid, b, now)) Serial.println("link: the other said yes");
      break;
    case LT_PAIR_NO:
      if (!rep && pair.onNo(p.pid, h.len >= 1 ? b[0] : 0)) Serial.println("link: the other said no");
      break;
    case LT_CARD:
      if (rep || pair.peer != p.pid || pair.st != LP_CARDS) break;
      {
        uint16_t n = h.len < LINK_NAME ? h.len : LINK_NAME, k = 0;
        for (uint16_t j = 0; j < n; j++)
          if (b[j] >= 0x20 && b[j] < 0x7F) pairName[k++] = (char)b[j];  // printable ASCII only
        pairName[k] = 0;
      }
      if (pair.onCard()) pairDone();
      break;
    case LT_PING:  // friends only (encrypted: if it arrives, we have the same key)
      if (p.fr < 0 || h.len < LINK_PING_MIN) break;
      {
        uint8_t r[7];
        memcpy(r, b, 4);
        linkPut16(r + 4, h.len);
        r[6] = linkCheckPing(b, h.len, h.seq) ? 1 : 0;
        sendMsg(p.mac, LT_PONG, r, 7);
      }
      break;
    case LT_PONG:
      if (p.fr < 0 || h.len < 7) break;
      if (p.fstate != LFS_OK) Serial.printf("link: %s answers encrypted\n", fr[p.fr].name);
      p.fstate = LFS_OK;
      p.pings = 0;
      frSeen[p.fr] = true;
      if (memcmp(fr[p.fr].mac, p.mac, 6)) memcpy(fr[p.fr].mac, p.mac, 6);  // saved on exit
      if (pt.waiting && pt.fi == p.fr && linkGet32(b) == pt.at) {
        uint32_t rtt = millis() - pt.at;
        pt.waiting = false;
        pt.got++;
        if (!b[6] || linkGet16(b + 4) != pt.len) pt.bad++;
        if (!pt.rttMin || rtt < pt.rttMin) pt.rttMin = rtt;
        if (rtt > pt.rttMax) pt.rttMax = rtt;
        pt.rttSum += rtt;
      }
      break;
    default:
      if (juego) {  // to the games (friend_play.ino); a repeat already has its ACK
        if (!rep) gameFn((uint8_t)p.fr, h.type, b, h.len);
        break;
      }
      // aun cambiando nombres con el (su ACK de mi CARD se perdio): ni ACK ni NAK, que lo repita y llegue
      // ya de amigo. Con el NAK el otro tiraba su buzon y no lo volvia a mandar: "先见面" recien vistos
      if (pair.peer == p.pid && pair.st == LP_CARDS) break;
      // tipos de una version menor nueva, o un juego de quien no es amigo: no se hacen
      if ((h.flags & LF_ACKREQ) || (h.type >= LT_GAME0 && h.type <= LT_GAME1)) sendNak(p.mac, h.seq, LNAK_TYPE);
      break;
  }
}

// ---------- the loop ----------

static void sendPing(LinkPeer &p, uint16_t len) {
  uint8_t b[LINK_BODY_MAX];
  if (len < LINK_PING_MIN) len = LINK_PING_MIN;
  if (len > LINK_BODY_MAX) len = LINK_BODY_MAX;
  uint16_t seq = seqNext;  // the one it will carry (the padding depends on it)
  uint32_t t0 = millis();
  linkFillPing(b, len, seq, t0);
  sendMsg(p.mac, LT_PING, b, len);
  p.pingAt = t0;
  pt.at = t0;
}

static void pingTestTick(uint32_t now) {
  if (!pt.n) return;
  if (pt.waiting && (int32_t)(now - pt.at) < 300) return;
  pt.waiting = false;
  int i = -1;
  for (int k = 0; k < nearN; k++)
    if (near[k].fr == pt.fi) i = k;
  if (pt.sent >= pt.n || i < 0) {
    uint16_t lost = pt.sent - pt.got;
    Serial.printf("link: ping %u sent, %u returned, %u lost (%u%%), %u bad; round trip %lu-%lu ms (avg %lu); signal %d dBm\n",
                  pt.sent, pt.got, lost, pt.sent ? (unsigned)(lost * 100 / pt.sent) : 0, pt.bad,
                  (unsigned long)pt.rttMin, (unsigned long)pt.rttMax, (unsigned long)(pt.got ? pt.rttSum / pt.got : 0),
                  i >= 0 ? near[i].rssi : 0);
    Serial.println("DONE");
    pt.n = 0;
    return;
  }
  sendPing(near[i], pt.len);
  pt.sent++;
  pt.waiting = true;
}

void linkLoop(uint32_t now) {
  if (!active) return;
  RxItem it;
  for (int k = 0; k < LINK_RXQ && xQueueReceive(rxQ, &it, 0) == pdTRUE; k++) handle(it, now);
  // here I am
  if ((int32_t)(now - helloAt) >= 0) {
    uint8_t b[LINK_HELLO_LEN];
    me.caps = FRIEND_CAPS;
    linkPutHello(b, me);
    sendMsg(BCAST, LT_HELLO, b, LINK_HELLO_LEN);
    helloAt = now + LINK_HELLO_MS + random(100);
  }
  // resend whatever has no ACK
  for (auto &o : outs) {
    if (!o.on || (int32_t)(now - o.next) < 0) continue;
    if (o.tries >= o.maxTries) {
      o.on = false;
      Serial.printf("link: no answer (type %02X)\n", o.type);
      if (o.to == pair.peer && pair.busy()) {
        pair.fail();
        pairFailed();
      }
      continue;
    }
    o.tries++;
    o.buf[5] |= LF_RESEND;
    rawSend(o.mac, o.buf, o.len);
    o.next = now + LINK_RETRY_MS;
  }
  // pairing: deadlines and switching to encryption
  uint8_t was = pair.tick(now);
  if (was == LP_PROMPT) sendMsg(pairMac, LT_PAIR_NO, nullptr, 0);
  else if (was != LP_IDLE) pairFailed();
  if (pair.readyToEncrypt(now)) {
    setPeer(pairMac, pair.key);
    const uint8_t n = sizeof(OWNER_NAME) - 1;  // config.h: 16 at most (LINK_NAME)
    sendReliable(pairMac, pair.peer, LT_CARD, (const uint8_t *)OWNER_NAME, n);
    Serial.printf("link: key set, code %04u\n", pair.code());
  }
  // those that left; arriving friends are checked (do they still have our key?)
  for (int k = nearN - 1; k >= 0; k--) {
    LinkPeer &p = near[k];
    if ((int32_t)(now - p.heardAt) > (int32_t)LINK_GONE_MS && !(pair.busy() && pair.peer == p.pid)) {
      dropNear(k);
      continue;
    }
    if (p.fr < 0 || p.major != myMajor || p.fstate == LFS_LOST) continue;
    if (pair.busy() && pair.peer == p.pid) continue;
    if (p.fstate == LFS_NONE) {
      setPeer(p.mac, fr[p.fr].key);
      p.fstate = LFS_CHECKING;
      p.pings = 0;
      p.pingAt = now - LINK_CHECK_MS;
    }
    // checking: every LINK_CHECK_MS; already OK: every LINK_KEEP_MS (the PONG also counts as "still
    // here", in case the HELLOs of an encrypted pair don't arrive)
    if ((int32_t)(now - p.pingAt) >= (p.fstate == LFS_OK ? LINK_KEEP_MS : LINK_CHECK_MS)) {
      if (p.pings >= LINK_CHECKS) {  // doesn't understand our key: must pair again
        p.fstate = LFS_LOST;
        setPeer(p.mac, nullptr);
        Serial.printf("link: %s not answering encrypted (pair again)\n", fr[p.fr].name);
        continue;
      }
      if (pt.n) {
        p.pingAt = now;  // the ping test already asks
      } else {
        sendPing(p, LINK_PING_MIN);
        p.pings++;
      }
    }
  }
  pingTestTick(now);
  // the page untouched for a while (and nothing half done): it closes itself. Signed: `now` was read at
  // the start of the pass and linkStart/linkTouch may have set lastTouch a little later
  if ((int32_t)(now - lastTouch) > (int32_t)idleMax && !pair.busy() && !pt.n) {
    Serial.println("link: closing (unused)");
    linkStop();
  }
}

// ---------- for the page ----------

uint8_t linkNearbyCount() { return nearN; }
const LinkPeer &linkNearby(uint8_t i) { return near[i]; }
bool linkPeerSameMajor(const LinkPeer &p) { return p.major == myMajor; }
uint8_t linkFriendCount() { return frN; }
void linkFriendsLoad() {
  if (!active) loadFriends();
}
const LinkFriend &linkFriendAt(uint8_t i) { return fr[i]; }
bool linkFriendRam(uint8_t i) { return i < frN && frRam[i]; }

bool linkForgetAll() {
  if (active) return false;  // Meet would save them again on closing
  Preferences p;
  if (!p.begin("link", false)) return false;
  bool ok = true;
  for (uint8_t i = 0; i < LINK_FRIENDS; i++) {
    char k[4];
    frKey(i, k);
    if (p.isKey(k)) ok &= p.remove(k);
  }
  p.end();
  loadFriends();
  return ok;
}

bool linkForget(uint8_t i) {
  if (i >= frN) return false;
  bool ram = frRam[i];
  for (int k = 0; k < nearN; k++) {
    if (near[k].fr == i) {
      near[k].fr = -1;
      near[k].fstate = LFS_NONE;
      setPeer(near[k].mac, nullptr);
    } else if (near[k].fr > i) {
      near[k].fr--;
    }
  }
  for (uint8_t k = i; k + 1 < frN; k++) {
    fr[k] = fr[k + 1];
    frRam[k] = frRam[k + 1];
    frSeen[k] = frSeen[k + 1];
  }
  frN--;
  if (!ram) saveFriends();
  return true;
}

// ---------- games with a friend ----------

void linkSetGameHandler(LinkGameFn fn) { gameFn = fn; }

int linkFriendNearby(uint8_t fi) {
  for (int k = 0; k < nearN; k++)
    if (near[k].fr == (int8_t)fi && near[k].fstate == LFS_OK && near[k].major == myMajor) return k;
  return -1;
}

bool linkSendGame(uint8_t fi, uint8_t type, const uint8_t *body, uint16_t len, bool reliable) {
  int k = active ? linkFriendNearby(fi) : -1;
  if (k < 0 || type < LT_GAME0 || type > LT_GAME1) return false;
  return reliable ? sendReliable(near[k].mac, near[k].pid, type, body, len) : sendMsg(near[k].mac, type, body, len);
}

bool linkFriendTakeDay(uint8_t fi, uint8_t what) {
  if (fi >= frN) return false;
  uint32_t e = rtcEpoch();
  uint16_t hoy = (uint16_t)(e / 86400);
  if (!e) return false;  // without the time we don't know what day it is
  uint16_t &d = what == LDAY_PLAY ? fr[fi].playDay : fr[fi].photoDay;
  if (d == hoy) return false;
  d = hoy;
  frSeen[fi] = true;  // saved on exit (with its last time)
  return true;
}

// ---------- tests ----------

void linkInfo() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);  // the factory one (WiFi.macAddress doesn't work with the radio off)
  char ms[18];
  macStr(mac, ms);
  Serial.printf("link: %s, version %u.%u, channel %u, me %08lX%08lX (%s), queue dropped %lu\n",
                active ? "active" : "stopped", myMajor, myMinor, LINK_CHANNEL, (unsigned long)(self >> 32),
                (unsigned long)self, ms, (unsigned long)rxDrops);
  for (int k = 0; k < nearN; k++) {
    const LinkPeer &p = near[k];
    static const char *const FS[] = { "-", "checking", "OK", "no key" };
    macStr(p.mac, ms);
    Serial.printf("  near %08lX %s v%u.%u %d dBm%s %lu ms ago #%d%s %s%s\n", (unsigned long)(p.pid >> 32), ms,
                  p.major, p.minor, p.rssi, linkPeerNear(p) ? "" : " (far)", (unsigned long)(millis() - p.heardAt),
                  p.species, p.shiny ? "*" : "", p.fr >= 0 ? "friend " : "", p.fr >= 0 ? FS[p.fstate] : "");
  }
  for (int k = 0; k < frN; k++) {
    macStr(fr[k].mac, ms);
    Serial.printf("  friend %d: %s %08lX %s%s\n", k, fr[k].name, (unsigned long)(fr[k].pid >> 32), ms,
                  frRam[k] ? " (RAM only)" : "");
  }
  if (pair.st != LP_IDLE) {
    static const char *const ST[] = { "-", "requesting", "asking", "key", "names", "done", "failed", "said no" };
    Serial.printf("  pairing: %s with %08lX, code %04u\n", ST[pair.st], (unsigned long)(pair.peer >> 32),
                  pair.st >= LP_KEYING ? pair.code() : 0);
  }
}

bool linkPairTest() {
  if (!active) return false;
  if (pair.st == LP_PROMPT) {  // the other already asked: accept
    pairRam = true;
    pairAnswer(true);
    return true;
  }
  int best = -1;
  for (int k = 0; k < nearN; k++)
    if (near[k].fr < 0 && near[k].major == myMajor && (best < 0 || near[k].rssi > near[best].rssi)) best = k;
  if (best < 0) return false;
  pairRam = true;
  uint8_t r = pairAsk(near[best].pid);
  return r == LPA_REQ || r == LPA_OK;
}

bool linkPingTest(uint16_t n, uint16_t len) {
  if (!active) return false;
  for (int k = 0; k < nearN; k++)
    if (near[k].fr >= 0 && near[k].fstate == LFS_OK) {
      pt = {};
      pt.n = n;
      pt.len = len < LINK_PING_MIN ? LINK_PING_MIN : len > LINK_BODY_MAX ? LINK_BODY_MAX : len;
      pt.fi = near[k].fr;
      lastTouch = millis();
      return true;
    }
  return false;
}

void linkSetVersion(uint8_t major, uint8_t minor) {
  myMajor = major;
  myMinor = minor;
  for (int k = 0; k < nearN; k++) near[k].fstate = LFS_NONE;  // checked again with the new version
}
