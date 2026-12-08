#pragma once
#include <stdint.h>
#include <stddef.h>

// Games with a friend (friend_play.ino) over the Meet link (link.h): the messages and the
// rules that don't need the board, so they can be tested on the PC. They are encrypted and only between friends
// who can hear each other; types 0x20.. of linkproto.h. None of this gives points.
//
// Whoever starts something (a race, a gym) is in charge: draws and computes, and the other
// only shows what it receives. That way both screens see the same thing.

// what each board can do (HELLO.caps): so one can be ahead of the other
enum : uint32_t {
  CAP_LINK = 1u << 0, CAP_PLAY = 1u << 1, CAP_GIFT = 1u << 2, CAP_RACE = 1u << 3, CAP_GYM = 1u << 4,
  CAP_MAIL = 1u << 5,  // long-distance mail (mail.h): when they meet they tell each other their mailbox
  CAP_TRADE = 1u << 6, // trading one from the farm (TradeTx)
};
#define FRIEND_CAPS (CAP_LINK | CAP_PLAY | CAP_GIFT | CAP_RACE | CAP_GYM | CAP_MAIL | CAP_TRADE)

enum : uint8_t {
  FM_DEX = 0x20,         // what I've raised (the pokedex as bits): for their "seen by a friend"
  FM_PLAY = 0x21,        // let's play together (both to the play screen)
  FM_TAP = 0x22,         // a tap on my companion while playing: two at once = high five
  FM_GIFT = 0x23,        // I'm giving you this (txid, item)
  FM_GIFT_ANS = 0x24,    // I take it / no
  FM_INVITE = 0x25,      // coming? (race or gym)
  FM_INVITE_ANS = 0x26,  // yes (with my companion as athlete) / no
  FM_RACE = 0x27,        // the race, already decided
  FM_ROUND = 0x28,       // one gym event, already decided
  FM_GYM_END = 0x29,     // how the gym ended
  FM_CANCEL = 0x2A,      // I'm quitting (whoever invited left)
  FM_MAILBOX = 0x2B,     // my mailbox for long-distance mail (url, name and key; mailbox.h)
  FM_TRADE = 0x2C,       // trade: I'm giving you this one (txid, I start or I answer, and its whole record)
  FM_TRADE_OK = 0x2D,    // yes to the pair (txid and both species)
  FM_TRADE_DONE = 0x2E,  // yours is already saved on my farm
  FM_TRADE_NO = 0x2F,    // no, or I'm quitting (txid and why: FT_*)
};
enum : uint8_t { FK_RACE = 1, FK_GYM = 2 };
enum : uint8_t { FW_OK = 0, FW_NO, FW_BUSY, FW_CANT };  // answer to an invitation

#define FRIEND_TAP_MS 1000UL     // high five: both taps less than this apart
#define FRIEND_ASK_MS 30000UL    // how long to wait for the other to answer (gift, invitation)
#define FRIEND_PLAY_MS 18000UL   // how long playing together lasts (three 6 s games: run, ball, dance)
#define FRIEND_TRADE_MS 60000UL  // trade: how long the offerer waits for the other to choose, and then for both yeses
#define FRIEND_TRADE_PICK_MS 55000UL  // the chooser, a bit less: so their offer arrives before the other gives up
#define FRIEND_TRADE_COMMIT_MS 10000UL  // with both yeses: time to save and say so (even if the deadline passes)
#define FRIEND_TRADE_RESEND_MS 1000UL   // with my yes and not finished: it's repeated (in case it's lost)

// a companion as athlete (sport.h Athlete) and how it looks
struct FAthlete {
  int16_t dex = 0;
  uint8_t gA = 100, gD = 100, gS = 100, tA = 0, tD = 0, tS = 0;
  uint8_t mega = 0, shiny = 0;
};
#define F_ATH_LEN 10

struct FInvite {
  uint8_t kind = 0;  // FK_*
  uint8_t a = 0;     // race: the event; gym: the region
  uint8_t b = 0;     // gym: 0..7 (8 = the league)
};
#define F_INVITE_LEN 3

struct FInviteAns {
  uint8_t kind = 0, answer = FW_NO;
  FAthlete ath;  // with FW_OK
};
#define F_INVITE_ANS_LEN (2 + F_ATH_LEN)

struct FRace {  // in the inviter's order: 0 them, 1 the invitee, 2 the rival
  uint8_t ev = 0;
  int16_t dex[3] = { 0, 0, 0 };
  uint8_t shiny[3] = { 0, 0, 0 };
  float marks[3] = { 0, 0, 0 };
};
#define F_RACE_LEN 22

struct FRound {  // one gym event: the team (both friends) against the leader
  uint8_t round = 0, ev = 0, wins = 0, lost = 0;  // score before this event
  uint8_t league = 0, member = 0;                 // league: 0..4 who is challenged; gym: 0
  uint8_t region = 0, gym = 0;                    // gym 8 = the league
  int16_t mineDex = 0, foeDex = 0;
  uint8_t mineShiny = 0, mineHelper = 0;          // mineHelper: done by the invitee's companion
  float marks[2] = { 0, 0 };                      // 0 the team, 1 the leader
};
#define F_ROUND_LEN 22

struct FGymEnd {
  uint8_t won = 0, region = 0, gym = 0, member = 0;
};
#define F_GYM_END_LEN 4

size_t fPutAth(uint8_t *b, const FAthlete &a);
bool fGetAth(const uint8_t *b, size_t n, FAthlete &a);
size_t fPutInvite(uint8_t *b, const FInvite &v);
bool fGetInvite(const uint8_t *b, size_t n, FInvite &v);
size_t fPutInviteAns(uint8_t *b, const FInviteAns &v);
bool fGetInviteAns(const uint8_t *b, size_t n, FInviteAns &v);
size_t fPutRace(uint8_t *b, const FRace &r);
bool fGetRace(const uint8_t *b, size_t n, FRace &r);
size_t fPutRound(uint8_t *b, const FRound &r);
bool fGetRound(const uint8_t *b, size_t n, FRound &r);
size_t fPutGymEnd(uint8_t *b, const FGymEnd &e);
bool fGetGymEnd(const uint8_t *b, size_t n, FGymEnd &e);
size_t fPutGift(uint8_t *b, uint32_t tx, uint8_t item);  // 5 bytes (and the answer: tx, yes/no)
bool fGetGift(const uint8_t *b, size_t n, uint32_t &tx, uint8_t &item);

// high five: each board notes its own tap and the other's (when it arrives); if they are less than
// FRIEND_TAP_MS apart, it's a high five (once per pair of taps)
struct HiFive {
  uint32_t mine = 0, theirs = 0;
  bool haveMine = false, haveTheirs = false;
  bool tapMine(uint32_t now);    // true: just high-fived
  bool tapTheirs(uint32_t now);
  void reset() { haveMine = haveTheirs = false; }
 private:
  bool check();
};

// gifts: the giver takes it out of the bag when offering (so it isn't used meanwhile) and
// gets it back if told no or nobody answers; the receiver notes the txids already taken so
// it doesn't take it twice if the answer was lost and the other repeats
struct GiftOut {
  bool on = false;
  uint32_t tx = 0, until = 0;
  uint8_t item = 0;
  void start(uint32_t t, uint8_t it, uint32_t now) { on = true; tx = t; item = it; until = now + FRIEND_ASK_MS; }
  // the answer arrives: true if it was ours (if it says no, the caller returns the item)
  bool answer(uint32_t t) { if (!on || t != tx) return false; on = false; return true; }
  bool expired(uint32_t now) const { return on && (int32_t)(now - until) >= 0; }
};
#define GIFT_SEEN 8
struct GiftSeen {
  uint32_t tx[GIFT_SEEN] = {};
  uint8_t n = 0, pos = 0;
  bool seen(uint32_t t) const;
  void add(uint32_t t);
};

// ---------- trading one from the farm ----------
// Each one offers one from their farm (its whole record goes in the offer) and both say yes. None
// is ever lost: the worst that can happen (a message that doesn't arrive, one that leaves or reboots)
// is that both end up with a copy. That's why each board:
//   1. saves theirs (the incoming one) only with my yes and theirs (a DONE from them is also their yes),
//   2. says DONE ("yours is now safe on my farm"),
//   3. and only with their DONE removes mine. Saving always comes before removing.
// My yes is repeated every FRIEND_TRADE_RESEND_MS until their DONE, and a repeated yes for a trade
// already saved is answered with DONE again (mine may have been lost).
enum : uint8_t { FT_NO = 0, FT_HAVE, FT_SAME, FT_NONE, FT_BUSY, FT_GONE };  // why not (FM_TRADE_NO)
#define FT_OK 0xFF  // TradeIO::canTrade: allowed
enum : uint8_t { TR_IDLE = 0, TR_ASKED, TR_PICK, TR_PAIR, TR_END };
// what the trade tells the screen (Trade::rx and Trade::loop)
enum : uint8_t { TE_NONE = 0, TE_OFFER_IN, TE_PAIR, TE_REPICK, TE_NO, TE_FAIL, TE_DONE };
#define F_TRADE_REC_MAX 96  // the record (PetRec, 64 bytes today) fits easily
#define F_TRADE_HDR 7       // txid, who (0 I start / 1 I answer), species

size_t fPutTrade(uint8_t *b, uint32_t tx, uint8_t answer, int16_t dex, const uint8_t *rec, uint8_t len);
bool fGetTrade(const uint8_t *b, size_t n, uint32_t &tx, uint8_t &answer, int16_t &dex, const uint8_t *&rec,
               uint8_t &len);

// what the board does (in the tests, a fake one)
struct TradeIO {
  virtual bool send(uint8_t type, const uint8_t *b, uint16_t n) = 0;
  virtual bool farmHas(int16_t dex) = 0;
  virtual uint8_t canTrade() = 0;                               // FT_OK, or the FT_* for why not (when asked)
  virtual bool store(const uint8_t *rec, uint8_t len) = 0;      // theirs, into my farm
  virtual bool remove(int16_t dex) = 0;                         // mine, out of my farm
  virtual ~TradeIO() {}
};

struct Trade {
  uint8_t st = TR_IDLE;
  uint32_t tx = 0, until = 0, resendAt = 0;
  bool host = false;                       // I started
  int16_t mine = 0, theirs = 0;            // the two species
  uint8_t mineRec[F_TRADE_REC_MAX], mineLen = 0, theirRec[F_TRADE_REC_MAX], theirLen = 0;
  bool iOk = false, theyOk = false, stored = false, gotDone = false, removed = false;
  uint8_t why = FT_NO;                     // with TE_NO / TE_FAIL / TE_REPICK
  int16_t blocked[4] = { 0, 0, 0, 0 };     // the ones they said they already have (so they aren't picked again)
  GiftSeen done;                           // txids already saved (to a repeated yes: DONE again)

  bool active() const { return st != TR_IDLE && st != TR_END; }
  bool isBlocked(int16_t dex) const;
  // the player
  bool offer(TradeIO &io, uint32_t t, int16_t dex, const uint8_t *rec, uint8_t len, uint32_t now);  // I start
  bool pick(TradeIO &io, int16_t dex, const uint8_t *rec, uint8_t len, uint32_t now);              // I answer
  bool confirm(TradeIO &io, uint32_t now);                                                         // yes
  void cancel(TradeIO &io, uint8_t reason);  // no, or I'm leaving (before saving; after that it can't be done)
  void reset();  // back to zero, except the txids already saved
  // what arrives (FM_TRADE*) and each loop pass; they return a TE_*
  uint8_t rx(TradeIO &io, uint8_t type, const uint8_t *b, uint16_t n, uint32_t now);
  uint8_t loop(TradeIO &io, uint32_t now);

 private:
  void sendNo(TradeIO &io, uint32_t t, uint8_t reason);
  void sendOk(TradeIO &io);
  void sendDone(TradeIO &io, uint32_t t);
  uint8_t commit(TradeIO &io, uint32_t now);  // save / remove whatever is due
};
