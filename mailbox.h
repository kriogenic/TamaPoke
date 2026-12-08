#pragma once
#include <Arduino.h>
#include "mail.h"

// Mail with faraway friends (see mail.h): the state (my mailbox, each friend's, what's going out, what
// has arrived and hasn't been seen yet) in NVS "mail". The network side is done by the network task (mailNetSync,
// with Wi-Fi connected); what is shown, by the main loop (mail_ui.ino). Between the two, a lock.
//
// How often: with USB every MAIL_EVERY_USB_MS; on battery when it connects for the weather (every 3 h)
// or when asked ("Sync now", mailSyncSoon).

#define MAIL_FRIENDS 4
#define MAIL_OUTQ 8
#define MAIL_INQ 8
#define MAIL_EVERY_USB_MS (15UL * 60 * 1000)
#define MAIL_URL_MAX 72
#define MAIL_BOX_MAX 28
#define MAIL_AUTH_MAX 40

struct MailBox {  // where to write to someone
  char url[MAIL_URL_MAX];
  char box[MAIL_BOX_MAX];
  char auth[MAIL_AUTH_MAX];  // empty = no key (ntfy.sh)
};

void mailBegin();                                // in setup (after NVS)
void mailTick(uint32_t wallEpoch);               // the main loop: the wall time (no I2C from the network side)
void mailRefreshFriends();                       // friends and keys (link.h) for the network task
void mailMyBox(MailBox &b);                      // mine, to tell a friend when meeting
bool mailBoxFromWire(const uint8_t *b, size_t n, MailBox &out);  // what arrives over Meet
size_t mailBoxToWire(const MailBox &b, uint8_t *out, size_t cap);
void mailSetFriendBox(uint64_t pid, const MailBox &b);
bool mailFriendReady(uint64_t pid);              // we already know their mailbox
bool mailSend(uint64_t to, MailMsg m);           // to the queue (from, id and times are set here)
uint8_t mailOutCount(uint64_t to);               // postcards and gifts not yet acknowledged
bool mailPeekArrival(MailMsg &m);                // the first thing that arrived and hasn't been seen
void mailPopArrival();                           // it has been seen
bool mailFakeArrival(const MailMsg &m);          // console MAIL FAKE: just to see it
bool mailTakeRefund(uint8_t &item);              // a gift that never arrived: back to the bag
void mailSyncSoon();                             // "Sync now"
void mailSyncCancel();                           // no network: it'll be tried with the weather
bool mailSyncDue(bool usb);                      // network task: is it time?
bool mailSyncWanted();                           // network task on battery: someone asked for "now"
void mailNetSync();                              // network task, with Wi-Fi connected
uint64_t mailSelf();
void mailInfo();                                 // console MAIL INFO

// the mail lock, to read its NVS ("mail") without the network task changing it halfway
// (the backup, backup.cpp)
void mailLock();
void mailUnlock();
