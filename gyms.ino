// Gyms: team tournaments, no fighting (gym.h: rules; gyms.h: leaders, badges and
// teams for each region). 8 per region, in order, only in open regions; at the end, the
// league (elite four and champion, one after another). It's played 3 against 3: the companion and two from
// the farm against the leader's three; in each event one against one, whoever takes 2 wins.
// One attempt a day per gym (and per league). The events are played by sports.ino.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

enum : uint8_t { GY_LIST = 0, GY_DETAIL, GY_TEAM, GY_ORDER, GY_END, GY_WAIT };  // WAIT: for the friend to answer
static uint8_t gyStage = GY_LIST, gyRegion = 0, gySel = 0;  // gySel 0..7 gym, 8 league
static bool gyLeague = false;
static uint8_t lgMember = 0;             // league: 0..3 elite four, 4 champion
static int16_t teamDex[3];               // 0 = the companion, 1 and 2 from the farm
static Athlete teamA[3];
static int16_t farmPick[2] = { -1, -1 };  // indices in the farm (they go past 127)
static uint8_t gyPage = 0;
static int *gyOrder = nullptr;           // the farm when choosing: indices, favourites first (PSRAM)
static int gyOrderN = 0;
static uint8_t gyEv[3], gyPerm[3], foePerm[3];  // events; who from each team does each one
static uint8_t gyRound = 0, gyWins = 0, gyLost = 0;
static bool gyWon = false;
static uint8_t gyItem = 0xFF;            // gift with the badge
static bool gyNewBadge = false;
static uint32_t gyEndAt = 0;
static bool gyPractice = false;         // GYM console: without using the attempt or winning anything
// with a friend (friend_play.ino): I bring the companion and one from the farm, they bring their companion (the 3rd
// in the team). The attempt and the badge are mine; I compute each event and send it to them (FM_ROUND)
static int8_t gyFriend = -1;
static FAthlete gyFriendAth;
static bool gyHelper = false;           // I'm the friend: only what they send is shown
static uint32_t gyWaitAt = 0;

static const GymPerson &foe() { return gyLeague ? LEAGUE[gyRegion][lgMember] : GYMS[gyRegion][gySel].leader; }
static const char *foeName() { return gyLeague ? leagueName(gyRegion, lgMember) : gymLeaderName(gyRegion, gySel); }
static uint8_t foeDifficulty() {
  return gyLeague ? leagueDifficulty(gyRegion, lgMember) : gymDifficulty(gyRegion, gySel);
}
static uint8_t foeEase() { return gyLeague ? leagueEase(gyRegion, lgMember) : gymEase(gyRegion, gySel); }
static Athlete foeAthlete(int i) { return leaderAthlete(foe().team[i], foeDifficulty(), foeEase()); }

void openGyms() {
  if (pet.ceremony) return;
  gymsOpen = true;
  gyPractice = false;
  gyFriend = -1;
  gyStage = GY_LIST;
  // the first open region where something is still missing
  gyRegion = 0;
  for (int r = 0; r < pet.unlockedRegions(); r++)
    if (!pet.leagueChampion(r)) { gyRegion = r; break; }
}

static void closeGyms() {
  if (gyFriend >= 0 && gyStage == GY_WAIT) friendCancel(gyFriend);
  gyFriend = -1;
  gymsOpen = false;
  for (int i = 0; i < 2; i++) rivalPmd[i].unload();
}

// ---------- badges ----------

// a badge: golden ring, the type colour inside and a shiny diamond in the middle; not
// won, only the outline
void drawBadge(int cx, int cy, int r, uint8_t type, bool won) {
  uint16_t col = TYPE_COL[type < TY_COUNT ? type : 0];
  if (!won) {
    gfx->drawCircle(cx, cy, r, UI_TRACK);
    gfx->drawCircle(cx, cy, r - 1, UI_TRACK);
    return;
  }
  gfx->fillCircle(cx, cy, r, 0xE5CC);  // ring
  gfx->drawCircle(cx, cy, r, UI_INK);
  int ri = r * 3 / 4, d = ri * 2 / 3;
  gfx->fillCircle(cx, cy, ri, col);
  gfx->drawCircle(cx, cy, ri, UI_INK);
  gfx->fillTriangle(cx, cy - d, cx - d / 2, cy, cx + d / 2, cy, UI_WHITE);  // diamond: light on top,
  gfx->fillTriangle(cx, cy + d, cx - d / 2, cy, cx + d / 2, cy, 0xC618);    // shadowed below
  gfx->fillCircle(cx - r * 3 / 5, cy - r * 3 / 5, r / 8 + 1, UI_WHITE);     // ring shine
}

static void drawGymLock(int cx, int cy) {
  gfx->fillRoundRect(cx - 8, cy - 2, 16, 13, 3, UI_INK);
  gfx->drawCircle(cx, cy - 4, 6, UI_INK);
  gfx->drawCircle(cx, cy - 4, 5, UI_INK);
}

// ---------- list: the 8 of a region and its league (it's also the badge showcase) ----------

#define GL_Y0 96
#define GL_H 56
static void renderGymList() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  bool abierta = gyRegion < pet.unlockedRegions();
  char t[48];
  snprintf(t, sizeof(t), T(S_GYMS_TITLE_FMT), T((StrId)(S_REGION_1 + gyRegion)));
  gfx->setTextColor(abierta ? UI_INK : UI_HINT);
  setSize(3);
  setCur(centerX(t, 3), 34);
  printT(t);
  snprintf(t, sizeof(t), T(S_BADGES_FMT), (unsigned)pet.badgeCount(gyRegion));
  setSize(2);
  setCur(centerX(t, 2), 70);
  printT(t);
  for (int k = 0; k < GYMS_PER_REGION; k++) {
    int col = k % 2, row = k / 2;
    int x = col ? CX + 4 : CX - 170, y = GL_Y0 + row * GL_H;
    const GymInfo &g = GYMS[gyRegion][k];
    bool won = pet.hasBadge(gyRegion, k), open = pet.gymOpen(gyRegion, k);
    gfx->fillRoundRect(x, y, 166, 48, 12, won ? 0xFFDF : UI_WHITE);
    gfx->drawRoundRect(x, y, 166, 48, 12, UI_TRACK);
    drawBadge(x + 26, y + 24, 16, g.leader.type, won);
    if (!open && !won) drawGymLock(x + 26, y + 26);
    gfx->setTextColor(open || won ? UI_INK : UI_HINT);
    const char *n = gymLeaderName(gyRegion, k);
    int ts = textW(n, 2) <= 108 ? 2 : 1;  // "Professor Kukui", "Crasher Wake"...
    setSize(ts);
    setCur(x + 50, y + (ts == 2 ? 16 : 20));
    printT(n);
  }
  // the league: with the 8 badges
  bool liga = pet.leagueOpen(gyRegion), campeon = pet.leagueChampion(gyRegion);
  int y = GL_Y0 + 4 * GL_H + 4;
  gfx->fillRoundRect(CX - 110, y, 220, 42, 14, campeon ? 0xE5CC : (liga ? 0x8B9A : UI_TRACK));
  gfx->setTextColor(campeon || liga ? UI_WHITE : UI_HINT);  // off: grey on light grey
  setSize(2);
  const char *lt = T(campeon ? S_CHAMPION : S_LEAGUE);
  setCur(CX - textW(lt, 2) / 2, y + 13);
  printT(lt);
  gfx->setTextColor(UI_HINT);
  setCur(centerX(T(S_GYMS_HINT), 2), 396);
  printT(T(S_GYMS_HINT));
  drawToast();
}

static void gymListTap(int16_t x, int16_t y) {
  if (y >= GL_Y0 && y < GL_Y0 + 4 * GL_H) {
    int row = (y - GL_Y0) / GL_H, k = row * 2 + (x >= CX ? 1 : 0);
    gySel = k;
    gyLeague = false;
    gyStage = GY_DETAIL;
    tapGuard(600);  // "挑战" sale bajo el dedo: con un amigo, un doble toque ya le invitaba
    sfxPlay(SFX_TAP);
  } else if (y >= GL_Y0 + 4 * GL_H && y < GL_Y0 + 4 * GL_H + 50 && abs(x - CX) < 110) {
    if (!pet.leagueOpen(gyRegion)) { toast(T(S_LEAGUE_LOCKED)); return; }
    gySel = 8;
    gyLeague = true;
    lgMember = 0;
    gyStage = GY_DETAIL;
    tapGuard(600);
    sfxPlay(SFX_TAP);
  }
}

// ---------- card of a gym (or of the league) ----------

// why it can't be challenged now (nullptr = it can)
static const char *gymBlocked() {
  uint8_t granja = gyFriend >= 0 ? 1 : 2;  // con un amigo, el tercero lo pone el
  if (gyPractice) return farmHomeCount() < granja ? T(S_NEED_FARM2) : nullptr;
  const char *s = sportsBlocked();
  if (s) return s;
  if (gyRegion >= pet.unlockedRegions()) return T(S_REGION_LOCKED);
  if (gyLeague) {
    if (!pet.leagueOpen(gyRegion)) return T(S_LEAGUE_LOCKED);
    if (pet.leagueTriedToday(gyRegion)) return T(S_GYM_TRIED);
  } else {
    if (!pet.gymOpen(gyRegion, gySel)) return T(S_GYM_NEED_BADGE);
    if (pet.gymTriedToday(gyRegion, gySel)) return T(S_GYM_TRIED);
  }
  if (farmHomeCount() < granja) return T(S_NEED_FARM2);
  return nullptr;
}

static void drawTeamThumbs(const int16_t dex[3], int y) {
  for (int i = 0; i < 3; i++) {
    const uint8_t *t = thumbs.get(dex[i]);
    if (t) drawThumb(t, CX - 140 + i * 100, y, 2, false);
  }
}

static void renderGymDetail() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  const GymPerson &p = foe();
  uint8_t type = p.type < TY_COUNT ? p.type : TY_NORMAL;
  char t[64];
  if (gyLeague) {  // league: whose turn (elite four 1-4, then champion)
    snprintf(t, sizeof(t), "%s  %u/%u", T(lgMember < 4 ? S_ELITE : S_CHAMP_ROLE), (unsigned)lgMember + 1,
             (unsigned)LEAGUE_SIZE);
  } else {
    snprintf(t, sizeof(t), "%s", gymCityName(gyRegion, gySel));
  }
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(t, 2), 34);
  printT(t);
  int ns = textW(foeName(), 3) <= 300 ? 3 : 2;  // "Wellenbrecher Marinus", "Professeur Euphorbe"
  setSize(ns);
  setCur(centerX(foeName(), ns), ns == 3 ? 60 : 64);
  printT(foeName());
  if (p.type < TY_COUNT) {
    gfx->setTextColor(TYPE_COL[type]);
    setSize(2);
    setCur(centerX(T((StrId)(S_TY_NORMAL + type)), 2), 98);
    printT(T((StrId)(S_TY_NORMAL + type)));
  }
  if (!gyLeague) {  // its badge
    bool won = pet.hasBadge(gyRegion, gySel);
    drawBadge(CX - 90, 140, 14, type, true);
    gfx->setTextColor(won ? UI_BAR_OK : UI_INK);
    setSize(2);
    setCur(CX - 68, 132);
    printT(gymBadgeName(gyRegion, gySel));
  }
  // its three events and its three pokemon
  gymEvents(type, gyEv);
  for (int i = 0; i < 3; i++) {
    gfx->fillRoundRect(CX - 186 + i * 126, 166, 120, 30, 10, EV_COL[gyEv[i]]);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    const char *n = T(EV_NAME[gyEv[i]]);
    int ts = textW(n, 2) <= 114 ? 2 : 1;
    setSize(ts);
    setCur(CX - 126 + i * 126 - textW(n, ts) / 2, 174);
    printT(n);
  }
  drawTeamThumbs(p.team, 206);
  const char *no = gymBlocked();
  bool repetir = !gyLeague && pet.hasBadge(gyRegion, gySel);
  gfx->fillRoundRect(CX - 100, 300, 200, 46, 14, no ? UI_TRACK : UI_BAR_OK);
  gfx->setTextColor(no ? UI_HINT : UI_WHITE);
  setSize(2);
  const char *b = T(repetir ? S_REMATCH : S_CHALLENGE);
  setCur(CX - textW(b, 2) / 2, 315);
  printT(b);
  if (no) {
    gfx->setTextColor(UI_BAR_BAD);
    setCur(centerX(no, 2), 360);
    printT(no);
  }
  drawToast();
}

// choosing from the farm: in list order (favourites first), fixed while choosing
static void openTeam() {
  if (!gyOrder) gyOrder = (int *)ps_malloc(PET_DEX_MAX * sizeof(int));
  gyOrderN = gyOrder ? farmFavOrder(gyOrder) : 0;
  farmPick[0] = farmPick[1] = -1;
  gyPage = 0;
  gyStage = GY_TEAM;
}

static void gymDetailTap(int16_t x, int16_t y) {
  if (y < 300 || y > 346 || abs(x - CX) > 100) {  // outside the button: to the list
    gyStage = GY_LIST;
    return;
  }
  const char *no = gymBlocked();
  if (no) { toast(no); return; }
  sfxPlay(SFX_TAP);
  if (gyFriend >= 0) {  // with a friend: ask them and wait for them to bring their companion
    FInvite v;
    v.kind = FK_GYM;
    v.a = gyRegion;
    v.b = gyLeague ? 8 : gySel;
    if (!friendInvite(gyFriend, v)) { toast(T(S_FR_GONE)); return; }
    gyStage = GY_WAIT;
    gyWaitAt = millis();
    return;
  }
  openTeam();
}

// ---------- team: the companion and two from the farm ----------

#define FT_X0 (CX - 3 * 46)
#define FT_Y0 150
#define FT_CELL 92
static int farmPages9() { return (gyOrderN + 5) / 6; }  // 6 por pagina (3 x 2)
// la casilla k (contando las paginas de antes) -> su indice en la granja (-1: ninguno)
static int teamAt(int k) { return k < gyOrderN && gyOrder[k] < farmCount() ? gyOrder[k] : -1; }

// in a cell of side w: its type (dot, bottom left) and a star (top
// right) if its type has an advantage in any of this gym's events
static void drawFitMarks(int16_t dex, int x, int y, int w) {
  uint8_t ty = typeOf(dex);
  gfx->fillCircle(x + 12, y + w - 12, 6, TYPE_COL[ty]);
  gfx->drawCircle(x + 12, y + w - 12, 6, UI_INK);
  for (int i = 0; i < 3; i++)
    if (typeBonus(gyEv[i], ty) > 1.0f) {
      drawMap(SPR_ICON_STAR, 16, x + w - 22, y + 4, 1, false);
      break;
    }
}

static void renderGymTeam() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  bool juntos = gyFriend >= 0;
  const char *h = T(juntos ? S_PICK_ONE : S_PICK_TWO);
  setSize(3);
  setCur(centerX(h, 3), 34);
  printT(h);
  // the companion always goes (and with a friend, theirs)
  int xc = juntos ? CX - 88 : CX - 32;
  const uint8_t *t = thumbs.get(pet.speciesId);
  if (t) drawThumb(t, xc, 74, 2, false);
  drawFitMarks(pet.speciesId, xc - 8, 74, 80);
  if (juntos) {
    const uint8_t *f = thumbs.get(gyFriendAth.dex);
    if (f) drawThumb(f, CX + 8, 74, 2, false);
    drawFitMarks(gyFriendAth.dex, CX, 74, 80);
  }
  for (int i = 0; i < 6; i++) {
    int idx = teamAt(gyPage * 6 + i);
    if (idx < 0) continue;
    int x = FT_X0 + (i % 3) * FT_CELL, y = FT_Y0 + (i / 3) * FT_CELL;
    bool sel = farmPick[0] == idx || farmPick[1] == idx;
    if (sel) gfx->fillRoundRect(x, y, FT_CELL - 6, FT_CELL - 6, 12, 0xB6F2);
    gfx->drawRoundRect(x, y, FT_CELL - 6, FT_CELL - 6, 12, sel ? UI_BAR_OK : UI_TRACK);
    const uint8_t *th = thumbs.get(farmAt(idx).speciesId);
    if (th) drawThumbIn(th, x, y, 2, false, FT_CELL - 6);
    drawFitMarks(farmAt(idx).speciesId, x, y, FT_CELL - 6);
    if (pet.isFav(farmAt(idx).speciesId)) drawFavHeart(x + 12, y + 12, 6, true);
  }
  bool listo = farmPick[0] >= 0 && (juntos || farmPick[1] >= 0);
  gfx->fillRoundRect(CX - 90, 340, 180, 42, 14, listo ? UI_BAR_OK : UI_TRACK);
  gfx->setTextColor(listo ? UI_WHITE : UI_HINT);
  setSize(2);
  setCur(CX - textW(T(S_NEXT), 2) / 2, 353);
  printT(T(S_NEXT));
  drawToast();
}

// the athlete of one from the farm: its genes and its training (from its card on the SD)
static Athlete farmAthlete(int idx) {
  PetRec r;
  Athlete a = athleteOf(farmAt(idx).speciesId);
  if (farmPeek(farmAt(idx).speciesId, r)) {
    a.geneAtk = r.geneAtk;
    a.geneDef = r.geneDef;
    a.geneSpe = r.geneSpe;
    a.trAtk = r.trAtk;
    a.trDef = r.trDef;
    a.trSpe = r.trSpe;
    a.mega = recIsMega(r, pet.lastSeenEpoch);
  }
  return a;
}

static void toOrder() {
  teamDex[0] = pet.speciesId;
  teamA[0] = petAthlete();
  for (int i = 0; i < 2; i++) {
    if (i == 1 && gyFriend >= 0) {  // the third is the friend's companion
      teamDex[2] = gyFriendAth.dex;
      teamA[2] = friendAthlete(gyFriendAth);
      continue;
    }
    teamDex[i + 1] = farmAt(farmPick[i]).speciesId;
    teamA[i + 1] = farmAthlete(farmPick[i]);
  }
  const GymPerson &p = foe();
  gymEvents(p.type < TY_COUNT ? p.type : TY_NORMAL, gyEv);
  Athlete f[3] = { foeAthlete(0), foeAthlete(1), foeAthlete(2) };
  bestAssign(f, gyEv, foePerm);      // the leader puts each one where it fits best
  bestAssign(teamA, gyEv, gyPerm);   // and the player is offered the same (they can change it)
  gyStage = GY_ORDER;
}

static void gymTeamTap(int16_t x, int16_t y) {
  if (y >= 340 && y <= 382 && abs(x - CX) < 90) {
    if (farmPick[0] < 0 || (gyFriend < 0 && farmPick[1] < 0)) { toast(T(gyFriend >= 0 ? S_PICK_ONE : S_PICK_TWO)); return; }
    sfxPlay(SFX_TAP);
    toOrder();
    tapGuard(600);  // "开始" sale bajo "下一步": un doble toque gastaba el intento del dia sin ver el orden
    return;
  }
  if (x < FT_X0 || y < FT_Y0) return;
  int c = (x - FT_X0) / FT_CELL, r = (y - FT_Y0) / FT_CELL;
  if (c > 2 || r > 1) return;
  int idx = teamAt(gyPage * 6 + r * 3 + c);
  if (idx < 0) return;
  sfxPlay(SFX_TAP);
  if (gyFriend >= 0) {  // with a friend only one is chosen
    farmPick[0] = farmPick[0] == idx ? -1 : idx;
    return;
  }
  if (farmPick[0] == idx) farmPick[0] = -1;       // again: it's removed
  else if (farmPick[1] == idx) farmPick[1] = -1;
  else if (farmPick[0] < 0) farmPick[0] = idx;
  else if (farmPick[1] < 0) farmPick[1] = idx;
  else farmPick[1] = idx;                          // there were already two: replaces the second
}

// ---------- line-up: who does each event ----------

static const char *memberName(int i) {
  if (i == 0) return pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  if (i == 2 && gyFriend >= 0) return dexName(gyFriendAth.dex);
  const FarmEntry &e = farmAt(farmPick[i - 1]);
  return e.nick[0] ? e.nick : dexName(e.speciesId);
}

#define OR_Y0 92
#define OR_H 74
static void renderGymOrder() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  char t[64];
  if (gyLeague) snprintf(t, sizeof(t), "%s  %s", T(S_LINEUP), foeName());
  else snprintf(t, sizeof(t), "%s", T(S_LINEUP));
  gfx->setTextColor(UI_INK);
  int ts = textW(t, 2) <= 276 ? 2 : 1;  // at the top the circle is narrow
  setSize(ts);
  setCur(centerX(t, ts), ts == 2 ? 40 : 44);
  printT(t);
  setSize(2);
  setCur(centerX(T(S_LINEUP_HINT), 2), 66);
  gfx->setTextColor(UI_HINT);
  printT(T(S_LINEUP_HINT));
  for (int i = 0; i < 3; i++) {
    int y = OR_Y0 + i * OR_H;
    gfx->fillRoundRect(CX - 175, y, 350, OR_H - 6, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 175, y, 350, OR_H - 6, 12, UI_TRACK);
    gfx->fillRoundRect(CX - 60, y + 6, 120, 26, 8, EV_COL[gyEv[i]]);
    gfx->setTextColor(UI_WHITE);
    const char *n = T(EV_NAME[gyEv[i]]);
    int ts = textW(n, 2) <= 114 ? 2 : 1;
    setSize(ts);
    setCur(CX - textW(n, ts) / 2, y + 12);
    printT(n);
    const uint8_t *mine = thumbs.get(teamDex[gyPerm[i]]), *his = thumbs.get(foe().team[foePerm[i]]);
    if (mine) drawThumb(mine, CX - 170, y + 2, 2, false);
    if (his) drawThumb(his, CX + 106, y + 2, 2, false);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - textW("vs", 2) / 2, y + 40);
    printT("vs");
  }
  gfx->fillRoundRect(CX - 90, OR_Y0 + 3 * OR_H + 4, 180, 42, 14, UI_BAR_OK);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(CX - textW(T(S_START), 2) / 2, OR_Y0 + 3 * OR_H + 17);
  printT(T(S_START));
  drawToast();
}

static void startRound();

static void gymOrderTap(int16_t x, int16_t y) {
  if (y >= OR_Y0 + 3 * OR_H && y <= OR_Y0 + 3 * OR_H + 50 && abs(x - CX) < 90) {  // start
    bool ok = gyPractice || (gyLeague ? (lgMember > 0 || pet.startLeague(gyRegion)) : pet.startGym(gyRegion, gySel));
    if (!ok) { toast(T(S_GYM_TRIED)); return; }
    sfxPlay(SFX_TAP);
    gyRound = gyWins = gyLost = 0;
    startRound();
    return;
  }
  if (y < OR_Y0 || y >= OR_Y0 + 3 * OR_H || x > CX - 60) return;
  int i = (y - OR_Y0) / OR_H;  // tapping yours: swaps it with the next event's
  int j = (i + 1) % 3;
  uint8_t t = gyPerm[i];
  gyPerm[i] = gyPerm[j];
  gyPerm[j] = t;
  sfxPlay(SFX_TAP);
}

// ---------- the series: three events, whoever takes two wins ----------

static char roundTitle[48];
static void startRound() {
  uint8_t ev = gyEv[gyRound], mine = gyPerm[gyRound], his = foePerm[gyRound];
  PmdMon *pm = &pmd;
  if (mine != 0) {  // one from the farm (or the friend's companion)
    if (mine == 2 && gyFriend >= 0) rivalPmd[0].load(teamDex[mine], gyFriendAth.shiny);
    else rivalPmd[0].load(teamDex[mine], false, teamA[mine].mega);
    pm = &rivalPmd[0];
  }
  rivalPmd[1].load(foe().team[his], false);
  snprintf(roundTitle, sizeof(roundTitle), T(S_ROUND_FMT), foeName(), (unsigned)gyRound + 1);
  sportsRound(ev, pm, memberName(mine), teamA[mine], &rivalPmd[1], dexName(foe().team[his]), foeAthlete(his),
              roundTitle, gyFriend >= 0, nullptr);
  if (gyFriend >= 0) {  // the friend sees the same event, with the same marks
    FRound r;
    r.round = gyRound;
    r.ev = ev;
    r.wins = gyWins;
    r.lost = gyLost;
    r.league = gyLeague;
    r.member = lgMember;
    r.region = gyRegion;
    r.gym = gyLeague ? 8 : gySel;
    r.mineDex = teamDex[mine];
    r.foeDex = foe().team[his];
    r.mineShiny = mine == 0 ? pet.shiny : mine == 2 ? gyFriendAth.shiny : 0;
    r.mineHelper = mine == 2;
    sportsMarks(r.marks);
    friendSendRound(gyFriend, r);
  }
}

// the series score, in each event's result (already counting this one)
void gymScoreLine(int y, bool won) {
  char t[48];
  snprintf(t, sizeof(t), "%s %u : %u %s", T(S_YOU), (unsigned)(gyWins + won), (unsigned)(gyLost + !won),
           foeName());
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(t, 2), y);
  printT(t);
}

void gymRoundDone(bool won) {
  if (won) gyWins++;
  else gyLost++;
  if (gyWins < 2 && gyLost < 2) {  // not decided yet: the next one
    gyRound++;
    startRound();
    return;
  }
  gyWon = gyWins >= 2;
  gyItem = 0xFF;
  gyNewBadge = false;
  if (gyPractice) {
    if (gyLeague && gyWon && lgMember < LEAGUE_SIZE - 1) {
      lgMember++;
      toOrder();
      return;
    }
  } else if (gyLeague) {
    if (gyWon && lgMember < LEAGUE_SIZE - 1) {  // next of the elite four (or the champion)
      lgMember++;
      toOrder();
      return;
    }
    if (gyWon) gyNewBadge = pet.winLeague(gyRegion);
  } else if (gyWon) {
    gyNewBadge = pet.winGym(gyRegion, gySel, gyItem);
  }
  if (!gyPractice) pet.sportsDone(gyWon);
  sfxPlay(gyWon ? SFX_MEDAL : SFX_TAP);
  gyEndAt = millis();
  gyStage = GY_END;
  if (gyFriend >= 0) {  // the friend: how it ended (they don't get a badge; their companion cheers up)
    FGymEnd e;
    e.won = gyWon;
    e.region = gyRegion;
    e.gym = gyLeague ? 8 : gySel;
    e.member = lgMember;
    friendSendGymEnd(gyFriend, e);
  }
  Serial.printf("gym r=%u g=%u league=%d %s badge=%d gift=%d\n", gyRegion, gySel, gyLeague, gyWon ? "wins" : "loses",
                gyNewBadge, gyItem);
}

static void renderGymEnd() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  char t[64];
  if (!gyWon) {  // who it lost to, the score and what to try next time
    gfx->setTextColor(UI_INK);
    setSize(2);
    const char *m = T(gyLeague ? S_LEAGUE_LOST : S_GYM_LOST);
    setCur(centerX(m, 2), 84);
    printT(m);
    drawTeamThumbs(foe().team, 120);
    snprintf(t, sizeof(t), "%s %u : %u %s", T(S_YOU), (unsigned)gyWins, (unsigned)gyLost, foeName());
    setCur(centerX(t, 2), 212);
    printT(t);
    gfx->setTextColor(UI_HINT);
    setCur(centerX(T(S_GYM_TIP1), 2), 262);
    printT(T(S_GYM_TIP1));
    setCur(centerX(T(S_GYM_TIP2), 2), 286);
    printT(T(S_GYM_TIP2));
  } else if (gyLeague) {
    drawBadge(CX, 150, 40, TY_DRAGON, true);
    gfx->setTextColor(0xBC23);  // dark gold: readable on the light background
    setSize(3);
    setCur(centerX(T(S_LEAGUE_WON), 3), 220);
    printT(T(S_LEAGUE_WON));
    if (gyNewBadge) {  // first time: legendary egg and rainbow charm
      gfx->setTextColor(UI_BAR_OK);
      setSize(2);
      for (int k = 0; k < 2; k++) {
        snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), T(ITEM_NAME[k ? ITEM_SHINY_CHARM : ITEM_EGG_LEGEND]));
        setCur(centerX(t, 2), 270 + k * 28);
        printT(t);
      }
    }
  } else {
    const GymInfo &g = GYMS[gyRegion][gySel];
    drawBadge(CX, 150, 40, g.leader.type, true);
    snprintf(t, sizeof(t), T(S_GOT_BADGE_FMT), gymBadgeName(gyRegion, gySel));
    gfx->setTextColor(UI_INK);
    int ts = gyNewBadge && textW(t, 3) <= 380 ? 3 : 2;
    setSize(ts);
    setCur(centerX(t, ts), 220);
    printT(t);
    if (gyItem != 0xFF) {
      snprintf(t, sizeof(t), T(S_ALSO_GOT_FMT), T(ITEM_NAME[gyItem]));
      gfx->setTextColor(UI_BAR_OK);
      setSize(2);
      setCur(centerX(t, 2), 270);
      printT(t);
    }
  }
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_TAP_NEXT), 2), 372);
  printT(T(S_TAP_NEXT));
}

// console: the card of a gym (k = 8: the league) to test, without requirements or rewards
void gymsPractice(uint8_t r, uint8_t k) {
  if (r >= REGION_COUNT || k > 8) return;
  hubOpen = gymsOpen = true;
  gyPractice = true;
  gyFriend = -1;
  gyRegion = r;
  gySel = k;
  gyLeague = k == 8;
  lgMember = 0;
  gyStage = GY_DETAIL;
}

// ---------- screen, taps and swipes ----------

void renderGyms() {
  switch (gyStage) {
    case GY_LIST: renderGymList(); break;
    case GY_DETAIL: renderGymDetail(); break;
    case GY_TEAM: renderGymTeam(); break;
    case GY_ORDER: renderGymOrder(); break;
    case GY_WAIT:  // waiting for the friend (with a deadline)
      if (millis() - gyWaitAt > 35000) {
        toast(T(S_FR_GONE));
        gyStage = GY_DETAIL;
        tapGuard(600);  // "挑战" vuelve bajo el dedo: el toque siguiente invitaba otra vez
      }
      renderGymDetail();
      lkPanel(nullptr, T(S_FR_WAIT_FRIEND), nullptr);
      break;
    default: renderGymEnd();
  }
  gfx->flush();
}

void gymsTap(int16_t x, int16_t y) {
  switch (gyStage) {
    case GY_LIST: gymListTap(x, y); break;
    case GY_DETAIL: gymDetailTap(x, y); break;
    case GY_TEAM: gymTeamTap(x, y); break;
    case GY_ORDER: gymOrderTap(x, y); break;
    case GY_WAIT: break;
    default:
      if (millis() - gyEndAt < 1500) break;  // not with a tap that's still arriving
      for (int i = 0; i < 2; i++) rivalPmd[i].unload();
      gyStage = GY_LIST;
  }
}

// in the list: left/right changes region (from the first, to the right, it exits);
// on the other screens, to the right goes back
void gymsSwipe(int dir) {
  if (gyStage == GY_WAIT) {  // no longer waiting for the friend
    if (dir > 0) {
      friendCancel(gyFriend);
      gyStage = GY_DETAIL;
    }
    return;
  }
  if (gyStage == GY_LIST) {
    int r = (int)gyRegion + (dir > 0 ? -1 : 1);
    if (r < 0) { closeGyms(); return; }
    if (r < REGION_COUNT) gyRegion = r;
    return;
  }
  if (dir <= 0) {
    if (gyStage == GY_TEAM && farmPages9() > 1) gyPage = (gyPage + 1) % farmPages9();
    return;
  }
  if (gyStage == GY_DETAIL || gyStage == GY_END) gyStage = GY_LIST;
  else if (gyStage == GY_TEAM) {
    if (gyFriend >= 0) friendCancel(gyFriend);  // el amigo ya dijo que si y espera: que no se quede 3 min
    gyStage = GY_DETAIL;
  }
  else if (gyStage == GY_ORDER && !(gyLeague && lgMember > 0)) gyStage = GY_TEAM;  // la liga, ya empezada, sigue
}

// ---------- with a friend (friend_play.ino) ----------

bool gymsWithFriendNow() { return (gymsOpen && gyFriend >= 0) || gyHelper; }

void gymsWithFriend(uint8_t fi) {
  openGyms();
  gyFriend = fi;
  gyPractice = friendTestMode();  // FRIENDTEST console: without using the attempt or winning anything
}

// I invited: if they come, choose one from the farm (the third is their companion)
void gymsFriendAnswer(uint8_t fi, const FInviteAns &a) {
  if (!gymsOpen || gyFriend != (int8_t)fi || gyStage != GY_WAIT) return;
  if (a.answer != FW_OK) {
    toast(T(a.answer == FW_BUSY ? S_FR_BUSY : a.answer == FW_CANT ? S_FR_CANT : S_LINK_SAID_NO));
    gyStage = GY_DETAIL;
    tapGuard(600);  // "挑战" vuelve bajo el dedo: el toque siguiente invitaba otra vez
    return;
  }
  gyFriendAth = a.ath;
  openTeam();
}

// like sportsLeaveForFriend: in the list, the card or the end with that friend it's left; if both
// are waiting for the other's answer, the one with the higher number gives way (without notice: the other's invitation stands)
bool gymsLeaveForFriend(uint8_t fi) {
  if (!gymsOpen || gyFriend != (int8_t)fi || fi >= linkFriendCount()) return false;
  bool cede = gyStage == GY_LIST || gyStage == GY_DETAIL || gyStage == GY_END ||
              (gyStage == GY_WAIT && linkSelfId() > linkFriendAt(fi).pid);
  if (!cede) return false;
  gyStage = GY_LIST;  // closeGyms doesn't send them "I'm leaving"
  closeGyms();
  return true;
}

void gymsFriendGone(uint8_t fi) {
  if (gymsOpen && gyFriend == (int8_t)fi && gyStage == GY_WAIT) {
    toast(T(S_FR_GONE));
    gyStage = GY_DETAIL;
    tapGuard(600);
  }
}

// I'm the helping friend: an event exactly as they sent it (my companion appears as "YOU")
void gymsHelperRound(const FRound &r) {
  gyHelper = true;
  gyRegion = r.region < REGION_COUNT ? r.region : 0;
  gyLeague = r.gym >= 8;
  gySel = gyLeague ? 8 : r.gym;
  lgMember = r.member < LEAGUE_SIZE ? r.member : 0;
  gyRound = r.round;
  gyWins = r.wins;
  gyLost = r.lost;
  PmdMon *pm = &pmd;
  if (!r.mineHelper) {
    rivalPmd[0].unload();
    rivalPmd[0].load(r.mineDex, r.mineShiny);
    pm = &rivalPmd[0];
  }
  rivalPmd[1].unload();
  rivalPmd[1].load(r.foeDex, false);
  snprintf(roundTitle, sizeof(roundTitle), T(S_ROUND_FMT), foeName(), (unsigned)gyRound + 1);
  float m[2] = { r.marks[0], r.marks[1] };
  sportsRound(r.ev < EV_COUNT ? r.ev : 0, pm, r.mineHelper ? T(S_YOU) : dexName(r.mineDex), athleteOf(r.mineDex),
              &rivalPmd[1], dexName(r.foeDex), athleteOf(r.foeDex), roundTitle, true, m);
}

void gymsHelperEnd() { gyHelper = false; }
