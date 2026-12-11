#pragma once
#include <stdint.h>
#include <stddef.h>

// Mail with faraway friends (mailbox.cpp, mail_ui.ino): a mailbox on the internet (ntfy.sh in the public
// version, or your own Worker with the same API: tools/mailbox-worker). Each board has its mailbox
// (a random name) and tells it to its friends when they meet (Meet, encrypted); to send something it's left
// in the friend's mailbox. Everything is encrypted and signed with the pair's key (the one from linkproto.h):
// the mailbox only sees meaningless text. Here is what doesn't need the board, so it can be tested on the PC.
//
// What is sent: a visiting companion (MT_VISIT), a postcard (MT_CARD: phrase and sticker) or a
// gift (MT_GIFT: an item from the bag), the last two with a messenger (a pokemon of the
// sender's) and with an acknowledgement (MT_ACK). Nothing gives points.

#define MAIL_VER 1
enum : uint8_t { MT_VISIT = 1, MT_CARD = 2, MT_GIFT = 3, MT_ACK = 4 };
#define MAIL_PHRASES 12
#define MAIL_STICKERS 8

struct MailMsg {
  uint8_t type = 0;
  uint32_t id = 0;        // random: acknowledgement and repeats
  uint64_t from = 0;      // player number of the sender
  int16_t species = 0;    // the one carrying it (or the one visiting)
  uint8_t shiny = 0;
  uint16_t level = 0;
  uint8_t phrase = 0, sticker = 0;  // postal
  uint8_t item = 0, qty = 0;        // regalo
  uint8_t gx = 0;                   // estancia en casa de un amigo
  uint32_t ackOf = 0;               // acuse: el id que se recibio
};
static_assert(sizeof(MailMsg) == 32, "tamano del correo en NVS");
static_assert(offsetof(MailMsg, gx) == 26, "byte libre del correo en NVS");
#define MAIL_MSG_LEN 28
size_t mailEncode(uint8_t *b, const MailMsg &m);
bool mailDecode(const uint8_t *b, size_t n, MailMsg &m);  // false: unknown version or type
// can it be shown as is? (an item or phrase this board doesn't have, from a friend with a
// newer firmware, or a messenger that doesn't exist). If not, it's neither saved nor acknowledged: the
// sender repeats it and, after 14 days, a gift goes back to their bag instead of being lost
bool mailMsgUsable(const MailMsg &m, uint16_t itemCount, int16_t dexMax);

int mailArrivalIndex(const MailMsg *q, int n, uint8_t kind, uint8_t skip);

// sellar: nonce (12) | cifrado | etiqueta (16). Cifrado: SHA-256 en modo contador con una clave
// sacada de la de la pareja; etiqueta: HMAC-SHA256 (otra clave) de nonce y cifrado
#define MAIL_NONCE 12
#define MAIL_TAG 16
#define MAIL_SEALED_MAX (MAIL_NONCE + 64 + MAIL_TAG)
size_t mailSeal(const uint8_t key[16], const uint8_t nonce[MAIL_NONCE], const uint8_t *in, size_t n, uint8_t *out);
bool mailOpen(const uint8_t key[16], const uint8_t *in, size_t n, uint8_t *out, size_t &outN);
void mailHmac(const uint8_t *key, size_t kn, const uint8_t *msg, size_t n, uint8_t out[32]);

size_t b64Encode(const uint8_t *in, size_t n, char *out, size_t cap);  // length (without the 0); 0 if it doesn't fit
size_t b64Decode(const char *in, uint8_t *out, size_t cap);            // bytes; 0 if invalid

// a valid mailbox name for ntfy and the Worker: letters, digits, - and _, from 8 to 40
bool mailBoxValid(const char *box);

// outgoing: postcards and gifts are repeated until acknowledged; a visit goes out once. After 14 days
// without going out or without an acknowledgement it's dropped (a gift goes back to the bag); also a visit or an acknowledgement that
// couldn't go out (a forgotten friend, a mailbox that doesn't answer): otherwise they'd fill the queue forever.
// Times in seconds (RTC wall time)
#define MAIL_RESEND_S (4UL * 3600)   // ntfy.sh keeps 12 h: resend before that
#define MAIL_GIVEUP_S (14UL * 86400)
struct MailOut {
  bool on = false;
  uint64_t to = 0;
  uint32_t firstAt = 0, nextAt = 0;
  uint8_t tries = 0;
  MailMsg msg;
};
static_assert(sizeof(MailOut) == 64, "tamano de la salida en NVS");
// cabe en la bandeja de llegada (used de cap): las invitaciones y respuestas de estancias tienen plazo de horas y
// siempre caben; una visita (no se reenvia) deja un hueco; postales y regalos (se reenvian) dejan dos
bool mailInboxRoom(uint8_t used, uint8_t cap, const MailMsg &m);
bool mailOutDue(const MailOut &o, uint32_t now);
// wall time doesn't always move forward: 0 if it wasn't known yet (RTC without a battery) and backwards if NTP
// corrects a clock that was ahead or the city changes. A deadline from 0, or "now - firstAt" going
// negative (unsigned it wraps), took the gift as lost at once and returned it to the bag
// while it was still going out: duplicated gift. This resets it to "now"; true if anything changed
bool mailOutFixClock(MailOut &o, uint32_t now);
bool mailOutExpired(const MailOut &o, uint32_t now);
// caducado y ya se puede quitar de la cola. Un regalo que si llego al buzon del amigo vuelve a la mochila solo
// despues de recoger el mio empezando con el plazo ya pasado: si el amigo lo abrio, su acuse esta ahi y lo quita
// antes (si la placa estuvo apagada 14 dias, el regalo acababa en las dos). lastPoll: la hora de pared a la que
// empezo la ultima recogida buena (0: ninguna desde que se encendio)
bool mailOutRefundReady(const MailOut &o, uint32_t now, uint32_t lastPoll);
// el Worker da como mucho MAIL_GET_MAX mensajes por recogida (GET_MAX en tools/mailbox-worker/src/worker.js:
// van juntos). Una recogida llego al final del buzon si contesto 200, se leyo entera y no vino llena: solo
// entonces cuenta para devolver un regalo (si no, su acuse podia quedar para la siguiente)
#define MAIL_GET_MAX 80
bool mailPollComplete(int code, bool whole, int lines);
void mailOutSent(MailOut &o, uint32_t now);  // ya salio: la visita acaba; lo demas espera el acuse
bool mailOutAcked(MailOut &o, uint32_t ackOf);
// queues in q[n] the acknowledgement of `ackOf` for `to`, if one isn't already waiting (each repeat
// from the friend, every 4 h, added another, and with their mailbox not answering they filled the queue: "too many letters").
// 1: queued; 0: there was one already; -1: queue full
int mailQueueAck(MailOut *q, int n, uint64_t to, uint64_t from, uint32_t ackOf, uint32_t id, uint32_t now);

// ids already received (a repeat is acknowledged again but not shown again)
#define MAIL_SEEN 32
struct MailSeen {
  uint32_t ids[MAIL_SEEN] = {};
  uint8_t n = 0, pos = 0;
  bool seen(uint32_t id) const;
  void add(uint32_t id);
  bool repair();  // read from NVS: n or pos out of range (corrupted) would read or write out of bounds; true if it was emptied
};

// one line of ntfy's (or the Worker's) response: {"id":..,"time":..,"event":"message","message":"..."}.
// true if it's a message (time and message, trimmed to cap)
bool mailParseLine(const char *line, uint32_t &time, char *message, size_t cap);
