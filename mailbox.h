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
bool mailFriendReady(uint64_t pid);              // ya sabemos su buzon
int8_t mailFriendGuestCaps(uint64_t pid);        // -1 si aun no ha llegado nada de ese amigo
// a la cola (from, id y horas los pone esto). control: invitaciones y respuestas de estancias, que tienen
// plazo de horas: pueden usar los MAIL_OUT_RESERVE huecos que las postales y regalos no llenan
bool mailSend(uint64_t to, MailMsg m, uint32_t *sentId = nullptr, bool control = false);
#define MAIL_OUT_RESERVE 2
uint8_t mailOutCount(uint64_t to);               // postales y regalos aun sin acuse
bool mailOutHas(uint32_t id);
bool mailOutCancel(uint32_t id);
bool mailFindArrival(uint8_t kind, MailMsg &m, uint8_t skip = 0);
bool mailPopArrivalId(uint32_t id);
bool mailPeekArrival(MailMsg &m, uint8_t at = 0);  // lo que llego y no se ha visto (0: lo primero)
void mailPopArrival();                           // ya se vio
bool mailFakeArrival(const MailMsg &m);          // consola MAIL FAKE: solo para verlo
bool mailTakeRefund(uint8_t &item);              // un regalo que nunca llego: vuelve a la mochila
void mailSyncSoon();                             // "立即收发"
void mailSyncCancel();                           // no hay red: ya se intentara con el tiempo
bool mailSyncDue(bool usb);                      // tarea de red: ¿toca?
bool mailSyncWanted();                           // tarea de red con bateria: alguien pidio "ya"
void mailNetSync();                              // tarea de red, con el Wi-Fi conectado
uint64_t mailSelf();
void mailInfo();                                 // console MAIL INFO

// the mail lock, to read its NVS ("mail") without the network task changing it halfway
// (the backup, backup.cpp)
bool mailWipe();  // new game: no letters, queues, friends' mailboxes or stays; a new mailbox of its own
void mailLock();
void mailUnlock();
