#include "friendmsg.h"
#include "linkproto.h"  // linkPut16/32, linkGet16/32
#include <string.h>

static void putF(uint8_t *p, float f) {
  uint32_t u;
  memcpy(&u, &f, 4);
  linkPut32(p, u);
}
static float getF(const uint8_t *p) {
  uint32_t u = linkGet32(p);
  float f;
  memcpy(&f, &u, 4);
  return f;
}

size_t fPutAth(uint8_t *b, const FAthlete &a) {
  linkPut16(b, (uint16_t)a.dex);
  b[2] = a.gA; b[3] = a.gD; b[4] = a.gS;
  b[5] = a.tA; b[6] = a.tD; b[7] = a.tS;
  b[8] = a.mega;
  b[9] = a.shiny;
  return F_ATH_LEN;
}

bool fGetAth(const uint8_t *b, size_t n, FAthlete &a) {
  if (n < F_ATH_LEN) return false;
  a.dex = (int16_t)linkGet16(b);
  a.gA = b[2]; a.gD = b[3]; a.gS = b[4];
  a.tA = b[5]; a.tD = b[6]; a.tS = b[7];
  a.mega = b[8];
  a.shiny = b[9];
  return true;
}

size_t fPutInvite(uint8_t *b, const FInvite &v) {
  b[0] = v.kind; b[1] = v.a; b[2] = v.b;
  return F_INVITE_LEN;
}

bool fGetInvite(const uint8_t *b, size_t n, FInvite &v) {
  if (n < F_INVITE_LEN) return false;
  v.kind = b[0]; v.a = b[1]; v.b = b[2];
  return v.kind == FK_RACE || v.kind == FK_GYM;
}

size_t fPutInviteAns(uint8_t *b, const FInviteAns &v) {
  b[0] = v.kind;
  b[1] = v.answer;
  fPutAth(b + 2, v.ath);
  return F_INVITE_ANS_LEN;
}

bool fGetInviteAns(const uint8_t *b, size_t n, FInviteAns &v) {
  if (n < F_INVITE_ANS_LEN) return false;
  v.kind = b[0];
  v.answer = b[1];
  return fGetAth(b + 2, n - 2, v.ath);
}

size_t fPutRace(uint8_t *b, const FRace &r) {
  b[0] = r.ev;
  for (int i = 0; i < 3; i++) {
    linkPut16(b + 1 + 2 * i, (uint16_t)r.dex[i]);
    b[7 + i] = r.shiny[i];
    putF(b + 10 + 4 * i, r.marks[i]);
  }
  return F_RACE_LEN;
}

bool fGetRace(const uint8_t *b, size_t n, FRace &r) {
  if (n < F_RACE_LEN) return false;
  r.ev = b[0];
  for (int i = 0; i < 3; i++) {
    r.dex[i] = (int16_t)linkGet16(b + 1 + 2 * i);
    r.shiny[i] = b[7 + i];
    r.marks[i] = getF(b + 10 + 4 * i);
  }
  return true;
}

size_t fPutRound(uint8_t *b, const FRound &r) {
  b[0] = r.round; b[1] = r.ev; b[2] = r.wins; b[3] = r.lost;
  b[4] = r.league; b[5] = r.member; b[6] = r.region; b[7] = r.gym;
  linkPut16(b + 8, (uint16_t)r.mineDex);
  linkPut16(b + 10, (uint16_t)r.foeDex);
  b[12] = r.mineShiny;
  b[13] = r.mineHelper;
  putF(b + 14, r.marks[0]);
  putF(b + 18, r.marks[1]);
  return F_ROUND_LEN;
}

bool fGetRound(const uint8_t *b, size_t n, FRound &r) {
  if (n < F_ROUND_LEN) return false;
  r.round = b[0]; r.ev = b[1]; r.wins = b[2]; r.lost = b[3];
  r.league = b[4]; r.member = b[5]; r.region = b[6]; r.gym = b[7];
  r.mineDex = (int16_t)linkGet16(b + 8);
  r.foeDex = (int16_t)linkGet16(b + 10);
  r.mineShiny = b[12];
  r.mineHelper = b[13];
  r.marks[0] = getF(b + 14);
  r.marks[1] = getF(b + 18);
  return true;
}

size_t fPutGymEnd(uint8_t *b, const FGymEnd &e) {
  b[0] = e.won; b[1] = e.region; b[2] = e.gym; b[3] = e.member;
  return F_GYM_END_LEN;
}

bool fGetGymEnd(const uint8_t *b, size_t n, FGymEnd &e) {
  if (n < F_GYM_END_LEN) return false;
  e.won = b[0]; e.region = b[1]; e.gym = b[2]; e.member = b[3];
  return true;
}

size_t fPutGift(uint8_t *b, uint32_t tx, uint8_t item) {
  linkPut32(b, tx);
  b[4] = item;
  return 5;
}

bool fGetGift(const uint8_t *b, size_t n, uint32_t &tx, uint8_t &item) {
  if (n < 5) return false;
  tx = linkGet32(b);
  item = b[4];
  return true;
}

bool HiFive::check() {
  if (!haveMine || !haveTheirs) return false;
  int32_t d = (int32_t)(mine - theirs);
  if (d < 0) d = -d;
  if ((uint32_t)d >= FRIEND_TAP_MS) return false;
  reset();  // this pair already high-fived
  return true;
}

bool HiFive::tapMine(uint32_t now) {
  mine = now;
  haveMine = true;
  return check();
}

bool HiFive::tapTheirs(uint32_t now) {
  theirs = now;
  haveTheirs = true;
  return check();
}

bool GiftSeen::seen(uint32_t t) const {
  for (uint8_t i = 0; i < n; i++)
    if (tx[i] == t) return true;
  return false;
}

void GiftSeen::add(uint32_t t) {
  if (seen(t)) return;
  tx[pos] = t;
  pos = (uint8_t)((pos + 1) % GIFT_SEEN);
  if (n < GIFT_SEEN) n++;
}

// ---------- trade ----------

size_t fPutTrade(uint8_t *b, uint32_t tx, uint8_t answer, int16_t dex, const uint8_t *rec, uint8_t len) {
  if (len > F_TRADE_REC_MAX) len = F_TRADE_REC_MAX;
  linkPut32(b, tx);
  b[4] = answer;
  linkPut16(b + 5, (uint16_t)dex);
  memcpy(b + F_TRADE_HDR, rec, len);
  return F_TRADE_HDR + len;
}

bool fGetTrade(const uint8_t *b, size_t n, uint32_t &tx, uint8_t &answer, int16_t &dex, const uint8_t *&rec,
               uint8_t &len) {
  if (n <= F_TRADE_HDR || n > F_TRADE_HDR + F_TRADE_REC_MAX) return false;
  tx = linkGet32(b);
  answer = b[4];
  dex = (int16_t)linkGet16(b + 5);
  if (answer > 1 || dex < 1) return false;
  rec = b + F_TRADE_HDR;
  len = (uint8_t)(n - F_TRADE_HDR);
  return true;
}

void Trade::reset() {
  GiftSeen d = done;
  *this = Trade();
  done = d;
}

bool Trade::isBlocked(int16_t dex) const {
  if (dex == theirs) return true;  // the same one they're offering me: no
  for (int16_t b : blocked)
    if (b && b == dex) return true;
  return false;
}

void Trade::sendNo(TradeIO &io, uint32_t t, uint8_t reason) {
  uint8_t b[5];
  linkPut32(b, t);
  b[4] = reason;
  io.send(FM_TRADE_NO, b, sizeof(b));
}

void Trade::sendOk(TradeIO &io) {
  uint8_t b[8];
  linkPut32(b, tx);
  linkPut16(b + 4, (uint16_t)mine);
  linkPut16(b + 6, (uint16_t)theirs);
  io.send(FM_TRADE_OK, b, sizeof(b));
}

void Trade::sendDone(TradeIO &io, uint32_t t) {
  uint8_t b[4];
  linkPut32(b, t);
  io.send(FM_TRADE_DONE, b, sizeof(b));
}

bool Trade::offer(TradeIO &io, uint32_t t, int16_t dex, const uint8_t *rec, uint8_t len, uint32_t now) {
  if (active() || dex < 1 || len == 0 || len > F_TRADE_REC_MAX) return false;
  uint8_t b[F_TRADE_HDR + F_TRADE_REC_MAX];
  size_t n = fPutTrade(b, t, 0, dex, rec, len);
  if (!io.send(FM_TRADE, b, (uint16_t)n)) return false;
  reset();
  st = TR_ASKED;
  tx = t;
  host = true;
  mine = dex;
  memcpy(mineRec, rec, len);
  mineLen = len;
  until = now + FRIEND_TRADE_MS;
  return true;
}

bool Trade::pick(TradeIO &io, int16_t dex, const uint8_t *rec, uint8_t len, uint32_t now) {
  if (st != TR_PICK || dex < 1 || isBlocked(dex) || len == 0 || len > F_TRADE_REC_MAX) return false;
  uint8_t b[F_TRADE_HDR + F_TRADE_REC_MAX];
  size_t n = fPutTrade(b, tx, 1, dex, rec, len);
  if (!io.send(FM_TRADE, b, (uint16_t)n)) return false;
  mine = dex;
  memcpy(mineRec, rec, len);
  mineLen = len;
  st = TR_PAIR;
  until = now + FRIEND_TRADE_MS;
  return true;
}

bool Trade::confirm(TradeIO &io, uint32_t now) {
  if (st != TR_PAIR || iOk) return false;
  iOk = true;
  sendOk(io);
  resendAt = now + FRIEND_TRADE_RESEND_MS;
  until = now + FRIEND_TRADE_MS;  // from my yes, a while for theirs
  return true;
}

void Trade::cancel(TradeIO &io, uint8_t reason) {
  if (!active() || stored) return;  // once theirs is saved there's no backing out (at worst, a copy)
  sendNo(io, tx, reason);
  why = reason;
  st = TR_END;
}

uint8_t Trade::commit(TradeIO &io, uint32_t now) {
  if (st != TR_PAIR) return TE_NONE;
  if (iOk && theyOk && !stored) {
    // one per species: if there's already one of that species (or the SD fails) nothing is saved or removed
    if (io.farmHas(theirs) || !io.store(theirRec, theirLen)) {
      why = io.farmHas(theirs) ? FT_HAVE : FT_NONE;
      sendNo(io, tx, why);
      st = TR_END;
      return TE_FAIL;
    }
    stored = true;
    done.add(tx);
    sendDone(io, tx);
    until = now + FRIEND_TRADE_COMMIT_MS;
  }
  if (stored && gotDone && !removed) {
    removed = true;
    io.remove(mine);  // if it failed, mine stays: a copy, nothing lost
    st = TR_END;
    return TE_DONE;
  }
  return TE_NONE;
}

uint8_t Trade::rx(TradeIO &io, uint8_t type, const uint8_t *b, uint16_t n, uint32_t now) {
  if (n < 4) return TE_NONE;
  uint32_t t = linkGet32(b);
  switch (type) {
    case FM_TRADE: {
      uint8_t ans, len;
      int16_t dex;
      const uint8_t *rec;
      if (!fGetTrade(b, n, t, ans, dex, rec, len)) return TE_NONE;
      if (ans == 0) {  // me ofrece uno: a elegir el mio
        if (t == tx) return TE_NONE;  // repetido (o uno ya acabado que llega tarde)
        // los dos ofrecieron a la vez: sigue el txid mas bajo y el otro pasa a contestar
        bool cedi = st == TR_ASKED && host && t < tx;
        if (cedi) st = TR_IDLE;
        if (active()) {
          sendNo(io, t, FT_BUSY);
          return TE_NONE;
        }
        // "ya lo tengo" antes: canTrade deja lo que se este haciendo con el amigo, y para un no no hace falta
        uint8_t can = io.farmHas(dex) ? (uint8_t)FT_HAVE : io.canTrade();
        if (can != FT_OK) {
          sendNo(io, t, can);
          if (!cedi) return TE_NONE;
          st = TR_END;  // lo mio ya no sigue y lo suyo tampoco: la pantalla vuelve al menu (no se queda sin botones)
          why = FT_NO;
          return TE_NO;
        }
        reset();
        st = TR_PICK;
        tx = t;
        theirs = dex;
        memcpy(theirRec, rec, len);
        theirLen = len;
        until = now + FRIEND_TRADE_PICK_MS;
        return TE_OFFER_IN;
      }
      // answers mine with theirs
      if (t != tx) {
        sendNo(io, t, FT_GONE);
        return TE_NONE;
      }
      if (st != TR_ASKED) return TE_NONE;  // repeated
      if (dex == mine || io.farmHas(dex)) {
        sendNo(io, t, dex == mine ? FT_SAME : FT_HAVE);  // let them choose another; I keep waiting
        return TE_NONE;
      }
      theirs = dex;
      memcpy(theirRec, rec, len);
      theirLen = len;
      st = TR_PAIR;
      until = now + FRIEND_TRADE_MS;
      return TE_PAIR;
    }
    case FM_TRADE_OK: {
      if (n < 8) return TE_NONE;
      int16_t suyo = (int16_t)linkGet16(b + 4), mio = (int16_t)linkGet16(b + 6);
      if (active() && t == tx) {
        if (st != TR_PAIR || suyo != theirs || mio != mine) return TE_NONE;
        theyOk = true;
        if (stored) sendDone(io, t);  // already saved it: my DONE may have been lost
        return commit(io, now);
      }
      if (done.seen(t)) sendDone(io, t);  // finished here; the other doesn't know yet
      return TE_NONE;
    }
    case FM_TRADE_DONE:
      if (!active() || t != tx || st != TR_PAIR || !iOk) return TE_NONE;
      theyOk = gotDone = true;
      return commit(io, now);
    case FM_TRADE_NO: {
      if (n < 5 || !active() || t != tx || stored) return TE_NONE;
      why = b[4];
      if (!host && st == TR_PAIR && !iOk && (why == FT_HAVE || why == FT_SAME)) {  // choose another
        int k = 0;
        while (k < 3 && blocked[k]) k++;
        blocked[k] = mine;
        mine = 0;
        mineLen = 0;
        st = TR_PICK;
        return TE_REPICK;
      }
      st = TR_END;
      return TE_NO;
    }
  }
  return TE_NONE;
}

uint8_t Trade::loop(TradeIO &io, uint32_t now) {
  if (!active()) return TE_NONE;
  uint8_t e = commit(io, now);
  if (e != TE_NONE) return e;
  if (st == TR_PAIR && iOk && !gotDone && (int32_t)(now - resendAt) >= 0) {
    sendOk(io);  // until their DONE: whatever is lost is repeated
    resendAt = now + FRIEND_TRADE_RESEND_MS;
  }
  if ((int32_t)(now - until) < 0) return TE_NONE;
  if (stored) {  // theirs is already on my farm; without their DONE mine stays (a copy, nothing lost)
    st = TR_END;
    return TE_DONE;
  }
  sendNo(io, tx, FT_GONE);
  why = FT_GONE;
  st = TR_END;
  return TE_FAIL;
}
