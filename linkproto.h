#pragma once
#include <stdint.h>
#include <stddef.h>

// Link between two boards (the Meet page): message format, version rules,
// duplicates, pairing key and its state machine. No hardware, so it can be
// tested on the PC; the radio (ESP-NOW) is in link.cpp.
//
// A message = header of LINK_HDR bytes + body, all little-endian, at most
// LINK_PKT_MAX bytes (what fits in an ESP-NOW v1 packet, which a v2 also reads):
//   0  "TP"           2  major version   3  minor version   4  type   5  flags
//   6  number (seq)   8  sending player (8 bytes)    16  body length   18  body
// Different major version: they don't understand each other (the page says "needs update"). Different minor: they do; whatever
// one doesn't know it rejects with LT_NAK, and the HELLO says what each can do (caps).

#define LINK_VER_MAJOR 1
#define LINK_VER_MINOR 1  // 1: games with friends (friendmsg.h)
#define LINK_PKT_MAX 250
#define LINK_HDR 18
#define LINK_BODY_MAX (LINK_PKT_MAX - LINK_HDR)
#define LINK_NONCE 16
#define LINK_KEY 16
#define LINK_NAME 16  // the owner's name (OWNER_NAME: 16 bytes at most)
#define LINK_CAPS 0x00000001u  // bit 0: the link (pair, ping). Games will add bits

enum : uint8_t {
  LT_HELLO = 0x01,     // broadcast: here I am (no name: only the player number and the companion)
  LT_PAIR_REQ = 0x02,  // my kid said yes: my half of the secret
  LT_PAIR_OK = 0x03,   // the other too: their half
  LT_PAIR_NO = 0x04,   // no (or I can't right now)
  LT_CARD = 0x05,      // already encrypted: the owner's name (proves both have the same key)
  LT_PING = 0x06,      // encrypted: do you still have our key? (and range tests)
  LT_PONG = 0x07,
  LT_ACK = 0x10,       // received (for those carrying LF_ACKREQ)
  LT_NAK = 0x11,       // I won't do it (LNAK_*)
  LT_GAME0 = 0x20,     // 0x20..0x7E: for games (none yet)
  LT_GAME1 = 0x7E,
  LT_BYE = 0x7F,       // broadcast: I'm leaving (closing the page)
};
enum : uint8_t { LF_ACKREQ = 1, LF_RESEND = 2 };
enum : uint8_t { LNAK_TYPE = 1, LNAK_BUSY = 2, LNAK_VERSION = 3, LNAK_FULL = 4 };  // FULL: su lista de amigos, llena

struct LinkHdr {
  uint8_t major = LINK_VER_MAJOR, minor = LINK_VER_MINOR, type = 0, flags = 0;
  uint16_t seq = 0, len = 0;
  uint64_t from = 0;  // player number (random, goes with the save: see link.cpp)
};
enum LinkErr : uint8_t { LINK_OK = 0, LINK_SHORT, LINK_MAGIC, LINK_LEN };

// whole message into out (h.len = body length). 0 if it doesn't fit or the body is too long
size_t linkEncode(uint8_t *out, size_t cap, const LinkHdr &h, const uint8_t *body);
// body points inside in (h.len bytes). Extra bytes at the end are ignored
LinkErr linkDecode(const uint8_t *in, size_t n, LinkHdr &h, const uint8_t *&body);

// bodies
struct LinkHello {
  uint32_t caps = LINK_CAPS;
  int16_t species = 0;  // the companion (0 = egg or none)
  uint8_t shiny = 0;
  uint16_t level = 0;
};
#define LINK_HELLO_LEN 9
size_t linkPutHello(uint8_t *b, const LinkHello &h);
bool linkGetHello(const uint8_t *b, size_t n, LinkHello &h);  // a longer one (newer minor version) is fine

// ping: send time and checkable padding (to see they arrive whole); the pong returns
// the time, how much arrived and whether the padding was correct
#define LINK_PING_MIN 4
void linkFillPing(uint8_t *b, uint16_t len, uint16_t seq, uint32_t t0);
bool linkCheckPing(const uint8_t *b, uint16_t len, uint16_t seq);

void linkPut16(uint8_t *p, uint16_t v);
void linkPut32(uint8_t *p, uint32_t v);
void linkPut64(uint8_t *p, uint64_t v);
uint16_t linkGet16(const uint8_t *p);
uint32_t linkGet32(const uint8_t *p);
uint64_t linkGet64(const uint8_t *p);

// the last LINK_DEDUPE numbers seen from a board: a resend (the ACK was lost) is
// confirmed again but not processed again
#define LINK_DEDUPE 16
struct LinkDedupe {
  uint16_t seen[LINK_DEDUPE];
  uint8_t n = 0, pos = 0;
  bool dup(uint16_t seq);  // true if it was already there; if not, notes it
  void reset() { n = pos = 0; }
};

// SHA-256 (for the key; small and library-free, the same on the board and on the PC)
void linkSha256(const uint8_t *d, size_t n, uint8_t out[32]);
// the pair's key: the same on both boards (sorted by player number)
void linkDeriveKey(uint64_t a, const uint8_t na[LINK_NONCE], uint64_t b, const uint8_t nb[LINK_NONCE],
                   uint8_t key[LINK_KEY]);
uint16_t linkPairCode(const uint8_t key[LINK_KEY]);  // 0..9999: shown on both screens

// ---------- pairing ----------
// A says yes to B: REQ (A's half). B asks its kid; if yes: OK (B's half). Both
// now have the key (and the code on screen). If both said yes at once, both
// REQs count as OK. Each switches to encrypting once its last unencrypted message has an ACK and
// it has gone LINK_SETTLE_MS without having to answer one from the other (if an ACK was lost, the other
// repeats unencrypted and is still understood). Once encrypted, each sends its name (LT_CARD):
// done when the other's arrives and its own has an ACK. That way they know the key is the same.
enum : uint8_t { LP_IDLE = 0, LP_ASKING, LP_PROMPT, LP_KEYING, LP_CARDS, LP_DONE, LP_FAILED, LP_DECLINED };
enum : uint8_t { LPQ_PROMPT = 0, LPQ_BOTH, LPQ_AGAIN, LPQ_BUSY };  // what to do with a REQ
enum : uint8_t { LPA_REQ = 0, LPA_OK, LPA_BUSY };                  // what to send after saying yes
#define LINK_ASK_MS 30000UL    // how long to wait for the other kid to answer
#define LINK_SETTLE_MS 400UL
#define LINK_CARDS_MS 6000UL   // from having the key to finishing

struct LinkPair {
  uint8_t st = LP_IDLE;
  uint64_t self = 0, peer = 0;
  uint8_t mine[LINK_NONCE] = {}, theirs[LINK_NONCE] = {}, key[LINK_KEY] = {};
  bool haveTheirs = false, myAcked = false, cardIn = false, cardAcked = false, answered = false;
  bool noFull = false;  // LP_DECLINED porque su lista de amigos esta llena
  uint32_t until = 0, lastAckAt = 0;

  bool busy() const { return st == LP_ASKING || st == LP_PROMPT || st == LP_KEYING || st == LP_CARDS; }
  void reset();
  // my kid said yes to p: LPA_REQ (send REQ with mine), LPA_OK (they had already asked me:
  // send OK with mine) or LPA_BUSY (busy with another)
  uint8_t ask(uint64_t p, const uint8_t nonce[LINK_NONCE], uint32_t now);
  uint8_t onReq(uint64_t p, const uint8_t nonce[LINK_NONCE], uint32_t now);  // LPQ_*
  bool accept(const uint8_t nonce[LINK_NONCE], uint32_t now);                // a la pregunta: mandar OK
  bool decline();                                                            // mandar NO
  bool onOk(uint64_t p, const uint8_t nonce[LINK_NONCE], uint32_t now);      // false: repetido o no venia a cuento
  // why: LNAK_BUSY (ocupado con otro: no salio, LP_FAILED) o LNAK_FULL (lista llena: noFull); lo demas, dijo que no
  bool onNo(uint64_t p, uint8_t why = 0);
  void ackedMine() { if (st == LP_ASKING || st == LP_KEYING) myAcked = true; }
  void ackSent(uint32_t now) { lastAckAt = now; answered = true; }  // I answered an unencrypted one of theirs
  bool readyToEncrypt(uint32_t now);  // KEYING -> CARDS: set the key and send CARD
  bool onCard();                      // true if it just finished
  bool onCardAcked();
  // something expired: the state that expired (LP_PROMPT: send NO; the rest end in LP_FAILED), or LP_IDLE
  uint8_t tick(uint32_t now);
  void fail() { if (busy()) st = LP_FAILED; }
  uint16_t code() const { return linkPairCode(key); }

 private:
  void makeKey();
  bool doneCheck();
};
