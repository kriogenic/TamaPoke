// Games with a friend ("见面"): the friend page (play together and high five, gifts,
// trade one from the farm, photos) and invitations to a race (sports.ino) or a gym (gyms.ino). The messages
// are in friendmsg.h and go over the link (link.h), encrypted and only between friends. Whoever invites
// decides (draws and computes) and the other shows what arrives. None of this gives points.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

enum : uint8_t { FP_MENU = 0, FP_PLAY, FP_GIFT, FP_PHOTOS, FP_TRADE_PICK, FP_TRADE };
enum : uint8_t { FPI_NONE = 0, FPI_GIFT, FPI_RACE, FPI_GYM, FPI_TRADE };  // question that came from the other board
enum : uint8_t { FPM_PLAY = 0, FPM_GIFT, FPM_TRADE, FPM_RACE, FPM_GYM, FPM_PHOTO, FPM_ROWS };

static int8_t fpFi = -1;                // the friend whose page is open (-1 = none)
static uint8_t fpStage = FP_MENU;
static uint32_t fpPlayT0 = 0, fpPlayUntil = 0, fpFiveAt = 0;
static HiFive fpFive;
static GiftOut fpGift;                  // my gift, waiting to be taken
static GiftSeen fpGiftSeen;             // gifts already taken (in case they repeat: my answer got lost)
static int8_t fpGiftAsk = -1;           // item chosen to give, still to confirm
static uint8_t fpGiftPage = 0, fpPhotoPage = 0;
static uint8_t fpIn = FPI_NONE, fpInFi = 0, fpInItem = 0;
static uint32_t fpInTx = 0, fpInUntil = 0;
static FInvite fpInInv;
static int8_t fpWaitHost = -1;          // I said yes to their race or gym: waiting for what they send
static uint32_t fpWaitUntil = 0;
static const char *fpMsg = nullptr;     // notice in a panel (how the gym I helped in ended)
static uint32_t fpMsgUntil = 0;
static bool fpDexSent[LINK_FRIENDS];
static bool fpBoxSent[LINK_FRIENDS];   // already told them my mailbox (long-distance mail) this session
static bool fpWasActive = false;
static int fpPhotoN = 0;                // photos on the SD (counted when opening the page)
static Trade fpTr;                      // trade of one from the farm (friendmsg.h)
static int8_t fpTrFi = -1;              // with whom
static uint8_t fpTrPage = 0;            // farm page when choosing
static uint32_t fpTrDoneAt = 0;         // celebration of the finished trade
// FRIENDTEST 1 console (RAM only): games with a friend change nothing on this board (no
// mood or bond, no moving items, no pokedex marks or photos; practice races and
// gyms). To test with two boards without touching the game
static bool fpTest = false;
bool friendTestMode() { return fpTest; }
void friendSetTest(bool on) { fpTest = on; }
static char fpToastBuf[64];

#define FP_ROW_X 63
#define FP_ROW_W 340
#define FP_GRID_X (CX - 144)
#define FP_GRID_Y 96
#define FP_CELL 96
#define FP_PH_X 70   // photos: 4 rows like the album
#define FP_PH_Y 86
#define FP_PH_W 326
#define FP_PH_RH 72
// the friend menu: 6 rows, closer together than the 5 in activities (hubRowAt)
#define FPM_Y0 76
#define FPM_STEP 53
#define FPM_H 49

const char *friendName(uint8_t fi) { return fi < linkFriendCount() ? shownName(linkFriendAt(fi).name) : "?"; }

static const LinkPeer *fpPeer(uint8_t fi) {
  int k = linkFriendNearby(fi);
  return k >= 0 ? &linkNearby(k) : nullptr;
}

static bool fpHas(uint8_t fi, uint32_t cap) {
  const LinkPeer *p = fpPeer(fi);
  return p && (p->caps & cap);
}

// a companion arriving over the link, as an athlete (sport.h)
Athlete friendAthlete(const FAthlete &f) {
  Athlete a = athleteOf(f.dex);
  a.geneAtk = f.gA;
  a.geneDef = f.gD;
  a.geneSpe = f.gS;
  a.trAtk = f.tA;
  a.trDef = f.tD;
  a.trSpe = f.tS;
  a.mega = f.mega;
  return a;
}

static FAthlete myFAthlete() {
  Athlete a = petAthlete();
  FAthlete f;
  f.dex = a.dex;
  f.gA = a.geneAtk; f.gD = a.geneDef; f.gS = a.geneSpe;
  f.tA = a.trAtk; f.tD = a.trDef; f.tS = a.trSpe;
  f.mega = a.mega;
  f.shiny = pet.shiny;
  return f;
}

// ---------- sending (also used by sports.ino and gyms.ino) ----------

bool friendInvite(uint8_t fi, const FInvite &v) {
  uint8_t b[F_INVITE_LEN];
  fPutInvite(b, v);
  return linkSendGame(fi, FM_INVITE, b, sizeof(b), true);
}

void friendSendRace(uint8_t fi, const FRace &r) {
  uint8_t b[F_RACE_LEN];
  fPutRace(b, r);
  linkSendGame(fi, FM_RACE, b, sizeof(b), true);
}

void friendSendRound(uint8_t fi, const FRound &r) {
  uint8_t b[F_ROUND_LEN];
  fPutRound(b, r);
  linkSendGame(fi, FM_ROUND, b, sizeof(b), true);
}

void friendSendGymEnd(uint8_t fi, const FGymEnd &e) {
  uint8_t b[F_GYM_END_LEN];
  fPutGymEnd(b, e);
  linkSendGame(fi, FM_GYM_END, b, sizeof(b), true);
}

void friendCancel(uint8_t fi) { linkSendGame(fi, FM_CANCEL, nullptr, 0, true); }

static void fpAnswerGift(uint8_t fi, uint32_t tx, bool ok) {
  uint8_t b[5];
  fPutGift(b, tx, ok ? 1 : 0);
  linkSendGame(fi, FM_GIFT_ANS, b, sizeof(b), true);
}

static void fpAnswerInvite(uint8_t fi, uint8_t kind, uint8_t answer) {
  FInviteAns a;
  a.kind = kind;
  a.answer = answer;
  if (answer == FW_OK) a.ath = myFAthlete();
  uint8_t b[F_INVITE_ANS_LEN];
  fPutInviteAns(b, a);
  linkSendGame(fi, FM_INVITE_ANS, b, sizeof(b), true);
}

// ---------- the friend page ----------

bool friendScreenOpen() { return fpFi >= 0; }

void openFriendMenu(uint8_t fi) {
  fpFi = fi;
  fpStage = FP_MENU;
  fpGiftAsk = -1;
  fpPhotoN = photoCount();
}

static void closeFriendMenu() {
  fpFi = -1;
  fpGiftAsk = -1;
  visitorPmd.unload();
}

// "见面" was closed (or stopped by itself): nothing left half done
void friendLinkClosed() {
  fpTrCancel(FT_GONE);
  if (fpTr.active()) fpTr.st = TR_END;  // theirs already saved: without their DONE mine stays (one copy)
  fpTrDoneAt = 0;
  closeFriendMenu();
  fpIn = FPI_NONE;
  fpWaitHost = -1;
}

// free for what friend fi proposes: in "见面" with nothing half done. If here we're in something with that
// same friend that can be left (their races or gyms menu, the podium, playing, choosing a
// gift), it's left to answer them: before, "busy" came up as soon as both kids opened
// "一起比赛" at the same time and one chose the event
static bool fpFree(uint8_t fi) {
  if (!linkOpen || fpIn != FPI_NONE || fpWaitHost >= 0 || fpGift.on || fpGiftAsk >= 0 || fpTr.active() ||
      linkPairing().busy())
    return false;
  // lo que se deja se va bajo el dedo: el toque siguiente caia en lo de debajo
  if (chOpen) {
    if (!sportsLeaveForFriend(fi)) return false;
    tapGuard(600);
  }
  if (gymsOpen) {
    if (!gymsLeaveForFriend(fi)) return false;
    tapGuard(600);
  }
  if (fpFi >= 0 && fpStage != FP_MENU && fpStage != FP_PHOTOS) {
    if (fpFi != (int8_t)fi) return false;  // playing or choosing a gift with another friend
    fpStage = FP_MENU;                      // with the same one: it's left
    visitorPmd.unload();
    tapGuard(600);
  }
  return true;
}

static const char *fpWhyNot() {  // why the companion can't play now (nullptr = it can)
  if (pet.vacant || pet.isEgg()) return T(S_NO_PARTNER);
  if (pet.sleeping && !fpTest) return T(S_ASLEEP);  // FRIENDTEST: it's tested even while asleep
  return nullptr;
}

// race or gym: the usual (asleep, sick, tired...); with FRIENDTEST it only needs
// a companion (it changes nothing, so it can be tested at night)
static const char *fpSportsBlocked() {
  if (fpTest) return pet.vacant || pet.isEgg() ? T(S_NO_PARTNER) : nullptr;
  return sportsBlocked();
}

static void fpHighFive(uint32_t now) {
  fpFiveAt = now;
  sfxPlay(SFX_MEDAL);
  wakeScreen(now);
}

static void fpStartPlay(uint8_t fi, bool mine) {
  const LinkPeer *p = fpPeer(fi);
  uint32_t now = millis();
  fpFi = fi;
  fpStage = FP_PLAY;
  fpPlayT0 = now;
  fpPlayUntil = now + FRIEND_PLAY_MS;
  fpFiveAt = 0;
  fpFive.reset();
  visitorPmd.unload();
  if (p && p->species > 0) visitorPmd.load(p->species, p->shiny);
  if (mine) linkSendGame(fi, FM_PLAY, nullptr, 0, true);
  if (!fpTest && linkFriendTakeDay(fi, LDAY_PLAY)) pet.friendPlay();  // the first time of the day with this friend
  wakeScreen(now);
}

// ---------- trade: the farm, the SD and the Trade messages (friendmsg.h) ----------
// Trade decides (save theirs, say DONE, remove mine only with their DONE: neither is ever
// lost); here it's done on the real farm. With FRIENDTEST nothing is saved or removed.

static PetRec fpRecOf(const uint8_t *b, uint8_t len) {
  PetRec r;
  memset(&r, 0, sizeof(r));
  memcpy(&r, b, len < sizeof(r) ? len : sizeof(r));
  r.nick[sizeof(r.nick) - 1] = 0;
  return r;
}

static void fpRecName(const PetRec &r, char *out, size_t n) {
  snprintf(out, n, "%s%s", r.shiny ? "*" : "", r.nick[0] ? r.nick : dexName(r.speciesId));
}

static uint16_t fpRecLevel(const PetRec &r) {
  return levelOf(r.speciesId, r.ver >= 4 ? r.evoCount : 0, farmAge(r.ageMinutes, r.farmEpoch, pet.lastSeenEpoch));
}

struct FpTradeIO : TradeIO {
  int8_t fi = -1;  // who it's sent to
  bool send(uint8_t type, const uint8_t *b, uint16_t n) override {
    return fi >= 0 && linkSendGame((uint8_t)fi, type, b, n, true);
  }
  // uno por especie: cuenta tambien el compañero (llegaba otro igual y el suyo ya no podia ir a la granja,
  // de visita ni cambiarse), lo que saldra del huevo y el que esta de visita fuera (aun sin guardar: elegir
  // el sustituto lo pisaba)
  bool farmHas(int16_t dex) override { return pet.ownsSpecies(dex) || guestAbroad(dex); }
  uint8_t canTrade() override {
    if (!farmReady() || farmHomeCount() == 0) return FT_NONE;
    return fi >= 0 && fpFree((uint8_t)fi) ? FT_OK : FT_BUSY;
  }
  bool store(const uint8_t *rec, uint8_t len) override {
    if (len != sizeof(PetRec) && len != PET_REC_V4_SIZE) return false;
    PetRec r = fpRecOf(rec, len);
    if (r.speciesId < 1 || r.speciesId > DEX_COUNT || r.speciesId != fpTr.theirs) return false;
    uint32_t now = pet.lastSeenEpoch;
    r.ageMinutes = farmAge(r.ageMinutes, r.farmEpoch, now);  // what it grew on their farm, until today
    r.farmEpoch = now;                                       // and from now on it grows on mine
    if (len < sizeof(PetRec)) r.megaUntil = 0;
    r.ver = PET_REC_VER;
    if (fpTest) {
      Serial.printf("trade (test): would save #%d\n", r.speciesId);
      return true;
    }
    if (!farmPut(pet, r)) return false;
    pet.registerSpecies(r.speciesId, r.shiny);  // raised by someone: goes into the pokedex
    pet.markDirty();
    Serial.printf("trade: #%d saved to the farm\n", r.speciesId);
    return true;
  }
  bool remove(int16_t dex) override {
    if (guestAbroad(dex) || outOnQuest(dex)) return false;
    if (fpTest) {
      Serial.printf("trade (test): would remove #%d\n", dex);
      return true;
    }
    PetRec r;
    bool ok = farmTake(pet, dex, r);
    if (ok) pet.markDirty();
    Serial.printf("trade: #%d out of the farm %s\n", dex, ok ? "ok" : "FAILED (stays)");
    return ok;
  }
};
static FpTradeIO fpIO;

static void fpTrToast(StrId fmt, const char *arg) {
  snprintf(fpToastBuf, sizeof(fpToastBuf), T(fmt), arg);
  toast(fpToastBuf);
}

// what Trade tells the screen
static void fpTrEvent(uint8_t e, uint32_t now) {
  if (e == TE_NONE) return;
  wakeScreen(now);
  switch (e) {
    case TE_OFFER_IN:  // offers me one: the question on top of whatever is there
      fpIn = FPI_TRADE;
      tapGuard(600);  // sale sola, bajo el dedo: un toque que ya venia contestaba "si"
      fpInFi = (uint8_t)fpTrFi;
      fpInUntil = fpTr.until;
      sfxPlay(SFX_TAP);
      break;
    case TE_PAIR:  // eligio el suyo: los dos, a decir que si
      if (fpFi == fpTrFi) {
        fpStage = FP_TRADE;
        tapGuard(600);  // "交换" sale bajo el dedo: confirmaba sin ver lo que da el amigo
      }
      sfxPlay(SFX_TAP);
      break;
    case TE_REPICK:  // ya tiene el que elegi: otro
      if (fpFi == fpTrFi) {
        fpStage = FP_TRADE_PICK;
        tapGuard(600);
      }
      if (fpTr.why == FT_SAME) toast(T(S_FR_TRADE_SAME));
      else fpTrToast(S_FR_TRADE_HAS_FMT, friendName(fpTrFi));
      break;
    case TE_DONE: {
      PetRec r = fpRecOf(fpTr.theirRec, fpTr.theirLen);
      char nm[24];
      fpRecName(r, nm, sizeof(nm));
      fpTrToast(S_FR_TRADE_GOT_FMT, nm);
      sfxPlay(SFX_MEDAL);
      fpTrDoneAt = now;
      if (fpFi == fpTrFi) {
        fpStage = FP_TRADE;
        tapGuard(600);
      }
      Serial.printf("trade with %s: done%s\n", friendName(fpTrFi), fpTest ? " (test)" : "");
      break;
    }
    default:  // TE_NO / TE_FAIL: there was no trade, nothing changed
      if (fpTr.why == FT_HAVE) fpTrToast(S_FR_TRADE_HAS_FMT, friendName(fpTrFi));
      else if (fpTr.why == FT_BUSY) toast(T(S_FR_BUSY));
      else toast(T(S_FR_TRADE_NO));
      if (fpIn == FPI_TRADE || fpStage == FP_TRADE || fpStage == FP_TRADE_PICK)
        tapGuard(600);  // vuelve el menu bajo el dedo: el toque que iba a la rejilla abria otra cosa
      if (fpIn == FPI_TRADE) fpIn = FPI_NONE;
      if (fpStage == FP_TRADE || fpStage == FP_TRADE_PICK) fpStage = FP_MENU;
      Serial.printf("trade: no (%u)\n", fpTr.why);
      break;
  }
}

// start (from the menu) or answer (TR_PICK) with the one in farm cell idx
static void fpTrChoose(int idx, uint32_t now) {
  int16_t dex = farmAt(idx).speciesId;
  bool contesto = fpTr.st == TR_PICK;
  // de busqueda del tesoro: la busqueda va por especie, y se iba con el amigo sin dejar de estar en el mapa
  if (outOnQuest(dex)) {
    toast(T(S_AWAY));
    return;
  }
  if (contesto && fpTr.isBlocked(dex)) {
    if (dex == fpTr.theirs) toast(T(S_FR_TRADE_SAME));
    else fpTrToast(S_FR_TRADE_HAS_FMT, friendName(fpTrFi));
    return;
  }
  PetRec r;
  if (!farmPeek(dex, r)) {
    toast(T(S_FR_TRADE_NO));
    return;
  }
  bool ok;
  if (contesto) {
    fpIO.fi = fpTrFi;
    ok = fpTr.pick(fpIO, dex, (const uint8_t *)&r, sizeof(r), now);
  } else {
    fpTrFi = fpFi;
    fpIO.fi = fpFi;
    ok = fpTr.offer(fpIO, esp_random(), dex, (const uint8_t *)&r, sizeof(r), now);
  }
  if (!ok) {
    toast(T(S_FR_GONE));
    return;
  }
  sfxPlay(SFX_TAP);
  fpTrDoneAt = 0;
  fpStage = FP_TRADE;
  tapGuard(600);  // "交换" sale justo bajo la rejilla: un doble toque en un cuadro ya decia que si
}

// I don't want to (or I'm leaving): before saving theirs, no changes
static void fpTrCancel(uint8_t why) {
  if (!fpTr.active()) return;
  fpIO.fi = fpTrFi;
  fpTr.cancel(fpIO, why);
}

// ---------- what arrives ----------

void friendRx(uint8_t fi, uint8_t type, const uint8_t *b, uint16_t n) {
  uint32_t now = millis();
  switch (type) {
    case FM_DEX:
      if (!fpTest) pet.addFriendDex(b, n);
      Serial.printf("friend: pokedex from %s (%u bytes)%s\n", friendName(fi), n, fpTest ? " (test: not recorded)" : "");
      break;
    case FM_PLAY:  // if free and its companion can, they play; otherwise the other plays alone
      if (!fpWhyNot() && fpFree(fi)) fpStartPlay(fi, false);
      break;
    case FM_TAP:
      if (fpFi == fi && fpStage == FP_PLAY && fpFive.tapTheirs(now)) fpHighFive(now);
      break;
    case FM_GIFT: {
      uint32_t tx;
      uint8_t it;
      if (!fGetGift(b, n, tx, it) || it >= ITEM_COUNT) break;
      if (fpGiftSeen.seen(tx)) { fpAnswerGift(fi, tx, true); break; }  // I already took it: my yes got lost
      if (fpIn == FPI_GIFT && fpInTx == tx) break;                      // repeated while asking
      if (!fpFree(fi)) { fpAnswerGift(fi, tx, false); break; }
      fpIn = FPI_GIFT;
      tapGuard(600);  // la pregunta sale sola, bajo el dedo
      fpInFi = fi;
      fpInTx = tx;
      fpInItem = it;
      fpInUntil = now + FRIEND_ASK_MS;
      wakeScreen(now);
      break;
    }
    case FM_GIFT_ANS: {
      uint32_t tx;
      uint8_t ok;
      if (!fGetGift(b, n, tx, ok) || !fpGift.answer(tx)) break;
      if (ok) {
        toast(T(S_FR_GIFT_SENT));
        sfxPlay(SFX_MEDAL);
      } else {
        if (!fpTest) {
          pet.give(fpGift.item, 1);  // vuelve a la mochila
          pet.flushSave();           // la otra placa ya decidio: que no se pierda con un apagado
        }
        toast(T(S_FR_GIFT_BACK));
      }
      Serial.printf("friend: gift %s\n", ok ? "taken" : "returned");
      break;
    }
    case FM_INVITE: {
      FInvite v;
      if (!fGetInvite(b, n, v)) break;
      // antes lo de "no puede": si no, fpFree cerraba la pantalla para nada
      if (fpSportsBlocked()) { fpAnswerInvite(fi, v.kind, FW_CANT); break; }  // dormido, cansado...
      if (!fpFree(fi)) { fpAnswerInvite(fi, v.kind, FW_BUSY); break; }
      fpIn = v.kind == FK_RACE ? FPI_RACE : FPI_GYM;
      tapGuard(600);  // la pregunta sale sola, bajo el dedo
      fpInFi = fi;
      fpInInv = v;
      fpInUntil = now + FRIEND_ASK_MS;
      wakeScreen(now);
      break;
    }
    case FM_INVITE_ANS: {
      FInviteAns a;
      if (!fGetInviteAns(b, n, a)) break;
      if (a.kind == FK_RACE) sportsFriendAnswer(fi, a);
      else gymsFriendAnswer(fi, a);
      break;
    }
    case FM_RACE: {
      FRace r;
      if (fpWaitHost != fi || !fGetRace(b, n, r)) break;
      fpWaitHost = -1;
      sportsJoinRace(fi, r);
      break;
    }
    case FM_ROUND: {
      FRound r;
      if (fpWaitHost != fi || !fGetRound(b, n, r)) break;
      fpWaitUntil = now + 180000;  // the next can take a while (the other looks at the result, or the order)
      gymsHelperRound(r);
      break;
    }
    case FM_GYM_END: {
      FGymEnd e;
      if (fpWaitHost != fi || !fGetGymEnd(b, n, e)) break;
      fpWaitHost = -1;
      gymsHelperEnd();
      if (!fpTest) pet.sportsDone(e.won);  // its companion competed too: tires a bit and cheers up
      Serial.printf("friend: gym %s\n", e.won ? "won" : "lost");
      fpMsg = T(e.won ? S_FR_WON : S_FR_LOST);
      fpMsgUntil = now + 4000;
      sfxPlay(e.won ? SFX_MEDAL : SFX_TAP);
      break;
    }
    case FM_MAILBOX: {  // their mailbox: from now on they can be written to from afar
      MailBox mb;
      if (fi < linkFriendCount() && !linkFriendRam(fi) && mailBoxFromWire(b, n, mb)) mailSetFriendBox(linkFriendAt(fi).pid, mb);
      break;
    }
    case FM_TRADE:
    case FM_TRADE_OK:
    case FM_TRADE_DONE:
    case FM_TRADE_NO: {
      if (fpTr.active() && fpTrFi != (int8_t)fi) {  // already trading with another friend
        uint32_t tx;
        if (type == FM_TRADE && n >= 4) {
          uint8_t no[5];
          tx = linkGet32(b);
          linkPut32(no, tx);
          no[4] = FT_BUSY;
          linkSendGame(fi, FM_TRADE_NO, no, sizeof(no), true);
        }
        break;
      }
      fpIO.fi = (int8_t)fi;
      uint8_t e = fpTr.rx(fpIO, type, b, n, now);
      if (e == TE_OFFER_IN) fpTrFi = (int8_t)fi;
      fpTrEvent(e, now);
      break;
    }
    case FM_CANCEL:  // the other one left it
      if (fpWaitHost == fi) {
        fpWaitHost = -1;
        gymsHelperEnd();
        toast(T(S_FR_GONE));
      }
      if ((fpIn == FPI_RACE || fpIn == FPI_GYM) && fpInFi == fi) {
        fpIn = FPI_NONE;
        tapGuard(600);  // la pregunta se va bajo el dedo: el "si" caia en el menu
      }
      sportsFriendGone(fi);
      gymsFriendGone(fi);
      break;
  }
}

// ---------- every loop pass ----------

void friendLoop(uint32_t now) {
  bool act = linkActive();
  if (act != fpWasActive) {  // "见面" opened or closed
    fpWasActive = act;
    for (auto &d : fpDexSent) d = false;
    for (auto &d : fpBoxSent) d = false;
    if (!act) friendLinkClosed();
  }
  if (fpGift.on && (!act || fpGift.expired(now))) {  // no answer: the gift comes back
    fpGift.on = false;
    if (!fpTest) {
      pet.give(fpGift.item, 1);
      pet.flushSave();
    }
    toast(T(S_FR_GIFT_BACK));
  }
  if (!act) return;
  if (fpTr.active()) {  // the trade: repeat my yes, save and remove, deadlines
    fpIO.fi = fpTrFi;
    fpTrEvent(fpTr.loop(fpIO, now), now);
  }
  // con signo: el DONE del amigo llega por friendRx con un millis() posterior a este now
  if (fpTrDoneAt && (int32_t)(now - fpTrDoneAt) > 2600) {  // acabo la fiesta: al menu
    fpTrDoneAt = 0;
    if (fpStage == FP_TRADE) {
      fpStage = FP_MENU;
      tapGuard(600);  // el menu sale bajo los dedos que tocaban la fiesta
    }
  }
  if (fpIn != FPI_NONE && fpIn != FPI_TRADE && (int32_t)(now - fpInUntil) >= 0) {  // nobody answered: it's a no
    if (fpIn == FPI_GIFT) fpAnswerGift(fpInFi, fpInTx, false);
    else fpAnswerInvite(fpInFi, fpInInv.kind, FW_NO);
    fpIn = FPI_NONE;
    tapGuard(600);  // un "si" tardio caia en el menu
  }
  if (fpWaitHost >= 0 && (int32_t)(now - fpWaitUntil) >= 0) {
    fpWaitHost = -1;
    gymsHelperEnd();
    toast(T(S_FR_GONE));
  }
  if (fpFi >= 0 && fpStage == FP_PLAY && (int32_t)(now - fpPlayUntil) >= 0) {
    fpStage = FP_MENU;
    visitorPmd.unload();
    tapGuard(600);  // se jugaba tocando sin parar: el toque siguiente abria una fila del menu
  }
  if (fpFi >= 0 && fpFi >= (int8_t)linkFriendCount()) closeFriendMenu();  // it was forgotten (console)
  if (fpMsg && timeLeft(fpMsgUntil) && chOpen) fpMsgUntil = now + 4000;  // the notice, when the event closes
  // "见面" stays open while anything is touched or something is done together
  if (idleSince(now, lastUserAt) < 1000 || fpStage == FP_PLAY || fpWaitHost >= 0 || fpIn != FPI_NONE ||
      fpGift.on || fpTr.active() || fpTrDoneAt || sportsWithFriendNow() || gymsWithFriendNow())
    linkTouch();
  // a friend answering: what I've raised (for their pokedex) and the photo of the day
  for (uint8_t fi = 0; fi < linkFriendCount(); fi++) {
    int k = linkFriendNearby(fi);
    if (k < 0) continue;
    const LinkPeer &p = linkNearby(k);
    if (!fpDexSent[fi] && (p.caps & CAP_PLAY)) fpDexSent[fi] = linkSendGame(fi, FM_DEX, pet.dexReg, PET_DEX_BYTES, true);
    if (!fpBoxSent[fi] && (p.caps & CAP_MAIL) && !linkFriendRam(fi)) {  // my mailbox, for long-distance mail
      MailBox mb;
      mailMyBox(mb);
      uint8_t w[MAIL_URL_MAX + MAIL_BOX_MAX + MAIL_AUTH_MAX];
      size_t wn = mailBoxToWire(mb, w, sizeof(w));
      if (wn) fpBoxSent[fi] = linkSendGame(fi, FM_MAILBOX, w, wn, true);
    }
    if (!fpTest && (p.caps & CAP_PLAY) && linkFriendTakeDay(fi, LDAY_PHOTO)) {
      FriendPhoto ph = {};
      ph.ver = PHOTO_VER;
      ph.mySpecies = pet.isEgg() || pet.vacant ? 0 : pet.speciesId;
      ph.myShiny = pet.shiny;
      ph.frSpecies = p.species;
      ph.frShiny = p.shiny;
      ph.epoch = rtcEpoch();
      strncpy(ph.name, linkFriendAt(fi).name, LINK_NAME);
      Serial.printf("friend: photo with %s %s\n", ph.name, photoAdd(ph) ? "saved" : "no SD");
      fpPhotoN = photoCount();
    }
  }
}

// ---------- on top of "见面" and the friend page: questions and waits ----------

static const char *fpLeaderName(uint8_t r, uint8_t g) {
  if (r >= REGION_COUNT) return "?";
  return g >= 8 ? leagueName(r, 0) : gymLeaderName(r, g);
}

bool friendOverlay() { return fpIn != FPI_NONE || fpWaitHost >= 0 || fpGift.on || fpGiftAsk >= 0 || timeLeft(fpMsgUntil); }

void friendDrawOverlay() {
  char l1[64], l2[64];
  if (fpIn == FPI_GIFT) {
    snprintf(l1, sizeof(l1), T(S_FR_GIFT_IN_FMT), friendName(fpInFi));
    snprintf(l2, sizeof(l2), T(S_FR_GIFT_IN2_FMT), T(ITEM_NAME[fpInItem]));
    drawAskBox(l1, l2);
  } else if (fpIn == FPI_RACE || fpIn == FPI_GYM) {
    snprintf(l1, sizeof(l1), T(fpIn == FPI_RACE ? S_FR_RACE_IN_FMT : S_FR_GYM_IN_FMT), friendName(fpInFi));
    snprintf(l2, sizeof(l2), T(S_FR_GO_Q_FMT),
             fpIn == FPI_RACE ? T(EV_NAME[fpInInv.a < EV_COUNT ? fpInInv.a : 0]) : fpLeaderName(fpInInv.a, fpInInv.b));
    drawAskBox(l1, l2);
  } else if (fpIn == FPI_TRADE) {  // offers me one from their farm
    PetRec r = fpRecOf(fpTr.theirRec, fpTr.theirLen);
    char nm[24], lv[12];
    fpRecName(r, nm, sizeof(nm));
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), fpRecLevel(r));
    snprintf(l1, sizeof(l1), T(S_FR_TRADE_IN_FMT), friendName(fpInFi));
    snprintf(l2, sizeof(l2), "%s %s", nm, lv);
    drawAskBox(l1, l2);
  } else if (fpGiftAsk >= 0) {
    drawAskBox(T(ITEM_NAME[fpGiftAsk]), T(S_FR_GIFT_Q));
  } else if (fpGift.on) {
    lkPanel(nullptr, T(S_FR_GIFT_WAIT), nullptr);
  } else if (fpWaitHost >= 0) {
    lkPanel(nullptr, T(S_FR_WAIT_FRIEND), nullptr);
  } else if (timeLeft(fpMsgUntil) && fpMsg) {
    lkPanel(nullptr, fpMsg, nullptr);
  }
}

// a tap with something on top: true if it was for that
bool friendOverlayTap(int16_t x, int16_t y) {
  uint32_t now = millis();
  if (fpIn == FPI_GIFT) {
    bool si = askTap(x, y) == 1;
    if (si) {
      if (!fpTest) pet.give(fpInItem, 1);
      fpGiftSeen.add(fpInTx);
      snprintf(fpToastBuf, sizeof(fpToastBuf), T(S_FR_GIFT_GOT_FMT), T(ITEM_NAME[fpInItem]));
      toast(fpToastBuf);
      sfxPlay(SFX_MEDAL);
    }
    fpAnswerGift(fpInFi, fpInTx, si);
    if (si && !fpTest) pet.flushSave();  // despues de contestar (guardar para la placa ~1 s): como el correo
    Serial.printf("amigo: regalo de %s %s%s\n", friendName(fpInFi), si ? "cogido" : "rechazado", fpTest ? " (prueba)" : "");
    fpIn = FPI_NONE;
    return true;
  }
  if (fpIn == FPI_TRADE) {  // yes: choose one from my farm; no: it ends
    fpIn = FPI_NONE;
    if (askTap(x, y) != 1 || fpTr.st != TR_PICK) {
      fpTrCancel(FT_NO);
      return true;
    }
    if (fpFi != fpTrFi) openFriendMenu((uint8_t)fpTrFi);
    fpTrPage = 0;
    fpStage = FP_TRADE_PICK;
    tapGuard(600);  // la rejilla sale bajo el "si": el toque siguiente elegia a uno sin verlo
    sfxPlay(SFX_TAP);
    return true;
  }
  if (fpIn == FPI_RACE || fpIn == FPI_GYM) {
    uint8_t kind = fpInInv.kind;
    fpIn = FPI_NONE;
    if (askTap(x, y) != 1) {
      fpAnswerInvite(fpInFi, kind, FW_NO);
      return true;
    }
    const char *why = fpSportsBlocked();
    if (why) {
      toast(why);
      fpAnswerInvite(fpInFi, kind, FW_CANT);
      return true;
    }
    sfxPlay(SFX_TAP);
    fpAnswerInvite(fpInFi, kind, FW_OK);
    fpWaitHost = fpInFi;
    fpWaitUntil = now + (kind == FK_RACE ? 15000 : 180000);  // the gym: the other chooses team and order
    return true;
  }
  if (fpGiftAsk >= 0) {
    uint8_t it = (uint8_t)fpGiftAsk;
    fpGiftAsk = -1;
    if (askTap(x, y) != 1 || fpFi < 0 || !pet.bag[it]) return true;
    uint32_t tx = esp_random();
    uint8_t b[5];
    fPutGift(b, tx, it);
    if (!linkSendGame(fpFi, FM_GIFT, b, sizeof(b), true)) {
      toast(T(S_FR_GONE));
      return true;
    }
    if (!fpTest) {
      pet.bag[it]--;  // fuera de la mochila mientras el otro decide (si no lo coge, vuelve)
      pet.markDirty();  // sin guardar ya: si se apaga esperando, vuelve con el (una copia, nunca una perdida)
    }
    fpGift.start(tx, it, now);
    sfxPlay(SFX_TAP);
    return true;
  }
  if (fpGift.on || fpWaitHost >= 0) return true;  // waiting: the tap does nothing
  if (timeLeft(fpMsgUntil)) {
    fpMsgUntil = 0;
    return true;
  }
  return false;
}

// swiping with something on top: cancels the question (like a no)
bool friendOverlaySwipe() {
  if (fpIn == FPI_GIFT) {
    fpAnswerGift(fpInFi, fpInTx, false);
    fpIn = FPI_NONE;
    return true;
  }
  if (fpIn == FPI_RACE || fpIn == FPI_GYM) {
    fpAnswerInvite(fpInFi, fpInInv.kind, FW_NO);
    fpIn = FPI_NONE;
    return true;
  }
  if (fpIn == FPI_TRADE) {
    fpIn = FPI_NONE;
    fpTrCancel(FT_NO);
    return true;
  }
  if (fpGiftAsk >= 0) {
    fpGiftAsk = -1;
    return true;
  }
  if (fpWaitHost >= 0) {  // I don't want to wait any more
    friendCancel(fpWaitHost);
    fpWaitHost = -1;
    gymsHelperEnd();
    return true;
  }
  if (timeLeft(fpMsgUntil)) {  // como el toque: quita el aviso (debajo puede haber una pregunta)
    fpMsgUntil = 0;
    return true;
  }
  return fpGift.on;  // el regalo espera su respuesta (o el plazo)
}

// ---------- drawing ----------

static void fpMenuRow(int row, uint16_t fill, const char *const *icon, bool on, StrId title, const char *sub) {
  hubRowAt(FPM_Y0 + row * FPM_STEP, FPM_H, fill, icon, on, T(title), sub);
}

static void renderFriendMenu() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  const char *n = friendName(fpFi);
  setCur(centerX(n, 3), 50);
  printT(n);
  bool cerca = fpPeer(fpFi) != nullptr;
  char ph[24];
  snprintf(ph, sizeof(ph), T(S_FR_PHOTO_SUB_FMT), (unsigned)fpPhotoN);
  const bool on[FPM_ROWS] = { cerca && fpHas(fpFi, CAP_PLAY), cerca && fpHas(fpFi, CAP_GIFT), cerca && fpHas(fpFi, CAP_TRADE),
                              cerca && fpHas(fpFi, CAP_RACE), cerca && fpHas(fpFi, CAP_GYM), true };
  const char *old = cerca ? T(S_FR_OLD) : T(S_FR_GONE);
  fpMenuRow(FPM_PLAY, C565(0xf8, 0xd0, 0xc8), SPR_ICON_PLAY, on[FPM_PLAY], S_FR_PLAY, on[FPM_PLAY] ? T(S_FR_PLAY_SUB) : old);
  fpMenuRow(FPM_GIFT, 0xFF2E, SPR_ICON_CANDY, on[FPM_GIFT], S_FR_GIFT, on[FPM_GIFT] ? T(S_FR_GIFT_SUB) : old);
  fpMenuRow(FPM_TRADE, C565(0xb8, 0xe8, 0xb0), SPR_ICON_FARM, on[FPM_TRADE], S_FR_TRADE,
            on[FPM_TRADE] ? T(S_FR_TRADE_SUB) : old);
  fpMenuRow(FPM_RACE, 0xB6F2, SPR_ICON_TROPHY, on[FPM_RACE], S_FR_RACE, on[FPM_RACE] ? T(S_FR_RACE_SUB) : old);
  fpMenuRow(FPM_GYM, 0xAEFF, SPR_ICON_GYM, on[FPM_GYM], S_FR_GYM, on[FPM_GYM] ? T(S_FR_GYM_SUB) : old);
  fpMenuRow(FPM_PHOTO, C565(0xd8, 0xd8, 0xf8), SPR_ICON_STAR, on[FPM_PHOTO], S_FR_PHOTO, ph);
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 398);
  printT(T(S_SWIPE_R_BACK));
}

// fireworks: rings of dots that open up
static void fpFireworks(int cx, int cy, uint32_t t) {
  static const uint16_t COL[4] = { C565(0xf8, 0x60, 0x60), C565(0xf8, 0xd0, 0x40), C565(0x60, 0xc0, 0xf8),
                                   C565(0x90, 0xe0, 0x70) };
  for (int ring = 0; ring < 3; ring++) {
    int r = (int)(t / 6) - ring * 30;
    if (r <= 0 || r > 150) continue;
    for (int k = 0; k < 12; k++) {
      float a = k * 0.5236f + ring * 0.26f;
      gfx->fillCircle(cx + (int)(cosf(a) * r), cy + (int)(sinf(a) * r * 0.8f), 4, COL[(k + ring) & 3]);
    }
  }
}

// ---------- playing together ----------
// Three games in a row of FRIEND_PLAY_SEG ms with the same script on both boards (they start at the
// same time): running (one chases the other until catching it), passing the ball and dancing. The one with the
// lowest player number starts (chases and serves), so both screens tell the same thing. On each board the
// own companion appears on the left. A high five can be done at any time.
#define FRIEND_PLAY_SEG (FRIEND_PLAY_MS / 3)
#define FP_PASS_MS 1500   // the ball, from one to the other
static bool fpFirst() { return fpFi >= 0 && fpFi < (int8_t)linkFriendCount() && linkSelfId() < linkFriendAt(fpFi).pid; }

static float fpTri(float x) {  // 0 -> 1 -> 0 in each unit
  x -= floorf(x);
  return x < 0.5f ? x * 2 : 2 - x * 2;
}

static uint8_t fpCan(PmdMon &m, uint8_t a) { return m.has(a) ? a : (uint8_t)PMD_IDLE; }  // if it doesn't have that action, still

// running: the one in front crosses the meadow from side to side and the other follows ever closer
static float fpRunX(int32_t ms) { return 100 + 266 * fpTri(ms / 2600.0f); }

// ball (a pokeball icon): from x0 to x1 in an arc
static void fpBall(int x0, int x1, float f) {
  int x = x0 + (int)((x1 - x0) * f);
  int y = PET_GROUND - 80 - (int)(120 * sinf(f * 3.14159f));
  drawMap(SPR_ICON_PLAY, 16, x - 16, y - 16, 2, false);
}

// floating musical note
static void fpNote(int x, int y, uint16_t c) {
  gfx->fillCircle(x, y, 5, c);
  gfx->fillRect(x + 3, y - 18, 3, 18, c);
  gfx->fillRect(x + 3, y - 18, 10, 3, c);
}

static void fpLabel(const char *big, const char *small) {
  gfx->fillRoundRect(CX - 165, 322, 330, 68, 14, UI_WHITE);
  gfx->drawRoundRect(CX - 165, 322, 330, 68, 14, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(CX - textW(big, 3) / 2, 330);
  printT(big);
  setSize(2);
  gfx->setTextColor(UI_HINT);
  setCur(CX - textW(small, 2) / 2, 364);
  printT(small);
}

static void renderFriendPlay(uint32_t now) {
  drawBackground();
  uint32_t t = now - fpPlayT0;
  bool five = fpFiveAt && now - fpFiveAt < 1800;
  int seg = (int)(t / FRIEND_PLAY_SEG);
  int32_t ts = (int32_t)(t % FRIEND_PLAY_SEG);
  bool first = fpFirst();
  PmdMon &me = pmd, &fr = visitorPmd;
  int xm = 140, xf = 326;
  uint8_t am = PMD_IDLE, af = PMD_IDLE;
  StrId titulo = S_FR_RUN;
  if (five) {  // they high five: both to the centre
    xm = 190;
    xf = 276;
  } else if (seg == 0) {  // running: the first one chases; at the end it catches up
    titulo = S_FR_RUN;
    int32_t lag = 60 + 700 * (FRIEND_PLAY_SEG - ts) / FRIEND_PLAY_SEG;
    int32_t tt = ts < (int32_t)FRIEND_PLAY_SEG - 900 ? ts : (int32_t)FRIEND_PLAY_SEG - 900;  // at the end, still
    float lead = fpRunX(tt), chase = fpRunX(tt - lag);
    bool derecha = fpRunX(tt + 40) > lead;
    bool parados = ts >= (int32_t)FRIEND_PLAY_SEG - 900;
    uint8_t walk = derecha ? PMD_WALKR : PMD_WALKL;
    if (first) {  // I chase
      xm = (int)chase; xf = (int)lead;
    } else {
      xm = (int)lead; xf = (int)chase;
    }
    am = parados ? fpCan(me, PMD_HOP) : fpCan(me, walk);
    af = parados ? fpCan(fr, PMD_HOP) : fpCan(fr, walk);
    if (parados) {  // caught: "!" and a heart
      int xl = first ? xf : xm;
      gfx->fillRoundRect(xl - 14, PET_GROUND - 190, 28, 34, 8, UI_WHITE);
      gfx->setTextColor(UI_BAR_BAD);
      setSize(3);
      setCur(xl - textW("!", 3) / 2, PET_GROUND - 184);
      printT("!");
      drawMap(SPR_HEART, 32, (xm + xf) / 2 - 16, PET_GROUND - 170, 1, false);
    }
  } else if (seg == 1) {  // ball: the first serves (on the left on its board, on the right on the other)
    titulo = S_FR_CATCH;
    int32_t k = ts / FP_PASS_MS;
    float f = (ts % FP_PASS_MS) / (float)FP_PASS_MS;
    bool lanzaPrimero = (k % 2) == 0;
    bool lanzoYo = lanzaPrimero == first;
    int x0 = lanzoYo ? xm : xf, x1 = lanzoYo ? xf : xm;
    if (ts < (int32_t)FRIEND_PLAY_SEG - 600) {
      fpBall(x0, x1, f);
      uint8_t lanza = f < 0.25f ? PMD_ATTACK : PMD_IDLE, coge = f > 0.7f ? PMD_HOP : PMD_IDLE;
      am = lanzoYo ? fpCan(me, lanza) : fpCan(me, coge);
      af = lanzoYo ? fpCan(fr, coge) : fpCan(fr, lanza);
    }
  } else {  // dancing: they jump together, pose, spin and jump again
    titulo = S_FR_DANCE;
    xm = 175;
    xf = 291;
    uint8_t a = PMD_HOP;
    if (ts >= 2000 && ts < 3000) a = PMD_POSE;
    else if (ts >= 3000 && ts < 4500) a = ((ts / 180) & 1) ? PMD_WALKL : PMD_WALKR;  // spin
    am = fpCan(me, a);
    af = fpCan(fr, a == PMD_WALKL ? PMD_WALKR : a == PMD_WALKR ? PMD_WALKL : a);  // the spin, mirrored
    static const uint16_t NC[3] = { C565(0xf8, 0x60, 0x90), C565(0x60, 0x90, 0xf8), C565(0xf0, 0xb0, 0x30) };
    for (int k = 0; k < 3; k++) {
      int y = 250 - (int)((ts / 15 + k * 55) % 160);
      fpNote(CX - 70 + k * 70 + (int)(sinf(ts / 250.0f + k) * 10), y, NC[k]);
    }
  }
  if (me.loaded) drawPmdActM(me, am, xm, PET_GROUND, t, true, false, 3);
  if (fr.loaded) drawPmdActM(fr, af, xf, PET_GROUND, t, true, false, 3);
  if (five) {
    fpFireworks(CX, 170, now - fpFiveAt);
    fpLabel(T(S_FR_HIFIVE), T(S_FR_HIFIVE_HINT));
  } else {
    fpLabel(T(titulo), T(S_FR_HIFIVE_HINT));
  }
}

static int fpGiftItems(uint8_t out[ITEM_COUNT]) {
  int n = 0;
  for (int i = 0; i < ITEM_COUNT; i++)
    if (pet.bag[i]) out[n++] = (uint8_t)i;
  return n;
}

static void renderFriendGift() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_FR_GIFT_PICK), 2), 56);
  printT(T(S_FR_GIFT_PICK));
  uint8_t its[ITEM_COUNT];
  int n = fpGiftItems(its);
  if (!n) {
    gfx->setTextColor(UI_HINT);
    setCur(centerX(T(S_FR_GIFT_EMPTY), 2), CY - 8);
    printT(T(S_FR_GIFT_EMPTY));
  }
  if (fpGiftPage * 9 >= n) fpGiftPage = 0;
  for (int k = 0; k < 9 && fpGiftPage * 9 + k < n; k++) {
    uint8_t it = its[fpGiftPage * 9 + k];
    int x = FP_GRID_X + (k % 3) * FP_CELL, y = FP_GRID_Y + (k / 3) * FP_CELL;
    gfx->fillRoundRect(x + 4, y + 4, FP_CELL - 8, FP_CELL - 8, 12, UI_WHITE);
    gfx->drawRoundRect(x + 4, y + 4, FP_CELL - 8, FP_CELL - 8, 12, UI_TRACK);
    drawItemIcon(it, x + 24, y + 10);
    char c[8];
    snprintf(c, sizeof(c), "x%u", pet.bag[it]);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(x + FP_CELL / 2 - textW(c, 2) / 2, y + 64);
    printT(c);
  }
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 396);
  printT(T(S_SWIPE_R_BACK));
}

static void renderFriendPhotos() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_FR_PHOTO), 3), 44);
  printT(T(S_FR_PHOTO));
  if (!fpPhotoN) {
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_FR_NO_PHOTOS), 2), CY - 8);
    printT(T(S_FR_NO_PHOTOS));
  }
  for (int k = 0; k < 4; k++) {
    FriendPhoto p;
    if (!photoGet(fpPhotoPage * 4 + k, p)) break;
    int y = FP_PH_Y + k * FP_PH_RH;
    gfx->fillRoundRect(FP_PH_X, y, FP_PH_W, FP_PH_RH - 6, 10, UI_WHITE);
    const uint8_t *a = p.mySpecies > 0 ? thumbs.get(p.mySpecies) : nullptr;
    const uint8_t *b = p.frSpecies > 0 ? thumbs.get(p.frSpecies) : nullptr;
    if (a) drawThumbIn(a, FP_PH_X + 4, y + 3, 1, false, 60);
    if (b) drawThumbIn(b, FP_PH_X + 58, y + 3, 1, false, 60);
    char d[24];
    albumDate(p.epoch, d, sizeof(d));
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(FP_PH_X + 126, y + 10);
    printT(shownName(p.name));
    gfx->setTextColor(UI_HINT);
    setCur(FP_PH_X + 126, y + 36);
    printT(d);
  }
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 396);
  printT(T(S_SWIPE_R_BACK));
}


// ---------- trade: choose one from the farm and the pair ----------
#define FPK_X0 (CX - 132)  // 3 x 3 farm cells
#define FPK_Y0 92
#define FPK_CELL 88
#define FPT_CARD_W 160     // the two cards: mine on the left
#define FPT_CARD_Y 92
#define FPT_CARD_H 184
#define FPT_BTN_Y 292
#define FPT_BTN_H 52

static void renderFriendTradePick() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_PICK_ONE), 2), 40);
  printT(T(S_PICK_ONE));
  if (fpTr.st == TR_PICK) {  // what they offer me, below
    PetRec r = fpRecOf(fpTr.theirRec, fpTr.theirLen);
    char nm[24], lv[12], l[40];
    fpRecName(r, nm, sizeof(nm));
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), fpRecLevel(r));
    snprintf(l, sizeof(l), "%s %s", nm, lv);
    gfx->setTextColor(UI_HINT);
    setCur(centerX(l, 2), 64);
    printT(l);
  }
  int n = farmHomeCount();
  if (!n) {
    gfx->setTextColor(UI_HINT);
    setCur(centerX(T(S_FARM_EMPTY), 2), CY - 8);
    printT(T(S_FARM_EMPTY));
  }
  if (fpTrPage * 9 >= n) fpTrPage = 0;
  for (int k = 0; k < 9 && fpTrPage * 9 + k < n; k++) {
    const FarmEntry &e = farmAt(farmHomeAt(fpTrPage * 9 + k));
    int x = FPK_X0 + (k % 3) * FPK_CELL, y = FPK_Y0 + (k / 3) * FPK_CELL;
    bool no = (fpTr.st == TR_PICK && fpTr.isBlocked(e.speciesId)) || outOnQuest(e.speciesId);
    gfx->fillRoundRect(x + 3, y + 3, FPK_CELL - 6, FPK_CELL - 6, 12, no ? UI_TRACK : UI_WHITE);
    gfx->drawRoundRect(x + 3, y + 3, FPK_CELL - 6, FPK_CELL - 6, 12, UI_TRACK);
    const uint8_t *th = thumbs.get(e.speciesId);
    if (th) drawThumbIn(th, x + 9, y + 1, 2, no, 70);
    char lv[12];
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), farmLevel(e, pet.lastSeenEpoch));
    gfx->setTextColor(no ? UI_HINT : UI_INK);
    setSize(2);
    setCur(x + FPK_CELL / 2 - textW(lv, 2) / 2, y + 66);
    printT(lv);
    if (e.shiny) {
      gfx->setTextColor(C565(0xe0, 0xa0, 0x10));
      setCur(x + FPK_CELL - 20, y + 8);
      printT("*");
    }
  }
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 372);
  printT(T(S_SWIPE_R_BACK));
}

// a card (without the drawing): name and level below, or "?" if not known yet
static void fpTradeCard(int cx, const PetRec *r) {
  int x = cx - FPT_CARD_W / 2;
  gfx->fillRoundRect(x, FPT_CARD_Y, FPT_CARD_W, FPT_CARD_H, 14, UI_WHITE);
  gfx->drawRoundRect(x, FPT_CARD_Y, FPT_CARD_W, FPT_CARD_H, 14, UI_TRACK);
  gfx->setTextColor(UI_INK);
  if (!r) {
    setSize(6);
    setCur(cx - textW("?", 6) / 2, FPT_CARD_Y + 50);
    printT("?");
    return;
  }
  char nm[24], lv[12];
  fpRecName(*r, nm, sizeof(nm));
  snprintf(lv, sizeof(lv), T(S_LVL_FMT), fpRecLevel(*r));
  int ts = textW(nm, 2) <= FPT_CARD_W - 8 ? 2 : 1;
  setSize(ts);
  setCur(cx - textW(nm, ts) / 2, FPT_CARD_Y + 134);
  printT(nm);
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(cx - textW(lv, 2) / 2, FPT_CARD_Y + 158);
  printT(lv);
}

static void fpTradeThumb(const PetRec &r, int cx) {
  const uint8_t *th = thumbs.get(r.speciesId);
  if (th) drawThumbIn(th, cx - 60, FPT_CARD_Y + 8, 3, false, 120);
}

static void renderFriendTrade(uint32_t now) {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_FR_TRADE), 3), 44);
  printT(T(S_FR_TRADE));
  const int xl = CX - 96, xr = CX + 96;
  bool sabe = fpTr.theirLen > 0 && (fpTr.st == TR_PAIR || fpTrDoneAt);
  PetRec mio = fpRecOf(fpTr.mineRec, fpTr.mineLen), suyo = fpRecOf(fpTr.theirRec, fpTr.theirLen);
  uint32_t t = fpTrDoneAt ? now - fpTrDoneAt : 0;
  float f = fpTrDoneAt ? (t >= 1200 ? 1.0f : t / 1200.0f) : 0;  // the celebration: the two cross over
  bool cruzado = f >= 1.0f;
  fpTradeCard(xl, cruzado ? &suyo : &mio);
  fpTradeCard(xr, sabe ? (cruzado ? &mio : &suyo) : nullptr);
  // arrows between the two cards
  gfx->fillTriangle(CX - 12, 160, CX + 4, 150, CX + 4, 170, UI_INK);
  gfx->fillTriangle(CX + 12, 196, CX - 4, 186, CX - 4, 206, UI_INK);
  fpTradeThumb(mio, xl + (int)((xr - xl) * f));
  if (sabe) fpTradeThumb(suyo, xr - (int)((xr - xl) * f));
  if (fpTrDoneAt) {
    fpFireworks(CX, 190, t);
    return;
  }
  if (fpTr.st == TR_PAIR && !fpTr.iOk) {  // the buttons: yes / no
    gfx->fillRoundRect(CX - 150, FPT_BTN_Y, 140, FPT_BTN_H, 14, UI_BAR_OK);
    gfx->fillRoundRect(CX + 10, FPT_BTN_Y, 140, FPT_BTN_H, 14, UI_BAR_BAD);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(CX - 80 - textW(T(S_FR_TRADE_GO), 2) / 2, FPT_BTN_Y + 18);
    printT(T(S_FR_TRADE_GO));
    setCur(CX + 80 - textW(T(S_NO), 2) / 2, FPT_BTN_Y + 18);
    printT(T(S_NO));
  } else if (fpTr.active()) {
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_FR_WAIT_FRIEND), 2), FPT_BTN_Y + 18);
    printT(T(S_FR_WAIT_FRIEND));
  }
  if (fpTr.active() && !fpTr.stored) {
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_SWIPE_R_BACK), 2), 372);
    printT(T(S_SWIPE_R_BACK));
  }
}

void renderFriend() {
  uint32_t now = millis();
  switch (fpStage) {
    case FP_PLAY: renderFriendPlay(now); wakeScreen(now); break;  // while watching it doesn't dim
    case FP_GIFT: renderFriendGift(); break;
    case FP_PHOTOS: renderFriendPhotos(); break;
    case FP_TRADE_PICK: renderFriendTradePick(); break;
    case FP_TRADE: renderFriendTrade(now); if (fpTrDoneAt) wakeScreen(now); break;
    default: renderFriendMenu();
  }
  friendDrawOverlay();
  drawToast();
  gfx->flush();
}

// ---------- touching ----------

void friendTap(int16_t x, int16_t y) {
  uint32_t now = millis();
  if (fpStage == FP_PLAY) {  // touching my companion (the left half): if the other does too, they high five
    if (x < CX && y > 110 && y < PET_GROUND + 20) {
      linkSendGame(fpFi, FM_TAP, nullptr, 0, false);
      if (fpFive.tapMine(now)) fpHighFive(now);
      else sfxPlay(SFX_TAP);
    }
    return;
  }
  if (fpStage == FP_GIFT) {
    if (x < FP_GRID_X || y < FP_GRID_Y) return;
    int c = (x - FP_GRID_X) / FP_CELL, r = (y - FP_GRID_Y) / FP_CELL;
    if (c > 2 || r > 2) return;
    uint8_t its[ITEM_COUNT];
    int n = fpGiftItems(its), k = fpGiftPage * 9 + r * 3 + c;
    if (k >= n) return;
    sfxPlay(SFX_TAP);
    fpGiftAsk = its[k];
    tapGuard(600);  // la pregunta sale bajo el dedo: un doble toque contestaba "si" sin verla
    return;
  }
  if (fpStage == FP_PHOTOS) return;
  if (fpStage == FP_TRADE_PICK) {  // a cell of my farm
    if (x < FPK_X0 || y < FPK_Y0) return;
    int c = (x - FPK_X0) / FPK_CELL, r = (y - FPK_Y0) / FPK_CELL;
    if (c > 2 || r > 2) return;
    int idx = farmHomeAt(fpTrPage * 9 + r * 3 + c);
    if (idx >= 0) fpTrChoose(idx, now);
    return;
  }
  if (fpStage == FP_TRADE) {  // yes / no
    if (fpTrDoneAt || fpTr.st != TR_PAIR || fpTr.iOk || y < FPT_BTN_Y || y > FPT_BTN_Y + FPT_BTN_H) return;
    if (x >= CX - 150 && x <= CX - 10) {
      fpIO.fi = fpTrFi;
      fpTr.confirm(fpIO, now);
      sfxPlay(SFX_TAP);
    } else if (x >= CX + 10 && x <= CX + 150) {
      fpTrCancel(FT_NO);
      toast(T(S_FR_TRADE_NO));
      fpStage = FP_MENU;
      tapGuard(600);  // un doble toque en "不" caia en la fila de 道馆
    }
    return;
  }
  // menu: 6 rows (the activities ones, closer together)
  if (x < FP_ROW_X || x >= FP_ROW_X + FP_ROW_W || y < FPM_Y0) return;
  int row = (y - FPM_Y0) / FPM_STEP;
  if (row >= FPM_ROWS || y - FPM_Y0 - row * FPM_STEP > FPM_H) return;
  if (row == FPM_PHOTO) {
    sfxPlay(SFX_TAP);
    fpPhotoPage = 0;
    fpStage = FP_PHOTOS;
    tapGuard(400);  // pantalla nueva bajo el dedo
    return;
  }
  static const uint32_t NEED[5] = { CAP_PLAY, CAP_GIFT, CAP_TRADE, CAP_RACE, CAP_GYM };
  if (!fpPeer(fpFi)) { toast(T(S_FR_GONE)); return; }
  if (!fpHas(fpFi, NEED[row])) { toast(T(S_FR_OLD)); return; }
  if (row == FPM_TRADE) {
    if (!farmReady() || !farmHomeCount()) { toast(T(S_FARM_EMPTY)); return; }
    if (fpTr.active()) { toast(T(S_FR_BUSY)); return; }
    sfxPlay(SFX_TAP);
    fpTrPage = 0;
    fpStage = FP_TRADE_PICK;
    tapGuard(600);
    return;
  }
  if (row == FPM_PLAY) {
    const char *why = fpWhyNot();
    if (why) { toast(why); return; }
    fpStartPlay(fpFi, true);
  } else if (row == FPM_GIFT) {
    sfxPlay(SFX_TAP);
    fpGiftPage = 0;
    fpStage = FP_GIFT;
    tapGuard(400);  // la rejilla sale bajo el dedo: un doble toque preguntaba por el regalo de debajo
  } else {
    const char *why = fpSportsBlocked();
    if (why) { toast(why); return; }
    sfxPlay(SFX_TAP);
    if (row == FPM_RACE) sportsWithFriend(fpFi);
    else gymsWithFriend(fpFi);
  }
}

void friendSwipe(int dir) {
  if (fpStage == FP_TRADE_PICK) {
    if (dir < 0) {  // izquierda: mas de la granja
      fpTrPage = (uint8_t)((fpTrPage + 1) * 9 < farmHomeCount() ? fpTrPage + 1 : 0);
    } else {        // derecha: lo dejo (si estaba contestando, es un no)
      if (fpTr.st == TR_PICK) {
        fpTrCancel(FT_NO);
        toast(T(S_FR_TRADE_NO));
      }
      fpStage = FP_MENU;
    }
    return;
  }
  if (fpStage == FP_TRADE) {
    if (dir <= 0 || fpTrDoneAt || fpTr.stored) return;  // saving or celebrating: wait
    if (fpTr.active()) {
      fpTrCancel(FT_NO);
      toast(T(S_FR_TRADE_NO));
    }
    fpStage = FP_MENU;
    return;
  }
  if (fpStage == FP_GIFT && dir < 0) {  // left: more items
    uint8_t its[ITEM_COUNT];
    int n = fpGiftItems(its);
    fpGiftPage = (uint8_t)((fpGiftPage + 1) * 9 < n ? fpGiftPage + 1 : 0);
    return;
  }
  if (fpStage == FP_PHOTOS) {
    if (dir < 0) {
      if ((fpPhotoPage + 1) * 4 < fpPhotoN) fpPhotoPage++;
    } else if (fpPhotoPage > 0) {
      fpPhotoPage--;
    } else {
      fpStage = FP_MENU;
    }
    return;
  }
  if (dir <= 0) return;
  if (fpStage != FP_MENU) {  // to the right: to the friend menu
    fpStage = FP_MENU;
    visitorPmd.unload();
    return;
  }
  closeFriendMenu();  // and from the menu, to "见面"
}
