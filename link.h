#pragma once
#include <Arduino.h>
#include "linkproto.h"

// Link between two boards over ESP-NOW (the format and pairing are in linkproto.h).
// Only while the Meet page is open (or the LINK ON console command): it takes the radio
// (netRadioTake: home Wi-Fi, Stack-chan and the phone server stop), fixed channel
// LINK_CHANNEL, and gives it back on close. Without USB there's no light sleep meanwhile either.
//
// Who is who: a random player number (8 bytes) in NVS "link", which goes in the
// daily backup. It belongs to the save, not the board: if the save moves to another board (as on
// 15-11-2026), friends still recognise it. The MAC is only "where it is now".
// Friends (at most LINK_FRIENDS) store their number, their last MAC, the owner's name and
// the pair's key; with it ESP-NOW encrypts everything that goes from one to the other (HELLOs, to
// everyone, go unencrypted and without a name).

#define LINK_CHANNEL 1
#define LINK_FRIENDS 4
#define LINK_NEARBY 6
#define LINK_NEAR_RSSI (-70)  // weaker: "too far" (doesn't pair). Tune with LINK PING on the boards
#define LINK_GONE_MS 3000UL   // nothing heard from a board: it left
#define LINK_IDLE_MS (3UL * 60 * 1000)  // the page closes itself when left untouched

// state of a friend that is nearby: does it still understand our key?
enum : uint8_t { LFS_NONE = 0, LFS_CHECKING, LFS_OK, LFS_LOST };
// linkPairAsk: besides LPA_* (linkproto.h)
enum : uint8_t { LINK_ASK_FULL = 10, LINK_ASK_GONE, LINK_ASK_OLD };

struct LinkPeer {  // a board heard right now
  uint64_t pid;
  uint8_t mac[6];
  int8_t rssi;  // average of the latest
  uint8_t major, minor;
  uint32_t caps;
  int16_t species;
  uint8_t shiny;
  uint16_t level;
  uint32_t heardAt;  // millis
  int8_t fr;         // index into friends, -1 = not a friend
  uint8_t fstate;    // LFS_*
  uint8_t pings;     // check pings without an answer
  uint32_t pingAt;
  LinkDedupe dd;
};

struct LinkFriend {  // NVS "link"/"f0".."f3"
  uint8_t ver;
  uint8_t mac[6];
  uint8_t key[LINK_KEY];
  char name[LINK_NAME + 1];
  uint64_t pid;
  uint32_t pairedAt, seenAt;  // local time (wall epoch); 0 = unknown
  uint16_t playDay, photoDay; // v2: last day (epoch/86400) they played together / took the photo
};
enum : uint8_t { LDAY_PLAY = 0, LDAY_PHOTO };

bool linkStart(uint32_t idleMs = LINK_IDLE_MS);  // false: couldn't (no radio)
void linkStop();
bool linkActive();
void linkLoop(uint32_t now);  // every pass of the main loop
void linkSetSelf(int16_t species, bool shiny, uint16_t level);  // what the HELLO says
void linkTouch();             // the kid touched the page: pushes back the auto-close
uint64_t linkSelfId();

uint8_t linkNearbyCount();
const LinkPeer &linkNearby(uint8_t i);
inline bool linkPeerNear(const LinkPeer &p) { return p.rssi >= LINK_NEAR_RSSI; }
bool linkPeerSameMajor(const LinkPeer &p);

uint8_t linkFriendCount();
void linkFriendsLoad();  // without Meet open: friends from NVS (for the mail)
const LinkFriend &linkFriendAt(uint8_t i);
bool linkForgetAll();  // new game: no friends (the player number stays, so pairing again replaces
                       // this board on theirs instead of taking another slot)
bool linkFriendRam(uint8_t i);  // for testing (LINK PAIRTEST): not saved
bool linkForget(uint8_t i);

// emparejar
uint8_t linkPairAsk(uint64_t pid);  // el niño dijo que si: LPA_* o LINK_ASK_*
bool linkPairAnswer(bool yes);      // a la pregunta de otra placa; false: mi lista de amigos esta llena
const LinkPair &linkPairing();
int linkPairNearby();               // the other's index in linkNearby, -1
const char *linkPairName();         // the other's name (when it ends well)
void linkPairClear();               // how it ended has been shown

// games with a friend (friend_play.ino, friendmsg.h): messages 0x20..0x7E from a nearby
// friend reach this function (in the main loop); send to them with linkSendGame
typedef void (*LinkGameFn)(uint8_t fi, uint8_t type, const uint8_t *body, uint16_t len);
void linkSetGameHandler(LinkGameFn fn);
bool linkSendGame(uint8_t fi, uint8_t type, const uint8_t *body, uint16_t len, bool reliable);
int linkFriendNearby(uint8_t fi);  // index in linkNearby if nearby and answering encrypted, -1 if not
bool linkFriendTakeDay(uint8_t fi, uint8_t what);  // LDAY_*: true the first time today (and notes it)

// tests (console LINK ...)
void linkInfo();
bool linkPairTest();                         // with the nearest board, RAM only
bool linkPingTest(uint16_t n, uint16_t len); // encrypted pings to the first nearby friend
void linkSetVersion(uint8_t major, uint8_t minor);  // pretend to be another version (RAM only)
