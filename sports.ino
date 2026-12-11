// Tournament and gym events: races, jumps, weights, climbing... no fighting.
// They play by themselves: what counts is what each one is (sport.h: species stats, genes,
// training, evolution stage, mega, type) and a bit of luck.
//  - tournament: the companion against two random pokemon in the event you choose
//  - gym (gyms.ino): one against one, one event of the series; when it ends, gymRoundDone()
// Each event has its venue (track, pool, pit, wall, platform, ice rink...).
// It runs at ~10 fps (what flushing the whole screen allows): everything moves with real time.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

enum : uint8_t { CH_MENU = 0, CH_READY, CH_COUNT, CH_PLAY, CH_DONE, CH_WAIT };  // WAIT: for the friend to answer
static uint8_t chStage = CH_MENU, chEv = EV_SPRINT;
static bool chGym = false;          // gym event (one against one), not the tournament
static uint32_t chT0 = 0;           // start of the phase (millis)
static float chTime = 0;            // seconds of play (long races go faster)
static int16_t rivalDex[2] = { -1, -1 };
static uint8_t nAth = 3;            // athletes: 0 = the player's
static PmdMon *athPmd[3];
static const char *athName[3];
static float marks[3];              // seconds, metres, kilos, points (depending on the event)
static uint8_t chPlace = 0;
static bool chStone = false, chRoundWon = false;
static bool chPractice = false;     // SPORT console: no reward or tiredness
static int8_t chFriend = -1;        // with a friend (friend_play.ino): their index; -1 = alone
static bool chHost = false;         // with a friend: I invited (I draw and compute; they watch)
static char chTitle[48];            // gym: who and which round

// how it's played on screen
static bool isRace() { return chEv == EV_SPRINT || chEv == EV_HURDLES || chEv == EV_SWIM || chEv == EV_SKATE ||
                              chEv == EV_TORCH || chEv == EV_TRAIL; }
static bool isClimb() { return chEv == EV_CLIMB; }
static bool byTurns() { return !isRace() && !isClimb(); }  // long jump, high jump, weights, diving

#define LJ_PX_M 22          // pixels per metre in the pit
#define LJ_BOARD_X 230      // the board
#define HJ_GROUND 300
static float turnSecs() {
  if (chEv == EV_LONGJUMP) return 3.2f;
  return 2.6f;  // high jump, weights, diving
}
// by turns: first the rivals and the player last
static uint8_t turnAthlete(int k) {
  if (nAth == 2) return k == 0 ? 1 : 0;
  static const uint8_t T3[3] = { 1, 2, 0 };
  return T3[k < 3 ? k : 2];
}

static float urand() { return random(10000) / 10000.0f; }

// the companion as an athlete: its species, genes, training and whether it's mega
Athlete petAthlete() {
  Athlete a = athleteOf(pet.speciesId);
  a.geneAtk = pet.geneAtk;
  a.geneDef = pet.geneDef;
  a.geneSpe = pet.geneSpe;
  a.trAtk = pet.trAtk;
  a.trDef = pet.trDef;
  a.trSpe = pet.trSpe;
  a.mega = pet.isMega();
  return a;
}

// two random rivals from the whole pokedex (with a sprite on the SD), different from each other and from the player
static void pickRivals() {
  for (int i = 0; i < 2; i++) {
    rivalPmd[i].unload();
    rivalDex[i] = -1;
    for (int tries = 0; tries < 12 && !rivalPmd[i].loaded; tries++) {
      int16_t d = 1 + random(DEX_COUNT);
      if (d == pet.speciesId || (i == 1 && d == rivalDex[0]) || DEX_TBL[d].rarity == R_NONE) continue;
      if (rivalPmd[i].load(d, false)) rivalDex[i] = d;
    }
    if (rivalDex[i] < 0) rivalDex[i] = 1 + random(151);  // no SD: at least a name
  }
}

void openSports() {
  chOpen = true;
  chGym = false;
  chPractice = false;
  chFriend = -1;
  chStage = CH_MENU;
}

void sportsPractice(uint8_t ev) {  // console: straight to a tournament event, without touching the game
  chOpen = true;
  chGym = false;
  chPractice = true;
  chFriend = -1;
  startEvent(ev);
}

static void closeSports() {
  chOpen = false;
  chStage = CH_MENU;
  chFriend = -1;
  for (int i = 0; i < 2; i++) rivalPmd[i].unload();
}

// ---------- race with a friend (friend_play.ino) ----------
// Three lanes: me, the friend and a random rival. Whoever invites draws the rival and the luck,
// computes the marks and sends them (FM_RACE); both start at the same time, without touching. Each one
// gets its own as always (the winner, its Mega Stone of the day). No points.

bool sportsWithFriendNow() { return chOpen && chFriend >= 0; }

void sportsWithFriend(uint8_t fi) {
  openSports();
  chFriend = fi;
  chHost = true;
}

// the lane 2 rival: random, different from the two friends
static void pickRivalFor(int16_t a, int16_t b) {
  rivalPmd[1].unload();
  rivalDex[1] = -1;
  for (int tries = 0; tries < 12 && !rivalPmd[1].loaded; tries++) {
    int16_t d = 1 + random(DEX_COUNT);
    if (d == a || d == b || DEX_TBL[d].rarity == R_NONE) continue;
    if (rivalPmd[1].load(d, false)) rivalDex[1] = d;
  }
  if (rivalDex[1] < 0) rivalDex[1] = 1 + random(151);
}

// with the marks already set (lane 0 me, 1 the friend, 2 the rival): countdown on both
static void startTogether(uint8_t fi) {
  chGym = false;
  chPractice = friendTestMode();  // FRIENDTEST console: no reward or tiredness
  nAth = 3;
  athPmd[0] = &pmd;
  athPmd[1] = &rivalPmd[0];
  athPmd[2] = &rivalPmd[1];
  athName[0] = T(S_YOU);
  athName[1] = friendName(fi);
  athName[2] = dexName(rivalDex[1]);
  chTime = 0;
  chStage = CH_COUNT;
  chT0 = millis();
  Serial.printf("sports with friend ev=%u me=%.2f friend=%.2f rival=%d %.2f\n", chEv, marks[0], marks[1], rivalDex[1],
                marks[2]);
}

// I invited and the friend answers: if they come, the race is decided and sent to them
void sportsFriendAnswer(uint8_t fi, const FInviteAns &a) {
  if (!chOpen || chFriend != (int8_t)fi || chStage != CH_WAIT) return;
  if (a.answer != FW_OK) {
    toast(T(a.answer == FW_BUSY ? S_FR_BUSY : a.answer == FW_CANT ? S_FR_CANT : S_LINK_SAID_NO));
    chStage = CH_MENU;
    tapGuard(600);  // el menu vuelve bajo el dedo: el toque siguiente invitaba otra vez
    return;
  }
  rivalPmd[0].unload();
  rivalPmd[0].load(a.ath.dex, a.ath.shiny);
  rivalDex[0] = a.ath.dex;
  pickRivalFor(pet.speciesId, a.ath.dex);
  Athlete at[3] = { petAthlete(), friendAthlete(a.ath), rivalAthlete(rivalDex[1], urand(), urand(), urand(), urand()) };
  FRace r;
  r.ev = chEv;
  r.dex[0] = pet.speciesId;
  r.dex[1] = a.ath.dex;
  r.dex[2] = rivalDex[1];
  r.shiny[0] = pet.shiny;
  r.shiny[1] = a.ath.shiny;
  for (int i = 0; i < 3; i++) r.marks[i] = marks[i] = eventMark(chEv, performance(athleteRating(at[i], chEv), urand()));
  friendSendRace(fi, r);
  startTogether(fi);
}

// the friend invited, I said yes and their race arrives: the same, with my lane first
void sportsJoinRace(uint8_t fi, const FRace &r) {
  chOpen = true;
  chFriend = fi;
  chHost = false;
  chEv = r.ev < EV_COUNT ? r.ev : EV_SPRINT;  // the 11 from the tournament
  rivalPmd[0].unload();
  rivalPmd[0].load(r.dex[0], r.shiny[0]);
  rivalDex[0] = r.dex[0];
  rivalPmd[1].unload();
  rivalPmd[1].load(r.dex[2], false);
  rivalDex[1] = r.dex[2];
  marks[0] = r.marks[1];
  marks[1] = r.marks[0];
  marks[2] = r.marks[2];
  startTogether(fi);
}

// friend fi proposes something while here we're in their races menu or on the podium: it's left to
// answer them. If both invited at once (both waiting), the one with the higher player number
// gives way: the other keeps waiting for its answer, and this one asks it
bool sportsLeaveForFriend(uint8_t fi) {
  if (!chOpen || chFriend != (int8_t)fi || fi >= linkFriendCount()) return false;
  bool cede = chStage == CH_MENU || chStage == CH_DONE || (chStage == CH_WAIT && linkSelfId() > linkFriendAt(fi).pid);
  if (!cede) return false;
  closeSports();
  return true;
}

void sportsFriendGone(uint8_t fi) {  // the friend left while being waited for
  if (chOpen && chFriend == (int8_t)fi && chStage == CH_WAIT) {
    toast(T(S_FR_GONE));
    chStage = CH_MENU;
    tapGuard(600);
  }
}

void sportsMarks(float out[2]) {  // the ones from the last gym event (gyms.ino sends them to the friend)
  out[0] = marks[0];
  out[1] = marks[1];
}

// tournament: the rivals are drawn and how each one does is decided now; then it's only shown
static void startEvent(uint8_t ev) {
  chEv = ev;
  chGym = false;
  pickRivals();
  Athlete a[3] = { petAthlete(), rivalAthlete(rivalDex[0], urand(), urand(), urand(), urand()),
                   rivalAthlete(rivalDex[1], urand(), urand(), urand(), urand()) };
  nAth = 3;
  athPmd[0] = &pmd;
  athPmd[1] = &rivalPmd[0];
  athPmd[2] = &rivalPmd[1];
  athName[0] = T(S_YOU);
  athName[1] = dexName(rivalDex[0]);
  athName[2] = dexName(rivalDex[1]);
  float r[3];
  for (int i = 0; i < 3; i++) {
    r[i] = athleteRating(a[i], ev);
    marks[i] = eventMark(ev, performance(r[i], urand()));
  }
  Serial.printf("sports ev=%u me=%d %.0f rivals=%d %.0f, %d %.0f\n", ev, pet.speciesId, r[0], rivalDex[0], r[1],
                rivalDex[1], r[2]);
  chTime = 0;
  chStage = CH_READY;
}

// gym: a one-on-one event (the sprites already loaded by gyms.ino)
// together: with a friend (starts now, without touching, on both); fixed: the marks they sent
void sportsRound(uint8_t ev, PmdMon *mine, const char *mineName, const Athlete &a, PmdMon *theirs,
                 const char *theirName, const Athlete &b, const char *title, bool together, const float *fixed) {
  chOpen = true;
  chGym = true;
  chPractice = false;
  chEv = ev;
  nAth = 2;
  athPmd[0] = mine;
  athPmd[1] = theirs;
  athName[0] = mineName;
  athName[1] = theirName;
  if (fixed) {
    marks[0] = fixed[0];
    marks[1] = fixed[1];
  } else {
    marks[0] = eventMark(ev, performance(athleteRating(a, ev), urand()));
    marks[1] = eventMark(ev, performance(athleteRating(b, ev), urand()));
  }
  strncpy(chTitle, title, sizeof(chTitle) - 1);
  chTitle[sizeof(chTitle) - 1] = 0;
  chTime = 0;
  chStage = together ? CH_COUNT : CH_READY;
  chT0 = millis();
}

static void finishEvent() {
  chStage = CH_DONE;
  chT0 = millis();  // the result isn't closed by a tap that's still arriving
  if (chGym) {
    chRoundWon = wonRound(chEv, marks[0], marks[1]);
    sfxPlay(chRoundWon ? SFX_MEDAL : SFX_TAP);
    Serial.printf("sports round ev=%u me=%.2f them=%.2f %s\n", chEv, marks[0], marks[1], chRoundWon ? "wins" : "loses");
    return;
  }
  chPlace = playerPlace(marks[0], marks[1], marks[2], eventLowerWins(chEv));
  bool won = chPlace == 1;
  if (!chPractice) pet.sportsDone(won);
  chStone = won && !chPractice && pet.grantSportsStone();
  sfxPlay(won ? SFX_MEDAL : SFX_TAP);
  Serial.printf("sports end ev=%u place=%u me=%.2f rivals=%.2f %.2f stone=%d\n", chEv, chPlace, marks[0], marks[1],
                marks[2], chStone);
}

static float slowest() {
  float m = marks[0];
  for (int i = 1; i < nAth; i++) if (marks[i] > m) m = marks[i];
  return m;
}
// long races are shown sped up: at most ~12 s of screen time
static float raceRate() { return slowest() > 12 ? slowest() / 12 : 1; }
static float playEnd() {
  if (!byTurns()) return slowest() + 1.0f;
  return nAth * turnSecs() + 0.4f;
}

// ---------- the venues ----------

static void drawSky(int y1, uint16_t col) { gfx->fillRect(0, 0, 466, y1, col); }
#define SKY C565(0x9c, 0xd4, 0xf4)
#define GRASS C565(0x5a, 0xb0, 0x50)

// stands with a colourful crowd
static void drawStands(int y0, int y1) {
  static const uint16_t gente[5] = { C565(0xe8, 0x50, 0x3a), C565(0xf8, 0xd0, 0x40), C565(0x4f, 0x93, 0xc4),
                                     C565(0xff, 0xff, 0xff), C565(0x58, 0xb8, 0x68) };
  gfx->fillRect(0, y0, 466, y1 - y0, C565(0x7a, 0x80, 0x8e));
  for (int r = 0, y = y0 + 5; y < y1 - 6; r++, y += 11)
    for (int c = 0, x = (r % 2) * 6; x < 466; c++, x += 12)
      gfx->fillRect(x, y, 6, 6, gente[(c * 3 + r * 7) % 5]);
}

#define TRACK_X0 50
#define TRACK_X1 416
#define LANE_Y0 150
#define LANE_H 60
static int trackX(float pos) { return TRACK_X0 + (int)(pos * (TRACK_X1 - TRACK_X0)); }
static int laneTop(int lane) { return LANE_Y0 + lane * LANE_H; }
// hurdle and cross-country obstacles
static float obstaclePos(int i) { return hurdlePos(i); }

static void drawLanes(uint16_t suelo, uint16_t linea) {
  gfx->fillRect(0, LANE_Y0, 466, 3 * LANE_H, suelo);
  for (int i = 0; i <= 3; i++) gfx->fillRect(0, LANE_Y0 + i * LANE_H - 1, 466, 3, linea);
  gfx->fillRect(TRACK_X0 - 2, LANE_Y0, 3, 3 * LANE_H, linea);  // start
  for (int y = LANE_Y0; y < LANE_Y0 + 3 * LANE_H; y += 6)     // chequered finish
    for (int k = 0; k < 2; k++)
      gfx->fillRect(TRACK_X1 + k * 6, y, 6, 6, ((y / 6 + k) % 2) ? RGB565_BLACK : UI_WHITE);
}

static void drawTrack() {
  drawSky(70, SKY);
  drawStands(70, 135);
  gfx->fillRect(0, 135, 466, 15, GRASS);
  drawLanes(C565(0xc8, 0x56, 0x40), UI_WHITE);
  gfx->fillRect(0, LANE_Y0 + 3 * LANE_H + 2, 466, 466 - (LANE_Y0 + 3 * LANE_H + 2), GRASS);
  if (chEv != EV_HURDLES) return;
  for (int lane = 0; lane < 3; lane++)
    for (int i = 0; i < HU_N; i++) {
      int x = trackX(obstaclePos(i)), y = laneTop(lane) + 22;
      gfx->fillRect(x, y, 3, 30, UI_INK);
      gfx->fillRect(x - 8, y, 18, 6, UI_WHITE);
      gfx->fillRect(x - 2, y, 6, 6, C565(0xe8, 0x50, 0x3a));
    }
}

static void drawPool() {
  drawSky(70, SKY);
  drawStands(70, 125);
  gfx->fillRect(0, 125, 466, 15, C565(0xee, 0xf2, 0xf4));  // tile edge
  uint16_t agua = C565(0x2e, 0x8c, 0xd8);
  gfx->fillRect(0, LANE_Y0 - 10, 466, 3 * LANE_H + 10, agua);
  int fase = (int)(chTime * 30) % 24;
  for (int y = LANE_Y0; y < LANE_Y0 + 3 * LANE_H; y += 14)  // waves
    for (int x = ((y / 14) % 2) * 12 - fase; x < 466; x += 24)
      gfx->fillRect(x, y, 10, 2, C565(0x6c, 0xb8, 0xf0));
  for (int i = 1; i < 3; i++)  // lane ropes
    for (int x = 0; x < 466; x += 10)
      gfx->fillCircle(x + 4, laneTop(i), 3, (x / 10) % 3 == 0 ? C565(0xe8, 0x50, 0x3a) : UI_WHITE);
  for (int i = 0; i < 3; i++) gfx->fillRect(18, laneTop(i) + 18, 20, 16, C565(0xaa, 0xb0, 0xbc));  // starting blocks
  gfx->fillRect(TRACK_X1 + 6, LANE_Y0 - 10, 8, 3 * LANE_H + 10, UI_WHITE);  // the finish wall
  gfx->fillRect(0, LANE_Y0 + 3 * LANE_H, 466, 466 - (LANE_Y0 + 3 * LANE_H), C565(0xee, 0xf2, 0xf4));
}

// skating: ice rink with its barrier and the red and blue lines
static void drawRink() {
  drawSky(70, C565(0x30, 0x3a, 0x5a));  // indoor arena
  drawStands(70, 130);
  gfx->fillRect(0, 130, 466, 14, UI_WHITE);  // barrier
  for (int x = 0; x < 466; x += 60) gfx->fillRect(x, 133, 30, 8, C565(0x4f, 0x93, 0xc4));
  drawLanes(C565(0xe4, 0xf2, 0xfa), C565(0x9c, 0xc4, 0xe4));
  gfx->fillRect(CX - 2, LANE_Y0, 4, 3 * LANE_H, C565(0xe8, 0x50, 0x3a));  // central red line
  gfx->fillRect(0, LANE_Y0 + 3 * LANE_H + 2, 466, 466 - (LANE_Y0 + 3 * LANE_H + 2), C565(0xe4, 0xf2, 0xfa));
}

// torch: city streets
static void drawRoad() {
  drawSky(150, C565(0xf8, 0xc0, 0x80));  // dusk
  static const int16_t EDIF[8][2] = { { 0, 60 }, { 50, 90 }, { 95, 45 }, { 150, 100 }, { 215, 70 }, { 270, 110 },
                                      { 340, 55 }, { 395, 85 } };
  for (int i = 0; i < 8; i++) {  // buildings with windows
    int x = EDIF[i][0], h = EDIF[i][1];
    gfx->fillRect(x, 150 - h, 52, h, C565(0x6a, 0x5a, 0x7a));
    for (int y = 150 - h + 8; y < 144; y += 14)
      for (int wx = x + 8; wx < x + 46; wx += 14) gfx->fillRect(wx, y, 6, 6, C565(0xf8, 0xe0, 0x90));
  }
  drawLanes(C565(0x5a, 0x5e, 0x68), C565(0xf8, 0xf8, 0xf8));
  gfx->fillRect(0, LANE_Y0 + 3 * LANE_H + 2, 466, 466 - (LANE_Y0 + 3 * LANE_H + 2), C565(0xa0, 0xa4, 0xac));
}

// cross-country: dirt path in the forest at nightfall, logs to jump
static void drawTrail() {
  drawSky(150, C565(0x3a, 0x3a, 0x6a));
  for (int x = -10; x < 466; x += 46) {  // trees
    gfx->fillTriangle(x, 150, x + 46, 150, x + 23, 70 + (x * 7) % 30, C565(0x2a, 0x6a, 0x4a));
    gfx->fillRect(x + 20, 140, 6, 12, C565(0x6a, 0x48, 0x30));
  }
  drawLanes(C565(0x9a, 0x70, 0x48), C565(0x7a, 0x58, 0x38));
  gfx->fillRect(0, LANE_Y0 + 3 * LANE_H + 2, 466, 466 - (LANE_Y0 + 3 * LANE_H + 2), C565(0x2a, 0x6a, 0x4a));
  for (int lane = 0; lane < 3; lane++)
    for (int i = 0; i < HU_N; i++) {  // logs
      int x = trackX(obstaclePos(i)), y = laneTop(lane) + 40;
      gfx->fillRoundRect(x - 12, y, 26, 12, 5, C565(0x7a, 0x50, 0x2a));
      gfx->fillCircle(x + 12, y + 6, 5, C565(0xc8, 0x98, 0x60));
    }
}

static const uint16_t FLAG_COL[3] = { 0xEA87, 0x4C98, 0x9B9A };  // player, rival 1, rival 2

static void drawLongJumpField(int hechos) {
  drawSky(80, SKY);
  drawStands(80, 160);
  gfx->fillRect(0, 160, 466, 306, GRASS);
  gfx->fillRect(20, 268, LJ_BOARD_X - 20, 14, C565(0xc0, 0x60, 0x48));  // runway
  gfx->fillRect(LJ_BOARD_X - 4, 266, 8, 18, UI_WHITE);                  // board
  gfx->fillRect(LJ_BOARD_X + 12, 262, 214, 24, C565(0xe8, 0xcc, 0x8c));  // pit
  gfx->setTextColor(UI_INK);
  setSize(1);
  for (int m = 3; m <= 9; m++) {
    int x = LJ_BOARD_X + m * LJ_PX_M;
    gfx->fillRect(x, 286, 2, 6, UI_INK);
    char n[4];
    snprintf(n, sizeof(n), "%d", m);
    setCur(x - 2, 296);
    printT(n);
  }
  for (int k = 0; k < hechos; k++) {  // flags of those who already jumped
    int i = turnAthlete(k), x = LJ_BOARD_X + (int)(marks[i] * LJ_PX_M);
    gfx->fillRect(x, 238, 2, 26, UI_INK);
    gfx->fillTriangle(x + 2, 238, x + 2, 250, x + 14, 244, FLAG_COL[i]);
  }
}

static int hjBarY(float h) { return HJ_GROUND - (int)((h - 0.5f) * 110); }

static void drawHighJumpField(float bar) {
  drawSky(80, SKY);
  drawStands(80, 150);
  gfx->fillRect(0, 150, 466, 316, GRASS);
  gfx->fillRect(270, HJ_GROUND - 16, 150, 22, C565(0x2f, 0x6c, 0xd8));  // mat
  int by = hjBarY(bar);
  gfx->fillRect(292, by - 4, 4, HJ_GROUND - by + 4, UI_INK);  // posts
  gfx->fillRect(368, by - 4, 4, HJ_GROUND - by + 4, UI_INK);
  gfx->fillRect(292, by, 80, 4, C565(0xf8, 0xd0, 0x40));
}

// weights: wooden platform with spotlights
static void drawLiftStage() {
  drawSky(150, C565(0x2a, 0x24, 0x3a));  // dark hall
  drawStands(90, 150);
  gfx->fillTriangle(120, 0, 90, 150, 150, 150, C565(0x4a, 0x44, 0x5a));  // spotlights
  gfx->fillTriangle(346, 0, 316, 150, 376, 150, C565(0x4a, 0x44, 0x5a));
  gfx->fillRect(0, 150, 466, 316, C565(0x3a, 0x34, 0x4a));
  gfx->fillRect(110, 290, 246, 22, C565(0xc0, 0x90, 0x58));  // platform
  gfx->fillRect(110, 312, 246, 6, C565(0x8a, 0x60, 0x38));
}

// the bar: red plates on the sides, at height y
static void drawBarbell(int cx, int y) {
  gfx->fillRect(cx - 70, y - 2, 140, 5, C565(0xc8, 0xcc, 0xd4));
  for (int s = -1; s <= 1; s += 2) {
    gfx->fillRect(cx + s * 56 - 5, y - 18, 10, 36, C565(0xe8, 0x50, 0x3a));
    gfx->fillRect(cx + s * 66 - 4, y - 13, 8, 26, C565(0x30, 0x30, 0x38));
  }
}

// diving: pool and springboard on the left
#define DIVE_TOP 150
#define DIVE_WATER 290
static void drawDivePool() {
  drawSky(80, SKY);
  drawStands(80, 140);
  gfx->fillRect(0, 140, 466, DIVE_WATER - 140, C565(0xee, 0xf2, 0xf4));
  gfx->fillRect(60, DIVE_TOP, 12, DIVE_WATER - DIVE_TOP, C565(0xaa, 0xb0, 0xbc));  // tower
  gfx->fillRect(60, DIVE_TOP, 110, 8, C565(0x4f, 0x93, 0xc4));                     // platform
  gfx->fillRect(0, DIVE_WATER, 466, 466 - DIVE_WATER, C565(0x2e, 0x8c, 0xd8));
  int fase = (int)(chTime * 30) % 24;
  for (int y = DIVE_WATER + 10; y < 400; y += 14)
    for (int x = ((y / 14) % 2) * 12 - fase; x < 466; x += 24) gfx->fillRect(x, y, 10, 2, C565(0x6c, 0xb8, 0xf0));
}

// climbing: wall with coloured holds, one route per athlete
#define WALL_TOP 110
#define WALL_BOT 340
static int climbX(int i) {
  if (nAth == 2) return i == 0 ? 290 : 176;
  static const int X3[3] = { 233, 120, 346 };
  return X3[i];
}
static void drawWall() {
  drawSky(466, C565(0x8a, 0xb8, 0xd8));
  gfx->fillRect(60, 60, 346, 320, C565(0x9a, 0x84, 0x6a));  // the wall
  static const uint16_t PRESA[4] = { C565(0xe8, 0x50, 0x3a), C565(0xf8, 0xd0, 0x40), C565(0x58, 0xb8, 0x68),
                                     C565(0x4f, 0x93, 0xc4) };
  for (int k = 0; k < 40; k++) {
    int x = 70 + (k * 67) % 326, y = 70 + (k * 41) % 300;
    gfx->fillCircle(x, y, 5, PRESA[k % 4]);
  }
  for (int i = 0; i < nAth; i++) gfx->drawFastVLine(climbX(i), 60, WALL_BOT - 60, UI_WHITE);  // ropes
  gfx->fillRect(0, WALL_BOT + 10, 466, 466 - WALL_BOT - 10, GRASS);
}

// ---------- the athletes ----------

static void drawAthlete(int i, bool moving, int x, int ground, uint8_t maxS) {
  PmdMon &m = *athPmd[i];
  if (!m.loaded) {  // no SD: a circle
    gfx->fillCircle(x, ground - 18, 16, i == 0 ? UI_BAR_WARN : UI_INK);
    return;
  }
  uint8_t act = moving && m.has(PMD_WALKR) ? PMD_WALKR : PMD_IDLE;
  drawPmdActM(m, act, x, ground, (uint32_t)(chTime * 1500) + i * 137, true, false, maxS);
}

static float racePos(int i) {
  if (chStage != CH_PLAY && chStage != CH_DONE) return 0;
  float p = chTime / marks[i];
  return p > 1 ? 1 : p;
}

// each athlete's lane: the player in the middle
static int laneOf(int i) { return i == 0 ? 1 : (i == 1 ? 0 : 2); }

static void drawRacers() {
  for (int lane = 0; lane < 3; lane++) {  // back to front
    int i = -1;
    for (int k = 0; k < nAth; k++) if (laneOf(k) == lane) i = k;
    if (i < 0) continue;
    float p = racePos(i);
    int x = trackX(p), g = laneTop(lane) + 54;
    bool mueve = chStage == CH_PLAY && p < 1;
    if ((chEv == EV_HURDLES || chEv == EV_TRAIL) && mueve)  // jumps hurdles and logs
      for (int h = 0; h < HU_N; h++) {
        float d = (p - obstaclePos(h)) / 0.05f;
        if (d > -1 && d < 1) g -= (int)(cosf(d * 1.5708f) * 30);
      }
    if (chEv == EV_SWIM) {
      g = laneTop(lane) + 40;
      drawAthlete(i, mueve, x, g, 2);
      gfx->fillRect(x - 46, laneTop(lane) + 28, 92, LANE_H - 30, C565(0x2e, 0x8c, 0xd8));  // in the water
      if (mueve)
        for (int k = 0; k < 4; k++) gfx->fillCircle(x - 34 - k * 7, laneTop(lane) + 26 + (k % 2) * 6, 3, UI_WHITE);
      continue;
    }
    drawAthlete(i, mueve, x, g, 2);
    if (chEv == EV_TORCH) {  // the lit torch
      gfx->fillRect(x + 22, g - 46, 4, 18, C565(0xc0, 0xa0, 0x60));
      gfx->fillCircle(x + 24, g - 50, 6, C565(0xf8, 0x90, 0x30));
      gfx->fillCircle(x + 24, g - 53, 3, C565(0xf8, 0xe0, 0x60));
    }
    if (chEv == EV_SKATE && mueve)  // trail on the ice
      gfx->drawFastHLine(x - 50, g - 2, 30, C565(0x9c, 0xc4, 0xe4));
  }
}

// races: each lane's number on the left and, below, who is in each one (the
// player in red, as in the results): on the track you couldn't tell who was who
static void drawRaceLegend() {
  int n = 0;
  for (int lane = 0; lane < 3; lane++) {
    for (int k = 0; k < nAth; k++) {
      if (laneOf(k) != lane) continue;
      char c[4];
      snprintf(c, sizeof(c), "%d", lane + 1);
      gfx->setTextColor(UI_WHITE);
      setSize(2);
      setCur(20, laneTop(lane) + 22);
      printT(c);
      n++;
    }
  }
  int y0 = 340, h = n * 24 + 12;
  gfx->fillRoundRect(CX - 120, y0, 240, h, 12, UI_BG_DAY);
  gfx->drawRoundRect(CX - 120, y0, 240, h, 12, UI_INK);
  int row = 0;
  for (int lane = 0; lane < 3; lane++)
    for (int k = 0; k < nAth; k++) {
      if (laneOf(k) != lane) continue;
      char l[48];
      snprintf(l, sizeof(l), "%d  %s", lane + 1, athName[k]);
      gfx->setTextColor(k == 0 ? UI_BAR_BAD : UI_INK);
      setSize(2);
      setCur(CX - 100, y0 + 8 + row * 24);
      printT(l);
      row++;
    }
}

static void drawClimbers() {
  for (int i = 0; i < nAth; i++) {
    float p = racePos(i);
    int y = WALL_BOT - (int)(p * (WALL_BOT - WALL_TOP - 40));
    drawAthlete(i, chStage == CH_PLAY && p < 1, climbX(i), y, 2);
  }
  // the bell at the top
  gfx->fillRect(60, WALL_TOP - 30, 346, 4, C565(0xf8, 0xd0, 0x40));
}

// jumps and the rest by turns: turn k and seconds within the turn
static void turnNow(int &k, float &t) {
  k = (int)(chTime / turnSecs());
  t = chTime - k * turnSecs();
  if (k > nAth - 1) { k = nAth - 1; t = turnSecs(); }
}

static void drawTurns() {
  int k;
  float t;
  turnNow(k, t);
  if (chStage == CH_READY || chStage == CH_COUNT) k = 0, t = 0;
  int i = turnAthlete(k);
  float m = marks[i];
  if (chEv == EV_LONGJUMP) {
    drawLongJumpField(t >= 2.1f ? k + 1 : k);
    if (t < 1.2f) {  // run-up
      drawAthlete(i, chStage == CH_PLAY, 40 + (int)(t / 1.2f * (LJ_BOARD_X - 40)), 268, 3);
    } else {         // flight and landing in the pit
      float p = t < 2.1f ? (t - 1.2f) / 0.9f : 1.0f;
      drawAthlete(i, p < 1, LJ_BOARD_X + (int)(p * m * LJ_PX_M), 268 - (int)(sinf(3.1416f * p) * (20 + m * 8)), 3);
    }
  } else if (chEv == EV_HIGHJUMP) {
    drawHighJumpField(m);
    int x = 170, y = HJ_GROUND;
    if (t >= 0.5f) {  // runs and goes over the bar
      float q = t < 1.4f ? (t - 0.5f) / 0.9f : 1.0f;
      x = 200 + (int)(q * 170);
      y = HJ_GROUND - (int)(sinf(3.1416f * q) * (HJ_GROUND - hjBarY(m) + 14));
    } else {
      x = 170 + (int)(t / 0.5f * 30);
    }
    drawAthlete(i, chStage == CH_PLAY && t < 1.4f, x, y, 3);
  } else if (chEv == EV_LIFT) {
    drawLiftStage();
    gPmdTopY = 292 - 36;  // no sprite: the circle
    drawAthlete(i, false, CX, 292, 3);
    // the bar rises from the floor to just above the head
    float q = t < 0.6f ? 0 : (t < 1.5f ? (t - 0.6f) / 0.9f : 1.0f);
    int top = gPmdTopY - 16;
    if (top < 160) top = 160;
    drawBarbell(CX, 280 - (int)(q * (280 - top)));
  } else {  // diving: from the platform into the water, with a splash
    drawDivePool();
    if (t < 0.6f) {
      drawAthlete(i, false, 130, DIVE_TOP, 3);
    } else if (t < 1.5f) {
      float q = (t - 0.6f) / 0.9f;
      int x = 130 + (int)(q * 150), y = DIVE_TOP - (int)(sinf(3.1416f * q * 0.6f) * 50) + (int)(q * q * (DIVE_WATER - DIVE_TOP + 30));
      drawAthlete(i, true, x, y, 3);
    } else {  // into the water: the smaller the splash, the better (more points)
      int r = 30 - (int)(m / 5);
      if (r < 6) r = 6;
      for (int s = 0; s < 6; s++) gfx->fillCircle(280 - r + s * r * 2 / 5, DIVE_WATER - 8 - (s % 3) * 8, 4, UI_WHITE);
    }
  }
}

// ---------- screens ----------

static void label(const char *t, int y, int size, uint16_t col) {
  gfx->setTextColor(col);
  setSize(size);
  setCur(centerX(t, size), y);
  printT(t);
}

// light sign so it reads over the venue
static void sportsBox(int y, int h, int w) {
  gfx->fillRoundRect(CX - w / 2, y, w, h, 16, UI_BG_DAY);
  gfx->drawRoundRect(CX - w / 2, y, w, h, 16, UI_INK);
}
// top scoreboard: narrow, since at the top the round screen cuts the sides
static void hudBox() {
  gfx->fillRoundRect(CX - 110, 24, 220, 40, 14, UI_BG_DAY);
  gfx->drawRoundRect(CX - 110, 24, 220, 40, 14, UI_INK);
}

// a mark with its unit
void fmtMark(char *b, size_t n, uint8_t ev, float v) {
  unsigned c;
  switch (eventUnit(ev)) {
    case UNIT_METERS:
      c = (unsigned)(v * 100 + 0.5f);
      snprintf(b, n, T(S_METERS_FMT), c / 100, c % 100);
      break;
    case UNIT_KG: snprintf(b, n, T(S_KG_FMT), (unsigned)v); break;
    case UNIT_POINTS: snprintf(b, n, T(S_PTS_FMT), (unsigned)v, (unsigned)(v * 10) % 10); break;
    case UNIT_MINSEC: snprintf(b, n, T(S_MINSEC_FMT), (unsigned)v / 60, (unsigned)v % 60); break;
    default: snprintf(b, n, T(S_SECS_FMT), (unsigned)v, (unsigned)(v * 10) % 10);
  }
}

// tournament menu: the 11 events in two columns
#define MENU_Y0 82
#define MENU_H 46
static void renderSportsMenu() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  label(T(S_HUB_SPORTS), 36, 3, UI_INK);
  for (int i = 0; i < EV_COUNT; i++) {
    int col = i % 2, row = i / 2;
    int x = col ? CX + 4 : CX - 154, y = MENU_Y0 + row * MENU_H;
    if (i == EV_COUNT - 1 && EV_COUNT % 2) x = CX - 75;  // the last one alone, in the middle
    gfx->fillRoundRect(x, y, 150, 40, 12, EV_COL[i]);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(x + (150 - textW(T(EV_NAME[i]), 2)) / 2, y + 12);
    printT(T(EV_NAME[i]));
  }
  label(T(S_SWIPE_R_BACK), 372, 2, UI_HINT);
}
static int menuHit(int16_t x, int16_t y) {
  if (y < MENU_Y0) return -1;
  int row = (y - MENU_Y0) / MENU_H;
  if (row > (EV_COUNT - 1) / 2) return -1;
  int i = row * 2 + (x >= CX ? 1 : 0);
  if (EV_COUNT % 2 && row == (EV_COUNT - 1) / 2) i = EV_COUNT - 1;
  return i < EV_COUNT ? i : -1;
}

// top scoreboard while playing: the time, or who's up and their mark
static void drawHud() {
  char a[24];
  hudBox();
  if (!byTurns()) {
    float t = chTime;
    if (racePos(0) >= 1) t = marks[0];  // the player already arrived: their time
    fmtMark(a, sizeof(a), chEv, t);
    label(a, 36, 2, UI_INK);
    return;
  }
  int k;
  float t;
  turnNow(k, t);
  int i = turnAthlete(k);
  label(athName[i], 36, 2, i == 0 ? UI_BAR_BAD : UI_INK);
  if (t >= turnSecs() - 1.1f) {  // their turn already ended: their mark
    fmtMark(a, sizeof(a), chEv, marks[i]);
    sportsBox(186, 50, 340);
    label(a, 200, 3, UI_INK);
  }
}

// order of the athletes by mark (ties go to the player)
static void ranking(int orden[3]) {
  for (int i = 0; i < 3; i++) orden[i] = i;
  bool menos = eventLowerWins(chEv);
  for (int a = 0; a < nAth; a++)
    for (int b = a + 1; b < nAth; b++) {
      float x = marks[orden[a]], y = marks[orden[b]];
      bool mejor = menos ? y < x || (y == x && orden[b] == 0) : y > x || (y == x && orden[b] == 0);
      if (mejor) { int t = orden[a]; orden[a] = orden[b]; orden[b] = t; }
    }
}

// tournament: podium (gold in the middle, silver on the left, bronze on the right)
static void renderPodium() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  static const StrId MEDAL[3] = { S_GOLD, S_SILVER, S_BRONZE };
  static const uint16_t MEDAL_COL[3] = { 0xE5CC, 0xAD97, 0xB3C8 };
  static const uint16_t MEDAL_INK[3] = { 0xBC23, 0x7BF1, 0x9A86 };  // title: the same, darker (on the light background)
  label(T(MEDAL[chPlace - 1]), 40, 3, MEDAL_INK[chPlace - 1]);
  int orden[3];
  ranking(orden);
  // los empates comparten puesto: con un amigo cada placa pone primero a su jugador, y con la misma marca
  // una decia "1. 你 2. B" y la otra "1. 你 2. A" (los dos tienen el oro)
  int puesto[3];
  for (int k = 0; k < 3; k++) puesto[k] = k > 0 && marks[orden[k]] == marks[orden[k - 1]] ? puesto[k - 1] : k + 1;
  static const int PX[3] = { CX, CX - 100, CX + 100 }, PH[3] = { 70, 48, 32 };
  for (int k = 0; k < 3; k++) {
    gfx->fillRect(PX[k] - 48, 300 - PH[k], 96, PH[k], MEDAL_COL[k]);
    gfx->drawRect(PX[k] - 48, 300 - PH[k], 96, PH[k], UI_INK);
    char n[4];
    snprintf(n, sizeof(n), "%d", puesto[k]);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(PX[k] - textW(n, 2) / 2, 300 - PH[k] + 8);  // the place, on its podium block
    printT(n);
    drawAthlete(orden[k], false, PX[k], 300 - PH[k], 2);
  }
  for (int k = 0; k < 3; k++) {  // marks of all three
    int i = orden[k];
    char v[24], line[56];
    fmtMark(v, sizeof(v), chEv, marks[i]);
    snprintf(line, sizeof(line), "%d. %s  %s", puesto[k], athName[i], v);
    label(line, 318 + k * 22, 2, i == 0 ? UI_BAR_BAD : UI_INK);
  }
  if (chPlace == 1 && !chPractice)  // the stone of the day (console training doesn't give it)
    label(T(chStone ? S_GOT_STONE : S_STONE_TODAY), 92, 2, chStone ? UI_BAR_OK : UI_HINT);
}

// gym: who won this round (and gyms.ino paints the series score on top)
static void renderRound() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  int ts = textW(chTitle, 2) <= 276 ? 2 : 1;  // at the top the circle is narrow: "Professor Kukui  Round 1/3"
  label(chTitle, ts == 2 ? 40 : 44, ts, UI_INK);
  label(T(chRoundWon ? S_ROUND_WON : S_ROUND_LOST), 76, 3, chRoundWon ? UI_BAR_OK : UI_BAR_BAD);
  for (int i = 0; i < 2; i++) {
    int x = i == 0 ? CX - 90 : CX + 90;
    drawAthlete(i, false, x, 250, 2);
    char v[24];
    fmtMark(v, sizeof(v), chEv, marks[i]);
    gfx->setTextColor(i == 0 ? UI_BAR_BAD : UI_INK);
    setSize(2);
    setCur(x - textW(athName[i], 2) / 2, 262);
    printT(athName[i]);
    setCur(x - textW(v, 2) / 2, 288);
    printT(v);
  }
  gymScoreLine(330, chRoundWon);  // gyms.ino: 1 : 0
  label(T(S_TAP_NEXT), 372, 2, UI_HINT);
}

void renderSports() {
  uint32_t now = millis();
  if (chStage == CH_MENU) {
    renderSportsMenu();
    drawToast();
    gfx->flush();
    return;
  }
  if (chStage == CH_WAIT) {  // waiting for the friend (with a deadline)
    if (now - chT0 > 35000) {
      toast(T(S_FR_GONE));
      chStage = CH_MENU;
      tapGuard(600);
    }
    renderSportsMenu();
    lkPanel(nullptr, T(S_FR_WAIT_FRIEND), nullptr);
    drawToast();
    gfx->flush();
    return;
  }
  if (chStage == CH_COUNT || chStage == CH_PLAY) wakeScreen(now);  // while watching it doesn't dim
  if (chStage == CH_COUNT && now - chT0 >= 2100) {
    chStage = CH_PLAY;
    chT0 = now;
  }
  if (chStage == CH_PLAY) {
    chTime = (now - chT0) / 1000.0f * (byTurns() ? 1.0f : raceRate());
    if (chTime >= playEnd()) finishEvent();
  }
  if (chStage == CH_DONE) {
    if (chGym) renderRound();
    else renderPodium();
    gfx->flush();
    return;
  }
  gfx->fillScreen(RGB565_BLACK);
  if (chEv == EV_SWIM) drawPool();
  else if (chEv == EV_SKATE) drawRink();
  else if (chEv == EV_TORCH) drawRoad();
  else if (chEv == EV_TRAIL) drawTrail();
  else if (isRace()) drawTrack();
  if (isRace()) {
    drawRacers();
    if (chStage != CH_READY) drawRaceLegend();
  } else if (isClimb()) { drawWall(); drawClimbers(); }
  else drawTurns();
  if (chStage == CH_READY) {
    char vs[96];
    // wide: "Bonus: Ténèbres, Spectre, Poison" or "Wellenbrecher Marinus  Runde 1/3" (32 letters)
    sportsBox(136, 182, 400);
    label(T(EV_NAME[chEv]), 150, 3, UI_INK);
    label(T(EV_HOW[chEv]), 190, 2, UI_INK);
    label(T(EV_BONUS[chEv]), 216, 2, UI_INK);
    if (chGym) snprintf(vs, sizeof(vs), "%s  vs  %s", athName[0], athName[1]);
    else snprintf(vs, sizeof(vs), T(S_VS_FMT), athName[1], athName[2]);
    label(chGym ? chTitle : vs, 242, 2, UI_INK);
    if (chGym) label(vs, 268, 2, UI_INK);
    else {
      float tb = typeBonus(chEv, typeOf(pet.speciesId));  // what the companion gets for its type
      if (tb != 1.0f) {
        char yo[24];
        snprintf(yo, sizeof(yo), T(tb > 1 ? S_BONUS_UP_FMT : S_BONUS_DOWN_FMT), (unsigned)(fabsf(tb - 1) * 100 + 0.5f));
        label(yo, 268, 2, tb > 1 ? UI_BAR_OK : UI_BAR_BAD);
      }
    }
    label(T(S_TAP_START), 294, 2, UI_BAR_OK);
  } else if (chStage == CH_COUNT) {
    uint32_t e = now - chT0;
    char n[16];
    if (e < 1800) snprintf(n, sizeof(n), "%lu", (unsigned long)(3 - e / 600));
    else strcpy(n, T(S_GO));
    sportsBox(176, 70, 340);
    label(n, 192, 4, UI_INK);
  } else {
    drawHud();
  }
  gfx->flush();
}

void sportsTap(int16_t x, int16_t y) {
  switch (chStage) {
    case CH_MENU: {
      int i = menuHit(x, y);
      if (i >= 0) {
        sfxPlay(SFX_TAP);
        if (chFriend < 0) {
          startEvent(i);
          break;
        }
        FInvite v;  // with a friend: they're invited to this event and their yes is awaited
        v.kind = FK_RACE;
        v.a = (uint8_t)i;
        if (!friendInvite(chFriend, v)) {
          toast(T(S_FR_GONE));
          break;
        }
        chEv = i;
        chStage = CH_WAIT;
        chT0 = millis();
      }
      break;
    }
    case CH_READY:
      chStage = CH_COUNT;
      chT0 = millis();
      break;
    case CH_DONE:  // next (not with a tap right as the result comes out)
      if (millis() - chT0 < 1500) break;
      if (chGym) {
        chOpen = false;
        if (gymsOpen) gymRoundDone(chRoundWon);  // gyms.ino: the next event or the end
        break;                                    // (if I'm helping a friend, they send the next one)
      }
      if (chFriend >= 0 && !chHost) {  // I went to a friend's race: back to "见面"
        closeSports();
        break;
      }
      for (int i = 0; i < 2; i++) rivalPmd[i].unload();
      chStage = CH_MENU;
      tapGuard(600);  // el menu sale bajo el dedo: un doble toque empezaba otra prueba (o invitaba al amigo)
      break;
    default:  // it plays by itself: watching, no need to touch
      break;
  }
}

void sportsSwipe(int dir) {
  if (dir <= 0 || chGym) return;  // in a gym you don't leave halfway
  if (chStage == CH_WAIT) {      // no longer waiting for the friend
    friendCancel(chFriend);
    chStage = CH_MENU;
    return;
  }
  if (chFriend >= 0 && !chHost && chStage == CH_DONE) {
    closeSports();
    return;
  }
  if (chStage == CH_COUNT || chStage == CH_PLAY) return;  // while playing you don't leave by accident
  if (chStage == CH_MENU) closeSports();  // to activities
  else {
    for (int i = 0; i < 2; i++) rivalPmd[i].unload();
    chStage = CH_MENU;
  }
}
