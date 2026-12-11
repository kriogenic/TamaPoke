// Faraway friends (mailbox.h): the "好友" page (see "见面" and write to a friend) and the messenger
// that arrives on the main screen. Postcards and gifts are carried by a pokemon chosen by the sender
// (the companion or one from the farm: only shown, it doesn't leave its farm); it waits until
// it's tapped, shows what it brings, stays a few minutes and leaves. A visit is the friend's companion
// coming to say hello. Nothing gives points.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

enum : uint8_t { MU_LIST = 0, MU_FRIEND, MU_MESSENGER, MU_PHRASE, MU_STICKER, MU_ITEM,
                 MU_GUESTMODE, MU_GUESTSEND, MU_GUESTSWAP };
enum : uint8_t { MUR_VISIT = 0, MUR_CARD, MUR_GIFT, MUR_GUEST, MUR_ROWS };
static uint8_t muStage = MU_LIST, muFi = 0, muKind = MT_CARD, muPage = 0;
static int16_t muDex = 0;        // the chosen messenger
static uint8_t muShiny = 0;
static uint16_t muLevel = 1;
static uint8_t muPhrase = 0, muSticker = 0, muItem = 0;
static bool muAsk = false;       // "send it?" question
static uint16_t muVisitDay = 0;  // today's visits to each friend (at most MAIL_VISITS_DAY)
static uint8_t muVisits[LINK_FRIENDS];
#define MAIL_VISITS_DAY 3
#define MU_STAY_MS (3UL * 60 * 1000)  // how long the messenger stays after opening it

static const StrId PHRASE[MAIL_PHRASES] = { S_PH_HELLO, S_PH_MISS, S_PH_PLAY, S_PH_TOMORROW, S_PH_MORNING, S_PH_DREAMS,
                                            S_PH_THANKS, S_PH_CHEER, S_PH_BIRTHDAY, S_PH_HAPPY, S_PH_CHESS, S_PH_EVOLVED };
static const char *const *const STICKER[MAIL_STICKERS] = { SPR_ICON_LINK, SPR_ICON_STAR, SPR_ICON_PLAY, SPR_ICON_TROPHY,
                                                          SPR_ICON_FOOD, SPR_ICON_CANDY, SPR_ICON_FUN, SPR_ICON_FARM };

static uint64_t muPid() { return muFi < linkFriendCount() ? linkFriendAt(muFi).pid : 0; }

enum : uint8_t { MV_IN = 0, MV_WAIT, MV_OPEN, MV_STAY, MV_OUT };
static struct {
  bool on = false;
  uint8_t phase = MV_IN;
  int8_t dir = 1;
  float x = 0, goal = 0;
  uint32_t t0 = 0, until = 0, last = 0, wanderAt = 0;
  bool invite = false;
  bool voiced = false;  // una visita: su grabacion ya sono (al primer toque)
  MailMsg m;
} mv;
static uint32_t mvNextTry = 0;
static bool muDeclineAsk = false;  // "下次吧" pide un si: dos toques seguidos sobre el mensajero contestaban sin verlo

static uint8_t muMode = GS_STAY;
static int muSelected = -2;  // -1 es el compañero, el resto son indices de granja
static uint64_t muInviteTo = 0;

static bool muKnownFriend(uint64_t pid) {
  for (uint8_t i = 0; i < linkFriendCount(); i++)
    if (linkFriendAt(i).pid == pid) return true;
  return false;
}

static uint16_t muInviteDeadline(const MailMsg &m) { return m.item | ((uint16_t)m.qty << 8); }

// una invitacion que aun no ha caducado (aunque ahora no se pueda contestar)
static bool muInviteAlive(const MailMsg &m, uint32_t wall) {
  int16_t left = guestHourDiff(muInviteDeadline(m), guestHour(wall));
  // el plazo mas largo (estar) es la hora siguiente + 12, con margen por si un reloj va una o dos
  // horas por delante (cambio de hora aun sin bajar): mas lejos no es una invitacion de verdad
  return wall && m.type == MT_CARD && guestKind(m.gx) == GX_INVITE && m.phrase == 2 && left > 0 && left <= 16 &&
         muKnownFriend(m.from);
}

// y se puede contestar ya: con uno de viaje no (espera a que vuelva, o se contesta sola: muDeclineWhileAway)
// sin su buzon no se le puede contestar (ni "选一个" ni "下次吧"): se guarda sin enseñarla, y sale si os
// veis antes de que caduque. Enseñada, el mensajero no se iba y tapaba el resto del correo horas
static bool muValidInvite(const MailMsg &m, uint32_t wall) {
  return !gst.abroad.on && mailFriendReady(m.from) && muInviteAlive(m, wall);
}

// su mensajero espera hasta que le contesten o caduque (un toque fuera del panel no la aparta: antes
// se iba 15 min y el niño no encontraba donde contestar). Por turnos: la siguiente a la ultima que se
// cerro sin contestar (muTurnId); si no, la mas antigua tapaba a las de otros amigos hasta caducar
static uint32_t muTurnId = 0;

static bool muFindInvite(MailMsg &m, uint32_t wall) {
  // con un huevo o sin compañero la principal no tiene sitio para el mensajero: espera a que nazca
  if (!wall || gst.abroad.on || pet.isEgg() || pet.vacant) return false;
  bool have = false, after = false;
  MailMsg c;
  for (uint8_t skip = 0; mailFindArrival(GX_INVITE, c, skip); skip++) {
    bool ok = muValidInvite(c, wall);
    if (ok && after) { m = c; return true; }
    if (ok && !have) { m = c; have = true; }
    if (c.id == muTurnId) after = true;
  }
  return have;
}

// lo que el mensajero corriente no enseña como postal: una invitacion que aun no caduco (tambien con el
// nuestro de viaje: al volver se puede contestar), cualquier "voy" (lo decide guestReplies: se recibe o
// se devuelve) y, sin hora, cualquier correo de estancias (aun no se sabe si vale; como postal se perdia)
static bool muHeldBack(const MailMsg &m, uint32_t wall) {
  if (m.type != MT_CARD || guestKind(m.gx) == GX_NORMAL) return false;
  return !wall || guestKind(m.gx) == GX_GUEST || (guestKind(m.gx) == GX_INVITE && muInviteAlive(m, wall));
}

void openFriends() {
  if (pet.ceremony) return;
  linkFriendsLoad();
  friendsOpen = true;
  muStage = MU_LIST;
  muAsk = false;
}

static void closeFriends() { friendsOpen = false; }

static bool muCanReplace(int idx) {
  int16_t dex = farmAt(idx).speciesId;
  return dex != pet.speciesId && !guestAbroad(dex) && !outOnQuest(dex);
}

static bool muHasReplacement() {
  if (!farmReady()) return false;
  for (int idx = 0; idx < farmCount(); idx++)
    if (muCanReplace(idx)) return true;
  return false;
}

// Cuenta y recoge una pagina en la misma pasada. -1 representa al compañero.
static int muRoster(uint8_t stage, int first, int *indices, int cap) {
  int n = 0;
  for (int idx = -1; idx < (farmReady() ? farmCount() : 0); idx++) {
    if (idx == -1) {
      if (stage == MU_GUESTSWAP || pet.vacant) continue;
      if (stage != MU_GUESTSEND && (pet.isEgg() || guestCompanionAbroad())) continue;
    } else if (stage == MU_GUESTSWAP) {
      if (!muCanReplace(idx)) continue;
    } else if (stage != MU_GUESTSEND && guestAbroad(farmAt(idx).speciesId)) continue;
    if (n >= first && n - first < cap) indices[n - first] = idx;
    n++;
  }
  return n;
}

static int muCandidates() { return muRoster(muStage, 0, nullptr, 0); }

static void muCandidate(int idx, int16_t &dex, uint8_t &shiny, uint16_t &lv) {
  if (idx < 0) {
    dex = pet.speciesId;
    shiny = pet.shiny;
    lv = pet.level();
  } else {
    const FarmEntry &e = farmAt(idx);
    dex = e.speciesId;
    shiny = e.shiny;
    lv = farmLevel(e, pet.lastSeenEpoch);
  }
}

static const char *muSendReason(int idx) {
  if (idx >= 0) {
    if (!farmReady() || idx >= farmCount()) return T(S_NEED_SD);
    int16_t dex = farmAt(idx).speciesId;
    if (guestAbroad(dex)) return guestAbroadText(dex);
    return outOnQuest(dex) ? T(S_AWAY) : nullptr;
  }
  if (pet.isEgg() || pet.vacant) return T(S_HATCH_FIRST);
  if (guestCompanionAbroad()) return guestAbroadText(pet.speciesId);
  if (pet.questAway()) return T(S_AWAY);
  if (pet.ceremony) return T(S_FAREWELL);
  if (pet.evolving()) return T(S_EVOLVING);
  if (!farmReady()) return T(S_NEED_SD);
  if (pet.inFarm(pet.speciesId)) return T(S_FARM_HAS_ONE);
  return muHasReplacement() ? nullptr : T(S_G_NEED_COMP);
}

static const StrId MU_MODE_NAME[] = { S_G_STAY, S_G_NIGHT, S_G_WORK };
static const uint8_t MU_START_HOUR[] = { 7, 12, 6 };
static const uint8_t MU_MODE_STICKER[] = { 2, 1, 3 };

static void muBackText(char *out, size_t cap, uint16_t end, uint32_t wall) {
  uint32_t back = guestHourToWall(end, wall);
  int days = (int)(back / 86400) - (int)(wall / 86400);
  StrId fmt = days == 0 ? S_G_TODAY_FMT : days == 1 ? S_G_TOMORROW_FMT : S_G_LATER_FMT;
  snprintf(out, cap, T(fmt), (unsigned)(back / 3600 % 24));
}

// El aviso puede durar varios dibujos; su texto conserva la memoria hasta el siguiente toque.
static const char *muHostStatus(uint32_t wall) {
  static char status[128];
  if (gst.here.on) {
    snprintf(status, sizeof(status), T(S_G_STAYING_FMT), dexName(gst.here.dex));
  } else if (gst.pending.id && gst.pending.late) {  // ya no puede contestar; aun puede llegar lo que mando a tiempo
    snprintf(status, sizeof(status), T(S_G_LATE_FMT), guestFriendName(gst.pending.to));
  } else if (gst.pending.id) {
    uint32_t base = wall ? wall : gst.lastInviteAt;  // reloj sin confirmar: el plazo, desde cuando se invito
    if (!base) {
      snprintf(status, sizeof(status), T(S_G_LATE_FMT), guestFriendName(gst.pending.to));
    } else {
      unsigned hour = guestHourToWall(gst.pending.deadline, base) / 3600 % 24;
      snprintf(status, sizeof(status), T(S_G_WAIT_FMT), guestFriendName(gst.pending.to), hour);
    }
  } else if (wall && !guestCooldownOver(gst.lastInviteAt, wall)) {
    uint32_t elapsed = wall > gst.lastInviteAt ? wall - gst.lastInviteAt : 0;
    unsigned left = (86400 - elapsed + 3599) / 3600;
    snprintf(status, sizeof(status), T(S_G_AGAIN_FMT), left);
  } else if (guestDeclinedPid && guestDeclinedPid == muPid()) {
    snprintf(status, sizeof(status), T(S_G_DECLINED_FMT), guestFriendName(guestDeclinedPid));
  } else return T(S_G_READY);
  return status;
}

static const char *muInviteReason(uint32_t wall) {
  if (!wifiHasCreds()) return T(S_ML_NO_WIFI);
  if (!wall) return T(S_TIME_UNSET);
  if (gst.here.on || gst.pending.id || !guestCooldownOver(gst.lastInviteAt, wall)) return muHostStatus(wall);
  if (pet.isEgg() || pet.vacant) return T(S_NO_PARTNER);
  if (pet.questAway()) return T(S_AWAY);
  return nullptr;
}

static int muItems(uint8_t out[ITEM_COUNT]) {
  int n = 0;
  for (int i = 0; i < ITEM_COUNT; i++)
    if (pet.bag[i]) out[n++] = (uint8_t)i;
  return n;
}

// ---------- drawing the page ----------

static void muTitle(const char *t) {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  uint8_t ts = textW(t, 3) <= 260 ? 3 : 2;  // at the top the circle is narrow: if it doesn't fit, smaller
  setSize(ts);
  setCur(centerX(t, ts), ts == 3 ? 44 : 50);
  printT(t);
}

static void muFooter(const char *t, bool pill) {
  setSize(2);
  if (pill) {
    int w = textW(t, 2) + 36;
    gfx->fillRoundRect(CX - w / 2, 388, w, 34, 14, UI_BAR_OK);
    gfx->setTextColor(UI_WHITE);
    setCur(CX - textW(t, 2) / 2, 397);
  } else {
    gfx->setTextColor(UI_HINT);
    setCur(centerX(t, 2), 396);
  }
  printT(t);
}

static void muFit(const char *text, int cx, int y, int width, uint8_t size) {
  while (size > 1 && textW(text, size) > width) size--;
  setSize(size);
  setCur(cx - textW(text, size) / 2, y);
  printT(text);
}

static void muGuestRow(int row, uint16_t fill, const char *const *icon, const char *title, const char *sub) {
  int y = HUB_ROW_Y0 + row * HUB_ROW_STEP;
  hubRow(row, fill, icon, true, "", "");
  int x = HUB_ROW_X + 72, width = HUB_ROW_W - 84;
  uint8_t size = textW(title, 3) <= width ? 3 : 2;
  setSize(size);
  setCur(x, y + 5);
  printT(title);
  setSize(textW(sub, 2) <= width ? 2 : 1);
  setCur(x, y + 34);
  printT(sub);
}

static void renderFriendsList() {
  muTitle(T(S_HUB_LINK));
  hubRow(0, C565(0xd8, 0xd8, 0xf8), SPR_ICON_LINK, true, T(S_LINK_TITLE), T(S_HUB_LINK_HINT));
  uint8_t n = linkFriendCount();
  if (!n) {
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_ML_NO_FRIENDS), 2), 190);
    printT(T(S_ML_NO_FRIENDS));
  }
  for (uint8_t i = 0; i < n && i < 4; i++) {
    const LinkFriend &f = linkFriendAt(i);
    bool listo = mailFriendReady(f.pid);
    char sub[128];
    if (gst.abroad.on && gst.abroad.host == f.pid) {
      uint32_t w = guestNow();
      if (!w) w = pet.lastSeenEpoch;  // reloj sin confirmar: el mismo con el que acaba la visita (guestTick)
      if (gst.abroad.arrived && w) {
        int left = guestHourDiff(gst.abroad.end, guestHour(w));
        snprintf(sub, sizeof(sub), T(S_G_AT_FMT), dexName(gst.abroad.dex), (unsigned)(left > 0 ? left : 0));  // el amigo ya es el titulo
      } else {
        snprintf(sub, sizeof(sub), T(S_G_TRAVEL_FMT), dexName(gst.abroad.dex));
      }
      muGuestRow(i + 1, 0xB6F2, SPR_ICON_PLAY, shownName(f.name), sub);
      continue;
    }
    uint8_t enCamino = mailOutCount(f.pid);
    if (!listo) snprintf(sub, sizeof(sub), "%s", T(S_ML_NEED_MEET));
    else if (enCamino) snprintf(sub, sizeof(sub), T(S_ML_ONWAY_FMT), (unsigned)enCamino);
    else snprintf(sub, sizeof(sub), "%s", T(S_ML_READY));
    hubRow(i + 1, 0xB6F2, SPR_ICON_PLAY, listo, shownName(f.name), sub);
  }
  muFooter(T(S_ML_SYNC), true);
}

static void renderFriendMail() {
  muTitle(guestFriendName(muPid()));
  hubRow(MUR_VISIT, C565(0xf8, 0xd0, 0xc8), SPR_ICON_LINK, !pet.isEgg(), T(S_ML_VISIT), T(S_ML_VISIT_SUB));
  hubRow(MUR_CARD, 0xFF2E, SPR_ICON_STAR, true, T(S_ML_CARD), T(S_ML_CARD_SUB));
  hubRow(MUR_GIFT, 0xB6F2, SPR_ICON_CANDY, true, T(S_ML_GIFT), T(S_FR_GIFT_SUB));
  muGuestRow(MUR_GUEST, 0xAEFF, SPR_ICON_PLAY, T(S_G_INVITE), muHostStatus(guestNow()));
  uint8_t enCamino = mailOutCount(muPid());
  if (enCamino) {
    char t[40];
    snprintf(t, sizeof(t), T(S_ML_ONWAY_FMT), (unsigned)enCamino);
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(t, 2), 348);
    printT(t);
  }
  muFooter(T(S_ML_SYNC), true);
}

static void renderGuestModes() {
  muTitle(T(S_G_INVITE));
  uint32_t wall = guestNow();
  for (int m = 0; m < 3; m++) {
    bool on = wall && guestCanInviteAt(m, wall);
    int y = 92 + m * 92, x = 112;
    uint16_t bg = on ? UI_WHITE : UI_TRACK;
    gfx->fillRoundRect(72, y, 322, 80, 18, bg);
    gfx->drawRoundRect(72, y, 322, 80, 18, UI_INK);
    uint16_t yellow = on ? UI_BAR_WARN : UI_HINT;
    if (m == GS_WORK) {
      gfx->fillCircle(x, y + 38, 17, yellow);
      gfx->fillRect(x - 19, y + 39, 38, 18, bg);
      gfx->fillRoundRect(x - 23, y + 38, 46, 6, 3, yellow);
    } else if (m == GS_NIGHT) {
      gfx->fillCircle(x, y + 40, 20, yellow);
      gfx->fillCircle(x + 10, y + 30, 17, bg);
    } else {
      gfx->fillCircle(x - 6, y + 31, 12, yellow);
      drawMap(SPR_ICON_PLAY, 16, x - 4, y + 38, 2, !on);
    }
    gfx->setTextColor(on ? UI_INK : UI_HINT);
    muFit(T(MU_MODE_NAME[m]), 261, y + 13, 246, 3);
    char line[128];
    if (on) muBackText(line, sizeof(line), guestEndHour(m, wall), wall);
    else snprintf(line, sizeof(line), T(S_G_FROM_FMT), (unsigned)MU_START_HOUR[m]);
    muFit(line, 261, y + 49, 246, 2);  // 20 letras a tamaño 2 (el icono acaba en x=135)
  }
  muFooter(T(S_SWIPE_R_BACK), false);
}

static void renderMessengers() {
  bool swap = muStage == MU_GUESTSWAP, send = muStage == MU_GUESTSEND;
  muTitle(T(swap ? S_G_NEW_COMP : send ? S_WHO_GOES : S_ML_PICK_MSGR));
  int idx[9], first = muPage * 9;
  int n = muRoster(muStage, first, idx, 9);
  if (first && first >= n) {
    muPage = first = 0;
    n = muRoster(muStage, first, idx, 9);
  }
  for (int k = 0; k < 9 && first + k < n; k++) {
    int16_t dex;
    uint8_t sh;
    uint16_t lv;
    muCandidate(idx[k], dex, sh, lv);
    bool dim = send && muSendReason(idx[k]);
    int x = FARM_X0 + (k % 3) * FARM_CELL, y = FARM_Y0 + 12 + (k / 3) * FARM_CELL;
    gfx->fillRoundRect(x + 4, y + 4, FARM_CELL - 8, FARM_CELL - 8, 14, dim ? UI_TRACK : UI_WHITE);
    if (dex < 1) drawMap(SPR_EGG, SPRITE_H, x + (FARM_CELL - 64) / 2, y + (FARM_CELL - 64) / 2, 2, true);
    else {
      const uint8_t *t = thumbs.get(dex);
      if (t) drawThumbIn(t, x, y, 2, dim, FARM_CELL);
      else {
        gfx->setTextColor(UI_INK);
        muFit(dexName(dex), x + FARM_CELL / 2, y + 40, FARM_CELL - 10, 2);
      }
    }
    if (sh) {
      gfx->setTextColor(UI_BAR_WARN);
      setSize(2);
      setCur(x + FARM_CELL - 22, y + 8);
      printT("*");
    }
  }
  if (swap && n > 9) {
    char page[16];
    snprintf(page, sizeof(page), "%u/%u", (unsigned)muPage + 1, (unsigned)((n + 8) / 9));
    muFooter(page, false);
  } else if (!swap) muFooter(T(S_SWIPE_R_BACK), false);
}

static void renderPhrases() {
  muTitle(T(S_ML_PICK_PHRASE));
  for (int k = 0; k < 6; k++) {
    int i = muPage * 6 + k;
    if (i >= MAIL_PHRASES) break;
    int y = 86 + k * 48;
    gfx->fillRoundRect(CX - 165, y, 330, 42, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 165, y, 330, 42, 12, UI_TRACK);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - textW(T(PHRASE[i]), 2) / 2, y + 12);
    printT(T(PHRASE[i]));
  }
  muFooter(T(S_SWIPE_R_BACK), false);
}

static void renderStickers() {
  muTitle(T(S_ML_PICK_STICKER));
  for (int k = 0; k < MAIL_STICKERS; k++) {
    int x = CX - 168 + (k % 4) * 84, y = 130 + (k / 4) * 100;
    gfx->fillRoundRect(x + 4, y + 4, 76, 76, 14, UI_WHITE);
    drawMap(STICKER[k], 16, x + 18, y + 18, 3, false);
  }
  muFooter(T(S_SWIPE_R_BACK), false);
}

static void renderMailItems() {
  muTitle(T(S_FR_GIFT_PICK));
  uint8_t its[ITEM_COUNT];
  int n = muItems(its);
  if (!n) {
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_FR_GIFT_EMPTY), 2), CY - 8);
    printT(T(S_FR_GIFT_EMPTY));
  }
  if (muPage * 9 >= n) muPage = 0;
  for (int k = 0; k < 9 && muPage * 9 + k < n; k++) {
    uint8_t it = its[muPage * 9 + k];
    int x = CX - 144 + (k % 3) * 96, y = 96 + (k / 3) * 96;
    gfx->fillRoundRect(x + 4, y + 4, 88, 88, 12, UI_WHITE);
    drawItemIcon(it, x + 24, y + 10);
    char c[8];
    snprintf(c, sizeof(c), "x%u", pet.bag[it]);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(x + 48 - textW(c, 2) / 2, y + 64);
    printT(c);
  }
  muFooter(T(S_SWIPE_R_BACK), false);
}

static const char *muMessengerName(char *b, size_t cap) {
  if (muKind != MT_VISIT && muDex == pet.speciesId && pet.nick[0]) return pet.nick;
  snprintf(b, cap, "%s", dexName(muDex));
  return b;
}

void renderFriends() {
  switch (muStage) {
    case MU_FRIEND: renderFriendMail(); break;
    case MU_GUESTMODE: renderGuestModes(); break;
    case MU_GUESTSEND: case MU_GUESTSWAP: case MU_MESSENGER: renderMessengers(); break;
    case MU_PHRASE: renderPhrases(); break;
    case MU_STICKER: renderStickers(); break;
    case MU_ITEM: renderMailItems(); break;
    default: renderFriendsList();
  }
  if (muAsk) {  // ¿lo mando?
    char l1[128], nb[24];
    if (muStage == MU_GUESTMODE || muStage == MU_GUESTSEND) {
      char back[128];
      uint32_t wall = guestNow();
      if (muStage == MU_GUESTMODE)
        snprintf(l1, sizeof(l1), T(S_G_ASK_FMT), guestFriendName(muInviteTo));
      else
        snprintf(l1, sizeof(l1), T(S_G_GO_FMT), dexName(muDex), guestFriendName(mv.m.from));
      muBackText(back, sizeof(back), guestEndHour(muMode, wall), wall);
      drawAskBox("", "");
      gfx->setTextColor(UI_INK);
      muFit(l1, CX, 184, 324, 2);
      muFit(back, CX, 214, 324, 2);
    } else if (muKind == MT_VISIT) {
      snprintf(l1, sizeof(l1), T(S_ML_VISIT_Q_FMT), shownName(linkFriendAt(muFi).name));
      drawAskBox(l1, pet.nick[0] ? pet.nick : dexName(pet.speciesId));
    } else {
      snprintf(l1, sizeof(l1), T(S_ML_CARRIES_FMT), muMessengerName(nb, sizeof(nb)));
      drawAskBox(l1, T(S_ML_SEND_Q));
    }
  }
  drawToast();
  gfx->flush();
}

// ---------- touching ----------

static void muModeClosed(uint8_t mode) {
  static char from[64];
  snprintf(from, sizeof(from), T(S_G_FROM_FMT), (unsigned)MU_START_HOUR[mode]);
  toast(from);
}

static void muSendInvite() {
  if (guestClockShifted()) return;
  uint32_t wall = guestNow();
  const char *why = muInviteReason(wall);
  if (why) { toast(why); return; }
  if (!guestCanInviteAt(muMode, wall)) { muModeClosed(muMode); return; }
  if (!muInviteTo || muInviteTo != muPid() || !mailFriendReady(muInviteTo)) { toast(T(S_ML_NEED_MEET)); return; }
  uint16_t deadline = guestReplyDeadline(muMode, wall);
  MailMsg m;
  m.type = MT_CARD;
  m.gx = guestGx(GX_INVITE, muMode);
  m.phrase = 2;
  m.sticker = MU_MODE_STICKER[muMode];
  m.item = (uint8_t)deadline;
  m.qty = deadline >> 8;
  muCandidate(-1, m.species, m.shiny, m.level);
  uint32_t id;
  if (!mailSend(muInviteTo, m, &id, true)) { toast(T(S_ML_FULL)); return; }
  gst.lastInviteAt = wall;
  gst.pending.id = id;
  gst.pending.to = muInviteTo;
  gst.pending.mode = muMode;
  gst.pending.deadline = deadline;
  guestDeclinedPid = 0;
  guestSave();
  muStage = MU_FRIEND;
  toast(T(S_ML_SENT));
}

static void muFinishSwap() {
  gst.abroad.needSwap = 0;
  guestSave();
  if (friendsOpen && muStage == MU_GUESTSWAP) {
    closeFriends();
    tapGuard(600);  // la rejilla se va bajo el dedo: un doble toque daba a luz/jugar/baño del nuevo compañero
  }
}

// Tambien al arrancar: el cambio puede haber quedado pendiente despues de mandar el correo.
void guestSwapTick() {
  bool picker = friendsOpen && muStage == MU_GUESTSWAP;
  // las casillas se mueven solas (uno vuelve de una expedicion): el toque siguiente cogia a otro
  static int swapN = -1;
  int n = picker ? muCandidates() : -1;
  if (n >= 0 && swapN >= 0 && n != swapN) tapGuard(600);
  swapN = n;
  if (!gst.abroad.on || !gst.abroad.needSwap) {  // ya volvio (o se lo devolvieron) con el selector abierto
    if (picker) {
      closeFriends();
      tapGuard(600);  // se va solo, bajo el dedo
    }
    return;
  }
  if (pet.speciesId != gst.abroad.dex) { muFinishSwap(); return; }
  if (!farmReady()) return;  // la SD aun no (o falla al arrancar): el cambio espera, no se da por hecho
  if (!muHasReplacement()) {
    Serial.println("visita: sin relevo en la granja, se queda el companero");
    muFinishSwap();
    return;
  }
  if (!picker && mainScreenFree() && !screenOff && !dimStage && !pet.ceremony && !guestSceneOn()) {
    muStage = MU_GUESTSWAP;
    muAsk = false;
    muPage = 0;
    friendsOpen = true;
    tapGuard(800);  // sale justo despues del "si": el toque siguiente cambiaba de compañero sin verlo
  }
}

// el "下次吧" a una invitacion: nunca se bloquea; sin nadie que mandar (huevo, granja vacia) vuelve su propio
// mensajero. Sale, se apunta como contestada y se quita de la bandeja. false: la cola de salida, llena
static bool muSendDecline(const MailMsg &inv) {
  MailMsg m;
  m.type = MT_CARD;
  m.gx = guestGx(GX_DECLINE, guestMode(inv.gx));
  m.ackOf = inv.id;
  m.phrase = 3;
  if (!pet.isEgg() && !pet.vacant && !guestCompanionAbroad()) muCandidate(-1, m.species, m.shiny, m.level);
  else if (farmReady() && farmHomeCount() > 0) muCandidate(farmHomeAt(0), m.species, m.shiny, m.level);
  else {
    m.species = inv.species;
    m.shiny = inv.shiny;
    m.level = inv.level;
  }
  if (!mailSend(inv.from, m, nullptr, true)) return false;
  guestNoteAnswered(gst, inv.id);
  guestSave();
  mailPopArrivalId(inv.id);
  return true;
}

static void muReply(bool decline) {
  if (guestClockShifted()) return;
  if (!wifiHasCreds()) { toast(T(S_ML_NO_WIFI)); return; }
  uint32_t wall = guestNow();
  if (!wall) { toast(T(S_TIME_UNSET)); return; }
  if (!mv.on || !mv.invite || !muValidInvite(mv.m, wall)) return;
  // sin su buzon la respuesta no saldria nunca (y aqui ya se daba por ido): se contesta despues de "见面"
  if (!mailFriendReady(mv.m.from)) { toast(T(S_ML_NEED_MEET)); return; }
  uint8_t mode = guestMode(mv.m.gx);
  uint16_t end = 0;
  uint32_t id = 0;
  int idx = muSelected;
  MailMsg m;
  if (decline) {
    if (!muSendDecline(mv.m)) { toast(T(S_ML_FULL)); return; }
  } else {
    end = guestEndHour(mode, wall);
    m.type = MT_CARD;
    m.gx = guestGx(GX_GUEST, mode);
    m.ackOf = mv.m.id;
    m.item = (uint8_t)end;
    m.qty = end >> 8;
    m.phrase = 0;
    m.sticker = 2;
    const char *why = muSendReason(idx);
    if (why) { toast(why); return; }
    if ((idx < 0 ? pet.speciesId : farmAt(idx).speciesId) != muDex) return;
    muCandidate(idx, m.species, m.shiny, m.level);
    if (!mailSend(mv.m.from, m, &id, true)) { toast(T(S_ML_FULL)); return; }
    mailPopArrivalId(mv.m.id);
    gst.abroad = {};
    gst.abroad.on = 1;
    gst.abroad.dex = m.species;
    gst.abroad.shiny = m.shiny;
    gst.abroad.host = mv.m.from;
    gst.abroad.mode = mode;
    gst.abroad.msgId = id;
    gst.abroad.start = wall;
    gst.abroad.end = end;
    gst.abroad.needSwap = idx < 0;
    gst.abroad.fromFarm = idx >= 0;
    guestNoteAnswered(gst, mv.m.id);
    guestSave();
  }
  mv.invite = false;
  muDeclineAsk = false;
  mv.phase = MV_STAY;
  mv.t0 = millis();
  mv.until = mv.t0 + MU_STAY_MS;
  mv.wanderAt = mv.t0 + 6000;
  closeFriends();
  tapGuard(600);   // el panel o la pregunta se cierran bajo el dedo (si sale el selector, el suyo)
  guestSwapTick();
  toast(T(S_ML_SENT));
}

// Con el nuestro de viaje hasta despues del plazo no se puede contestar a tiempo: "下次吧" solo (sin esto
// salia como postal y el amigo esperaba, sin poder invitar a nadie, hasta el dia siguiente). Si vuelve
// antes, la invitacion espera (muHeldBack) y se contesta al volver
static void muDeclineWhileAway(uint32_t wall) {
  if (!wall || !gst.abroad.on) return;
  uint32_t back = guestHourToWall(gst.abroad.end, gst.abroad.start);
  MailMsg c;
  for (uint8_t skip = 0; mailFindArrival(GX_INVITE, c, skip); skip++) {
    if (!muInviteAlive(c, wall) || !mailFriendReady(c.from)) continue;
    if (back < guestHourToWall(muInviteDeadline(c), wall)) continue;
    if (muSendDecline(c)) Serial.println("estancia: invitacion con el nuestro de viaje: otra vez sera");
    return;  // una por vuelta (la bandeja ha cambiado)
  }
}

// Una invitacion que ya se contesto y vuelve a llegar (el amigo la reenvio antes de ver la respuesta, o
// salio de la lista de vistos): fuera, sin enseñarla otra vez
static void muDropAnswered() {
  MailMsg c;
  for (uint8_t skip = 0; mailFindArrival(GX_INVITE, c, skip);) {
    if (guestWasAnswered(gst, c.id)) mailPopArrivalId(c.id);
    else skip++;
  }
}

static void muSend() {
  MailMsg m;
  m.type = muKind;
  m.species = muDex;
  m.shiny = muShiny;
  m.level = muLevel;
  if (muKind == MT_CARD) {
    m.phrase = muPhrase;
    m.sticker = muSticker;
  } else if (muKind == MT_GIFT) {
    if (!pet.bag[muItem]) { toast(T(S_NONE_LEFT)); return; }
    m.item = muItem;
    m.qty = 1;
  }
  if (!wifiHasCreds()) { toast(T(S_ML_NO_WIFI)); return; }  // without Wi-Fi it would never go out (and the gift, 14 days away)
  if (!mailSend(muPid(), m)) { toast(T(S_ML_FULL)); return; }
  if (muKind == MT_GIFT && !friendTestMode()) {  // it leaves the bag now (if it doesn't arrive in 14 days, it comes back)
    pet.bag[muItem]--;
    pet.markDirty();
    // saved now, not on dimming: the outgoing queue is already in NVS, and a reboot before saving
    // the bag left the item in both (repeated gift)
    pet.flushSave();
  }
  if (muKind == MT_VISIT) muVisits[muFi]++;
  sfxPlay(SFX_MEDAL);
  toast(T(S_ML_SENT));
  muStage = MU_FRIEND;
}

void friendsTap(int16_t x, int16_t y) {
  if (muAsk) {
    muAsk = false;
    if (askTap(x, y) == 1) {
      tapGuard(500);  // la pregunta se va bajo el dedo (lo que abra despues pone el suyo)
      if (muStage == MU_GUESTMODE) muSendInvite();
      else if (muStage == MU_GUESTSEND) muReply(false);
      else muSend();
    }
    return;
  }
  bool footer = y >= 384 && abs(x - CX) < 110;
  if ((muStage == MU_LIST || muStage == MU_FRIEND) && footer) {  // "立即收发"
    sfxPlay(SFX_TAP);
    if (!wifiHasCreds()) { toast(T(S_ML_NO_WIFI)); return; }  // the network task does nothing without Wi-Fi
    mailSyncSoon();
    toast(T(S_ML_SYNCING));
    return;
  }
  if (muStage == MU_LIST) {
    if (x < HUB_ROW_X || x >= HUB_ROW_X + HUB_ROW_W || y < HUB_ROW_Y0) return;
    int row = (y - HUB_ROW_Y0) / HUB_ROW_STEP;
    if (row >= HUB_ROWS || y - HUB_ROW_Y0 - row * HUB_ROW_STEP > HUB_ROW_H) return;
    sfxPlay(SFX_TAP);
    if (row == 0) { openLink(); return; }  // "见面": the boards nearby
    if (row - 1 >= linkFriendCount()) return;
    if (!mailFriendReady(linkFriendAt(row - 1).pid)) { toast(T(S_ML_NEED_MEET)); return; }
    muFi = (uint8_t)(row - 1);
    muStage = MU_FRIEND;
    tapGuard(400);  // sus filas salen bajo el dedo: un doble toque abria "寄明信片" o "寄礼物"
    return;
  }
  if (muStage == MU_FRIEND) {
    if (x < HUB_ROW_X || x >= HUB_ROW_X + HUB_ROW_W || y < HUB_ROW_Y0) return;
    int row = (y - HUB_ROW_Y0) / HUB_ROW_STEP;
    if (row >= MUR_ROWS || y - HUB_ROW_Y0 - row * HUB_ROW_STEP > HUB_ROW_H) return;
    sfxPlay(SFX_TAP);
    muPage = 0;
    if (!wifiHasCreds()) { toast(T(S_ML_NO_WIFI)); return; }  // antes de elegir nada: sin Wi-Fi no saldria
    if (row == MUR_GUEST) {
      const char *why = muInviteReason(guestNow());
      if (why) { toast(why); return; }
      muInviteTo = muPid();
      muStage = MU_GUESTMODE;
      tapGuard(700);
    } else if (row == MUR_VISIT) {
      if (pet.isEgg()) { toast(T(S_NO_PARTNER)); return; }
      if (muVisitDay != pet.dayNow()) {
        muVisitDay = pet.dayNow();
        memset(muVisits, 0, sizeof(muVisits));
      }
      if (muVisits[muFi] >= MAIL_VISITS_DAY) { toast(T(S_ML_LIMIT)); return; }
      muKind = MT_VISIT;
      muDex = pet.speciesId;
      muShiny = pet.shiny;
      muLevel = pet.level();
      muAsk = true;
      tapGuard(600);
    } else {
      if (!muCandidates()) { toast(T(S_NO_PARTNER)); return; }
      muKind = row == MUR_CARD ? MT_CARD : MT_GIFT;
      muStage = MU_MESSENGER;
      tapGuard(400);  // cada pantalla nueva sale bajo el dedo: un doble toque elegia en la siguiente
    }
    return;
  }
  if (muStage == MU_GUESTMODE) {
    if (x < 72 || x > 394 || y < 92) return;
    int m = (y - 92) / 92;
    if (m > 2 || (y - 92) % 92 >= 80) return;
    if (!guestCanInviteAt(m, guestNow())) { muModeClosed(m); return; }
    muMode = m;
    muAsk = true;
    tapGuard(600);  // el "si" queda bajo las filas: un segundo toque seguido invitaba sin querer
    return;
  }
  if (muStage == MU_MESSENGER || muStage == MU_GUESTSEND || muStage == MU_GUESTSWAP) {
    if (x < FARM_X0 || y < FARM_Y0 + 12) return;
    int c = (x - FARM_X0) / FARM_CELL, r = (y - FARM_Y0 - 12) / FARM_CELL;
    if (c > 2 || r > 2) return;
    int i = muPage * 9 + r * 3 + c;
    int idx;
    if (i >= muRoster(muStage, i, &idx, 1)) return;
    sfxPlay(SFX_TAP);
    if (muStage == MU_GUESTSWAP) {
      if (!gst.abroad.needSwap || !muCanReplace(idx)) return;
      // si el cambio falla (la SD), el compañero se queda: el selector no puede quedarse sin salida
      if (!farmSwapIn(idx)) Serial.println("visita: no se pudo cambiar de companero, se queda");
      muFinishSwap();
      return;
    }
    if (muStage == MU_GUESTSEND) {
      const char *why = muSendReason(idx);
      if (why) { toast(why); return; }
      muSelected = idx;
      muCandidate(idx, muDex, muShiny, muLevel);
      muAsk = true;
      tapGuard(600);
      return;
    }
    muCandidate(idx, muDex, muShiny, muLevel);
    muPage = 0;
    muStage = muKind == MT_CARD ? MU_PHRASE : MU_ITEM;
    tapGuard(400);
    return;
  }
  if (muStage == MU_PHRASE) {
    if (y < 86 || abs(x - CX) > 165) return;
    int k = (y - 86) / 48, i = muPage * 6 + k;
    if (k > 5 || i >= MAIL_PHRASES || (y - 86) % 48 > 42) return;
    sfxPlay(SFX_TAP);
    muPhrase = (uint8_t)i;
    muStage = MU_STICKER;
    tapGuard(400);
    return;
  }
  if (muStage == MU_STICKER) {
    if (y < 130 || y >= 330 || x < CX - 168 || x >= CX + 168) return;
    int k = (x - (CX - 168)) / 84 + ((y - 130) / 100) * 4;
    if (k >= MAIL_STICKERS) return;
    sfxPlay(SFX_TAP);
    muSticker = (uint8_t)k;
    muAsk = true;
    tapGuard(600);  // el "si" queda justo bajo las pegatinas 4 y 5: un doble toque mandaba la postal
    return;
  }
  if (muStage == MU_ITEM) {
    if (x < CX - 144 || y < 96) return;
    int c = (x - (CX - 144)) / 96, r = (y - 96) / 96;
    if (c > 2 || r > 2) return;
    uint8_t its[ITEM_COUNT];
    int n = muItems(its), k = muPage * 9 + r * 3 + c;
    if (k >= n) return;
    sfxPlay(SFX_TAP);
    muItem = its[k];
    muAsk = true;
    tapGuard(600);  // el "si" queda bajo la segunda fila: un doble toque mandaba el regalo
  }
}

void friendsSwipe(int dir) {
  if (muAsk) { muAsk = false; return; }
  if (dir < 0) {  // izquierda: mas
    if (muStage == MU_MESSENGER || muStage == MU_GUESTSEND || muStage == MU_GUESTSWAP)
      muPage = (uint8_t)((muPage + 1) * 9 < muCandidates() ? muPage + 1 : 0);
    else if (muStage == MU_PHRASE) muPage = (uint8_t)((muPage + 1) * 6 < MAIL_PHRASES ? muPage + 1 : 0);
    else if (muStage == MU_ITEM) {
      uint8_t its[ITEM_COUNT];
      muPage = (uint8_t)((muPage + 1) * 9 < muItems(its) ? muPage + 1 : 0);
    }
    return;
  }
  if (muStage == MU_GUESTSWAP && gst.abroad.needSwap) return;
  muPage = 0;  // derecha: atras
  switch (muStage) {
    case MU_FRIEND: muStage = MU_LIST; break;
    case MU_GUESTMODE: case MU_MESSENGER: muStage = MU_FRIEND; break;
    case MU_PHRASE: case MU_ITEM: muStage = MU_MESSENGER; break;
    case MU_STICKER: muStage = MU_PHRASE; break;
    default: closeFriends();
  }
}

// ---------- the messenger on the main screen ----------

bool mailVisitorOn() { return mv.on; }

// the panel of what it brings is open: every touch is its
bool mailPanelOpen() { return mv.on && mv.phase == MV_OPEN; }

// where the messenger stays (its target), so the guest doesn't stand on top of it
bool mailVisitorSpot(float &x) {
  if (!mv.on || mv.phase == MV_OUT) return false;
  x = mv.goal;
  return true;
}

// the "点一下打开" label as it was drawn (drawMailVisitor): with a tall messenger it sits above
// y=120 and tapping it didn't open the letter (it petted the companion)
static int16_t mvLblX0 = 0, mvLblX1 = 0, mvLblY0 = 120;

static bool mvOnLabel(int16_t x, int16_t y) {
  return mv.phase == MV_WAIT && mvLblX1 > mvLblX0 && x >= mvLblX0 && x < mvLblX1 && y >= mvLblY0 && y < mvLblY0 + 28;
}

// a touch on the messenger or its label (the same box for mailVisitorTap, the guest and the gesture)
static bool mvNear(int16_t x, int16_t y) {
  if (y >= PET_GROUND + 10) return false;
  bool lbl = mv.phase == MV_WAIT && mvLblX1 > mvLblX0;
  if (mvOnLabel(x, y)) return true;
  // the companion comes first: whatever is closer to it is its (as with the guest, guestTouchAt)
  if (!gvAlone() && abs(x - (int)beh.x) < abs(x - (int)mv.x)) return false;
  return abs(x - (int)mv.x) < 70 && y > (lbl && mvLblY0 + 28 < 120 ? mvLblY0 + 28 : 120);
}

// what is drawn over the messenger (the companion's big button, the grass tuft with a prize) is theirs
static bool mvCovered(int16_t x, int16_t y) { return gvOnCta(x, y) || grassHitAt(x, y); }

bool mailVisitorHit(int16_t x, int16_t y, int &mx) {
  if (!mv.on || mv.phase == MV_OUT || !mvNear(x, y) || mvCovered(x, y)) return false;
  mx = mvOnLabel(x, y) ? x : (int)mv.x;  // its label is its even if the guest is closer
  return true;
}

// the finger started on the panel or on the messenger: it isn't a long press, a pet or a drag of the
// companion (holding "选一个" for 3 s opened the let-the-companion-go dialog, with "收进农场" under the finger)
bool mailHoldsTouch(int16_t x, int16_t y) {
  return mv.on && (mv.phase == MV_OPEN || (mvNear(x, y) && !gvOnCta(x, y)));  // the tuft only counts on a tap
}

// what it brings was already opened (a visit, a postcard or a gift in view): a game with the guest would
// cut it and it doesn't come back (it already left the tray)
bool mailVisitorBusy() { return mv.on && (mv.phase == MV_OPEN || mv.phase == MV_STAY || mv.m.type == MT_VISIT); }

void mailVisitorInfo() {  // MAIL INFO console
  if (mv.on) Serial.printf("mail: messenger #%d type %u phase %u x=%d target=%d (companion x=%d)\n", mv.m.species, mv.m.type,
                           mv.phase, (int)mv.x, (int)mv.goal, (int)beh.x);
}

static void mvLeave() {
  mv.on = false;
  muDeclineAsk = false;
  mailPmd.unload();
}

// que no se quede detras del compañero ni del invitado: el que espera puede estar horas y el bicho va y
// viene. Si su meta choca (y donde esta tambien), a un lado libre, el mas cercano (andando, sin saltar)
static void mvKeepClear() {
  float gx = 0;
  bool guest = guestSpot(gx);
  auto clear = [&](float p) { return fabsf(p - beh.x) >= 90 && (!guest || fabsf(p - gx) >= 90); };
  if (clear(mv.x) || clear(mv.goal)) return;
  float best = -1, cand[4] = { beh.x + 120, beh.x - 120, gx + 120, gx - 120 };
  for (int i = 0; i < (guest ? 4 : 2); i++) {
    float c = constrain(cand[i], 70.0f, 396.0f);
    if (clear(c) && (best < 0 || fabsf(c - mv.x) < fabsf(best - mv.x))) best = c;
  }
  if (best >= 0) {
    mv.goal = best;
    return;
  }
  bool dcha = mv.x >= beh.x;  // no hay sitio libre de los dos: al menos, a un lado del compañero
  if (dcha && beh.x + 120 > 396) dcha = false;
  else if (!dcha && beh.x - 120 < 70) dcha = true;
  mv.goal = constrain(dcha ? beh.x + 120 : beh.x - 120, 70.0f, 396.0f);
}

static void mvStart(const MailMsg &m, bool invite, uint32_t now) {
  mailPmd.load(m.species, m.shiny);
  mv.on = true;
  mv.m = m;
  mv.invite = invite;
  mv.voiced = false;
  mv.phase = MV_IN;
  mv.dir = random(2) ? 1 : -1;
  mv.x = mv.dir > 0 ? -50 : 516;
  mv.goal = beh.x - mv.dir * 110;
  if (mv.goal < 80) mv.goal = 80;
  if (mv.goal > 386) mv.goal = 386;
  mv.t0 = mv.last = now;
  muDeclineAsk = false;
  mvLblX0 = mvLblX1 = 0;  // aun sin cartel
  Serial.printf("correo: llega el mensajero #%d (tipo %u)\n", m.species, m.type);
}

void mailVisitTick(uint32_t now) {
  uint32_t wall = guestClock();  // el reloj de verdad: con GUEST TIME una invitacion se abria como postal
  muDropAnswered();
  muDeclineWhileAway(wall);
  if (mv.on && mv.invite && !muValidInvite(mv.m, wall)) {
    bool encima = (friendsOpen && muStage == MU_GUESTSEND) || mv.phase == MV_OPEN;  // tapaba la principal
    if (friendsOpen && muStage == MU_GUESTSEND) { muAsk = false; closeFriends(); }
    mvLeave();  // caducada: vuelve a su sitio como postal corriente
    if (encima) tapGuard(600);  // se cierra sola: el toque que ya venia no cae en la principal
  }
  if (friendsOpen && (muStage == MU_GUESTSEND || muStage == MU_GUESTSWAP)) return;
  // la despedida del invitado comparte la pantalla (cada uno su sprite): antes echaba al mensajero y una
  // visita o una postal ya abierta no volvia
  if (!mainScreenFree() || pet.ceremony || guestSceneOn() || guestReportOn()) {
    if (mv.on) mvLeave();
    return;
  }
  // la invitacion solo aparta a un mensajero cuyo correo aun esta sin abrir (vuelve luego); una
  // visita ya ha llegado (se borro al llegar) y se perderia
  bool cede = mv.on && !mv.invite && (mv.phase == MV_IN || mv.phase == MV_WAIT) && mv.m.type != MT_VISIT;
  if (!screenOff && !dimStage && !vis.on && (int32_t)(now - mvNextTry) >= 0 && (!mv.on || cede)) {
    mvNextTry = now + 3000;
    MailMsg head, invite;
    if (mailPeekArrival(head)) {
      // Una postal sin abrir puede esperar horas: se hace sitio para el sobre de colores.
      if (!mv.on) linkFriendsLoad();
      if (muFindInvite(invite, wall)) {
        mvStart(invite, true, now);
        return;
      }
      if (!mv.on && !pet.isEgg()) {
        for (uint8_t i = 0; mailPeekArrival(head, i); i++) {
          if (muHeldBack(head, wall)) continue;
          if (head.species < 1 || head.species > PET_DEX_MAX) mailPopArrivalId(head.id);
          else mvStart(head, false, now);
          return;
        }
      }
    }
  }
  if (!mv.on) return;
  float dt = (now - mv.last) / 1000.0f;
  if (dt > 0.3f) dt = 0.3f;
  mv.last = now;
  float step = 40.0f * dt;
  if (mv.phase == MV_IN) {
    float d = mv.goal - mv.x;
    if (fabsf(d) <= step) {
      mv.x = mv.goal;
      mv.t0 = now;
      Serial.printf("mail: the messenger is already here (x=%d)\n", (int)mv.x);
      if (mv.m.type == MT_VISIT) {  // a visit: it has already arrived (there's nothing to open)
        mailPopArrivalId(mv.m.id);
        mv.phase = MV_STAY;
        mv.until = now + MU_STAY_MS;
        mv.wanderAt = now + 6000;
        sfxPlay(SFX_TAP);
      } else {
        mv.phase = MV_WAIT;  // waits to be tapped
      }
    } else {
      mv.x += d > 0 ? step : -step;
    }
  } else if (mv.phase == MV_WAIT) {
    mvKeepClear();
    float d = mv.goal - mv.x;
    if (fabsf(d) > step) mv.x += d > 0 ? step * 0.6f : -step * 0.6f;
  } else if (mv.phase == MV_OPEN) {
    if (!mv.invite && (int32_t)(now - mv.until) >= 0) {
      if (mv.until != now) tapGuard(600);  // se cerro sola: el toque que ya venia no cae en lo de debajo
      mv.phase = MV_STAY;
      mv.until = now + MU_STAY_MS;
      mv.wanderAt = now;
    }
  } else if (mv.phase == MV_STAY) {
    if ((int32_t)(now - mv.wanderAt) >= 0) {  // da un paseito (no a pararse pegado al compañero)
      float g = 80 + random(306), gx = 0;
      if (fabsf(g - beh.x) >= 100 && (!guestSpot(gx) || fabsf(g - gx) >= 100)) mv.goal = g;
      mv.wanderAt = now + 5000 + random(6000);
    }
    mvKeepClear();
    float d = mv.goal - mv.x;
    if (fabsf(d) > step) mv.x += d > 0 ? step * 0.6f : -step * 0.6f;
    if ((int32_t)(now - mv.until) >= 0) {
      mv.phase = MV_OUT;
      mv.dir = mv.x < CX ? -1 : 1;
      Serial.println("mail: the messenger says goodbye");
    }
  } else if (mv.phase == MV_OUT) {
    mv.x += mv.dir * step;
    if (mv.x < -60 || mv.x > 526) mvLeave();
  }
}

// sobre el mensajero: un sobre o un paquete que se mueve un poco (esperando que lo abran)
static void mvBadge(int x, int y, uint8_t type, bool invite) {
  if (type == MT_CARD) {
    gfx->fillRect(x - 16, y - 11, 32, 22, invite ? 0xFDD5 : UI_WHITE);
    if (invite) {
      gfx->fillTriangle(x - 15, y - 10, x, y + 2, x + 15, y - 10, 0xAEFF);
      gfx->fillRect(x - 13, y + 6, 9, 2, 0xC37A);
    }
    gfx->drawRect(x - 16, y - 11, 32, 22, UI_INK);
    gfx->drawLine(x - 16, y - 11, x, y + 2, UI_INK);
    gfx->drawLine(x + 16, y - 11, x, y + 2, UI_INK);
    gfx->fillCircle(x, y + 2, 3, UI_BAR_BAD);
  } else {
    gfx->fillRect(x - 14, y - 10, 28, 22, C565(0xf0, 0x80, 0x90));
    gfx->drawRect(x - 14, y - 10, 28, 22, UI_INK);
    gfx->fillRect(x - 2, y - 10, 5, 22, C565(0xf8, 0xe0, 0x60));
    gfx->fillRect(x - 14, y - 1, 28, 5, C565(0xf8, 0xe0, 0x60));
    gfx->fillCircle(x - 5, y - 13, 4, C565(0xf8, 0xe0, 0x60));
    gfx->fillCircle(x + 5, y - 13, 4, C565(0xf8, 0xe0, 0x60));
  }
}

void drawMailVisitor(uint32_t now) {
  if (!mv.on) return;
  bool walk = mv.phase == MV_IN || mv.phase == MV_OUT ||
              ((mv.phase == MV_STAY || mv.phase == MV_WAIT) && fabsf(mv.goal - mv.x) > 2);
  bool right = mv.phase == MV_OUT ? mv.dir > 0 : mv.goal > mv.x;
  uint8_t act = walk ? (right ? PMD_WALKR : PMD_WALKL) : PMD_IDLE;
  if (!mailPmd.has(act)) act = PMD_IDLE;
  int top = PET_GROUND - 52;
  if (mailPmd.loaded) {
    int oldX = gPmdTopX, oldY = gPmdTopY;
    drawPmdActM(mailPmd, act, (int)mv.x, PET_GROUND - 4, now - mv.t0, true, false, 3);
    top = gPmdTopY;
    gPmdTopX = oldX;
    gPmdTopY = oldY;
  } else {
    gfx->fillCircle((int)mv.x, PET_GROUND - 24, 18, UI_BAR_BAD);
    gfx->fillRect((int)mv.x - 17, PET_GROUND - 25, 34, 3, UI_INK);
    gfx->fillCircle((int)mv.x, PET_GROUND - 24, 5, UI_WHITE);
  }
  if (mv.phase == MV_WAIT) {
    int bob = (int)(sinf(now / 220.0f) * 4);
    mvBadge((int)mv.x, top - 26 + bob, mv.m.type, mv.invite);
    const char *t = T(S_ML_TAP);  // "点一下打开"
    setSize(2);
    int w = textW(t, 2) + 20, x = (int)mv.x - w / 2;
    if (x < 50) x = 50;
    if (x + w > 416) x = 416 - w;
    gfx->fillRoundRect(x, top - 76, w, 28, 10, UI_WHITE);
    mvLblX0 = x;
    mvLblX1 = x + w;
    mvLblY0 = top - 76;
    gfx->setTextColor(UI_INK);
    setCur(x + 10, top - 70);
    printT(t);
  } else if (mv.phase == MV_STAY && mv.m.type == MT_VISIT && now - mv.t0 < 8000) {
    char t[64], nb[24];  // "Ash的妙蛙种子来看你了！"; if it doesn't fit, on two lines (at the most centred space)
    snprintf(nb, sizeof(nb), "%s", dexName(mv.m.species));
    snprintf(t, sizeof(t), T(S_ML_VISITED_FMT), guestFriendName(mv.m.from), nb);
    setSize(2);
    const char *l2 = nullptr;
    if (textW(t, 2) > 366) {
      int n = strlen(t), best = -1;
      for (int i = 1; i < n - 1; i++)
        if (t[i] == ' ' && (best < 0 || abs(i - n / 2) < abs(best - n / 2))) best = i;
      if (best > 0) {
        t[best] = 0;
        l2 = t + best + 1;
      }
    }
    int tw = textW(t, 2);
    if (l2 && textW(l2, 2) > tw) tw = textW(l2, 2);
    int w = tw + 20, h = l2 ? 52 : 30, x = (int)mv.x - w / 2, y = top - 20 - h;
    if (x < 40) x = 40;
    if (x + w > 426) x = 426 - w;
    gfx->fillRoundRect(x, y, w, h, 10, UI_WHITE);
    gfx->drawRoundRect(x, y, w, h, 10, UI_INK);
    gfx->setTextColor(UI_INK);
    setCur(x + 10, y + 7);
    printT(t);
    if (l2) {
      setCur(x + 10, y + 29);
      printT(l2);
    }
  } else if (mv.phase == MV_STAY && (now / 2500) % 3 == 0) {
    drawMap(SPR_HEART, 32, (int)mv.x - 16, top - 36, 1, false);
  }
}

// what it brings, in a panel on top of everything (MV_OPEN)
void drawMailPanel() {
  if (!mv.on || mv.phase != MV_OPEN) return;
  char l1[128];
  if (mv.invite) {
    uint8_t mode = guestMode(mv.m.gx);
    uint32_t wall = guestNow();
    char back[128];
    muBackText(back, sizeof(back), guestEndHour(mode, wall), wall);
    snprintf(l1, sizeof(l1), T(S_G_INVITED_FMT), guestFriendName(mv.m.from));
    gfx->fillRoundRect(46, 111, 374, 212, 18, UI_WHITE);
    gfx->drawRoundRect(46, 111, 374, 212, 18, UI_INK);
    gfx->setTextColor(UI_INK);
    muFit(l1, CX, 136, 354, 2);
    muFit(T(MU_MODE_NAME[mode]), CX, 174, 354, 3);
    muFit(back, CX, 213, 354, 2);
    gfx->fillRoundRect(64, 254, 162, 49, 14, UI_BAR_OK);
    gfx->fillRoundRect(240, 254, 162, 49, 14, UI_HINT);
    gfx->setTextColor(UI_WHITE);
    muFit(T(S_G_PICK), 145, 270, 152, 2);
    muFit(T(S_G_NEXT_TIME), 321, 270, 152, 2);
    if (muDeclineAsk) {  // ¿下次吧? (el SI no queda debajo de "下次吧": dos toques seguidos no contestan)
      char q[64];
      snprintf(q, sizeof(q), "%s?", T(S_G_NEXT_TIME));
      drawAskBox(l1, q);
    }
    return;
  }
  snprintf(l1, sizeof(l1), T(mv.m.type == MT_GIFT ? S_ML_FROM_GIFT_FMT : S_ML_FROM_CARD_FMT), guestFriendName(mv.m.from));
  gfx->fillRoundRect(64, 120, 338, 200, 18, UI_WHITE);
  gfx->drawRoundRect(64, 120, 338, 200, 18, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(l1, 2), 138);
  printT(l1);
  if (mv.m.type == MT_CARD) {
    const char *ph = T(PHRASE[mv.m.phrase < MAIL_PHRASES ? mv.m.phrase : 0]);
    int ts = textW(ph, 3) <= 310 ? 3 : 2;
    setSize(ts);
    setCur(centerX(ph, ts), 176);
    printT(ph);
    drawMap(STICKER[mv.m.sticker < MAIL_STICKERS ? mv.m.sticker : 0], 16, CX - 32, 228, 4, false);
  } else {
    uint8_t it = mv.m.item < ITEM_COUNT ? mv.m.item : 0;
    drawItemIcon(it, CX - 24, 176);
    char t[40];
    snprintf(t, sizeof(t), "%s x%u", T(ITEM_NAME[it]), (unsigned)(mv.m.qty ? mv.m.qty : 1));
    setSize(2);
    setCur(centerX(t, 2), 248);
    printT(t);
  }
}

// the friend's recording for this message, if it's on the SD (voice.h)
static void mailVoice(const MailMsg &m) {
  if (!audioEnabled()) return;
  uint32_t n;
  int16_t *pcm = sdLoadVoice(m.from, voiceClip(m.type, m.phrase), n);
  if (pcm && !voicePlay(pcm, n)) free(pcm);
}

// a tap on the main screen: if it's for the messenger, true
bool mailVisitorTap(int16_t x, int16_t y) {
  if (!mv.on) return false;
  uint32_t now = millis();
  if (mv.phase == MV_OPEN) {  // cerrar el panel: se queda un rato
    if (mv.invite) {
      if (muDeclineAsk) {  // ¿下次吧?: solo el SI contesta; cualquier otro toque vuelve al panel
        muDeclineAsk = false;
        if (askTap(x, y) == 1) muReply(true);
      } else if (y >= 254 && y < 303 && x >= 240 && x < 402) {
        muDeclineAsk = true;
        tapGuard(600);
      } else if (y >= 254 && y < 303 && x >= 64 && x < 226) {
        // sin su buzon no se podria contestar: se dice ya, no despues de elegir a quien mandar
        if (!mailFriendReady(mv.m.from)) { toast(T(S_ML_NEED_MEET)); return true; }
        muStage = MU_GUESTSEND;
        muMode = guestMode(mv.m.gx);
        muPage = 0;
        muAsk = false;
        friendsOpen = true;
        tapGuard(700);  // la rejilla sale bajo el dedo: un toque seguido elegia a uno sin verlo
      } else if (x < 46 || x >= 420 || y < 111 || y >= 323) {
        // fuera del panel: se cierra y el mensajero se queda esperando ("点一下打开"); si hay otra
        // invitacion, entra la suya. En el panel pero no en un boton (el texto, el modo): nada
        MailMsg next;
        muTurnId = mv.m.id;
        if (muFindInvite(next, guestClock()) && next.id != mv.m.id) mvStart(next, true, now);
        else {
          mv.phase = MV_WAIT;
          mv.t0 = now;
        }
        tapGuard(600);  // lo de debajo (un boton grande del compañero) no recoge el toque siguiente
      }
    } else {
      mv.until = now;  // se cierra la postal: lo de debajo vuelve a verse
      tapGuard(600);
    }
    return true;
  }
  if (!mvNear(x, y) || mvCovered(x, y)) return false;
  if (mv.phase == MV_WAIT) {  // abrirlo: lo que trae, ahora (un regalo, a la mochila)
    bool regalo = mv.m.type == MT_GIFT && mv.m.item < ITEM_COUNT && !friendTestMode();
    if (regalo) pet.give(mv.m.item, mv.m.qty ? (mv.m.qty > 5 ? 5 : mv.m.qty) : 1);
    // the bag to NVS before deleting the arrival: a cut between the two writes repeats the
    // gift (it arrives again), the other way round it was lost
    if (regalo) pet.flushSave();
    if (!mv.invite) mailPopArrivalId(mv.m.id);
    mv.phase = MV_OPEN;
    mv.until = now + 8000;
    muDeclineAsk = false;
    tapGuard(700);  // el panel sale bajo el dedo: el segundo toque de un doble toque pulsaba "下次吧" o "选一个"
    sfxPlay(SFX_MEDAL);
    mailVoice(mv.m);  // and, if they recorded one for this, the friend's voice (voice.h)
    wakeScreen(now);
    Serial.printf("mail: opened (type %u, item %u)%s\n", mv.m.type, mv.m.item, friendTestMode() ? " (test)" : "");
    return true;
  }
  sfxPlay(SFX_TAP);  // visiting or afterwards: a heart
  showEmote(EMO_HEART, 1200);
  // a visit isn't "opened" (it arrives and stays): its recording plays on the first tap of whoever looks
  if (mv.phase == MV_STAY && mv.m.type == MT_VISIT && !mv.voiced) {
    mv.voiced = true;
    mailVoice(mv.m);
  }
  return true;
}
