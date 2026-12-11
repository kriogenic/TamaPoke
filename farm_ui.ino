// Farm and memory album screens.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- farm: companions stored on the SD card ----------

// short notice at the top (used by the main screen and the farm)
void drawToast() {
  if (!toastMsg || !timeLeft(toastUntil)) return;
  setSize(2);
  int w = textW(toastMsg, 2) + 32;
  gfx->fillRoundRect(CX - w / 2, 92, w, 40, 12, UI_INK);
  gfx->setTextColor(UI_WHITE);
  setCur(CX - w / 2 + 16, 104);
  printT(toastMsg);
}

// Confirm before spending points (shop, leisure): what (l1) and how much (l2), YES / NO. Like the
// backup restore one. askTap: 1 = YES, 0 = NO or outside (cancels)
void drawAskBox(const char *l1, const char *l2) {
  gfx->fillRoundRect(64, 160, 338, 160, 16, UI_WHITE);
  gfx->drawRoundRect(64, 160, 338, 160, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(l1, 2), 184);
  printT(l1);
  setCur(centerX(l2, 2), 214);
  printT(l2);
  gfx->fillRoundRect(118, 252, 100, 52, 12, UI_BAR_OK);
  gfx->fillRoundRect(248, 252, 100, 52, 12, UI_BAR_BAD);
  gfx->setTextColor(UI_WHITE);
  setCur(118 + (100 - textW(T(S_YES), 2)) / 2, 270);
  printT(T(S_YES));
  setCur(248 + (100 - textW(T(S_NO), 2)) / 2, 270);
  printT(T(S_NO));
}
int askTap(int16_t x, int16_t y) { return (x >= 118 && x <= 218 && y >= 252 && y <= 304) ? 1 : 0; }

// ---------- favourites (issue #17) ----------

// half-width-r heart at (cx, cy): two lobes and a triangle; in > 0, the same in px
// further inside (to leave only the outline)
static void heartFill(int cx, int cy, int r, int in, uint16_t c) {
  int a = (r * 5 + 4) / 9, d = r * 4 / 9, ly = cy - r * 7 / 18;  // lobes: radius, spacing and height
  int w = d + a - in, by = ly + a / 3 - in;                        // triangle base
  gfx->fillCircle(cx - d, ly, a - in, c);
  gfx->fillCircle(cx + d, ly, a - in, c);
  gfx->fillTriangle(cx - w, by, cx + w, by, cx, cy + r * 17 / 18 - in * 3 / 2, c);
}

// the favourites heart: big on the farm card (filled or outline only, over the
// daytime background) and small (r 6) at the top left of the picker cells (on the right
// go the shiny and the gym star). The pink of the gesture hearts
void drawFavHeart(int cx, int cy, int r, bool on) {
  heartFill(cx, cy, r, 0, C565(0xe8, 0x40, 0x68));
  if (!on) heartFill(cx, cy, r, 3, UI_BG_DAY);
}

// the farm pick lists (gyms, leisure): into order (room for PET_DEX_MAX) their
// indices in the farm, favourites first; returns how many (0: no memory)
int farmFavOrder(int *order) {
  static int16_t *dex = nullptr;  // in PSRAM, like the farm
  if (!dex) dex = (int16_t *)ps_malloc(PET_DEX_MAX * sizeof(int16_t));
  if (!dex) return 0;
  int n = farmCount();
  for (int i = 0; i < n; i++) dex[i] = farmAt(i).speciesId;
  n = favFirst(pet, dex, n, order);
  int home = 0;
  for (int k = 0; k < n; k++)
    if (!guestAbroad(dex[order[k]])) order[home++] = order[k];
  return home;
}

// farewell (at the end of its cycle): it goes to live on the farm, it doesn't disappear. It used to leave
// for good and an accidental tap on "farewell" lost it. If it can't be saved, it doesn't say goodbye
void farewellToFarm() {
  if (pet.isEgg() || pet.ceremony) return;
  if (!farmReady()) { toast(T(S_NEED_SD)); return; }
  // one per species (issue #20): farmPut would overwrite the one there. It stays; it can be released
  if (pet.inFarm(pet.speciesId)) { toast(T(S_FARM_HAS_ONE)); return; }
  PetRec r;
  pet.exportRec(r);
  r.farDeclinedAge = r.ageMinutes + 1440;  // if it comes up again, don't ask right away
  if (!farmPut(pet, r)) { toast(T(S_NEED_SD)); return; }
  pet.startFarewell();
}

// COLLECT: stores the companion as is on the farm and says goodbye towards it
void collectCurrent() {
  if (pet.isEgg() || pet.ceremony) return;
  if (!farmReady()) { toast(T(S_NEED_SD)); return; }
  if (pet.inFarm(pet.speciesId)) { toast(T(S_FARM_HAS_ONE)); return; }  // as in the farewell
  PetRec r;
  pet.exportRec(r);
  if (farmPut(pet, r)) pet.startCollect();
}

// ---------- activities: the page left of the main one ----------
// five-row pages (the friends one, mail_ui.ino): the fifth ends at y=384, still inside
// the circle: there you can draw from x=54 to 412
#define HUB_ROW_X 63
#define HUB_ROW_W 340
#define HUB_ROW_H 56
#define HUB_ROW_Y0 80
#define HUB_ROW_STEP 62
#define HUB_ROWS 5
// activities has six: farm, tournament, gyms, leisure, "见面" and Pokemon GO Plus, closer
// together (like the friend menu, friend_play.ino): the sixth ends at y=390
#define HUB_MENU_Y0 76
#define HUB_MENU_STEP 53
#define HUB_MENU_H 49
enum { HUB_FARM, HUB_SPORTS, HUB_GYMS, HUB_FUN, HUB_LINK, HUB_PGO, HUB_MENU_ROWS };

void openHub() {
  if (pet.ceremony) return;
  hubOpen = true;
}

// why you can't compete now (nullptr = you can)
const char *sportsBlocked() {
  if (pet.vacant || pet.isEgg()) return T(S_NO_PARTNER);
  if (pet.sleeping) return T(S_ASLEEP);
  if (pet.sick) return T(S_SICK);
  if (pet.evolving()) return T(S_EVOLVING);
  if (pet.questAway()) return T(S_AWAY);
  if (pet.energy < 15) return T(S_TOO_TIRED);
  return nullptr;
}

// a row of height h at y (the friend page has one more row and packs them closer)
static void hubRowAt(int y, int h, uint16_t fill, const char *const *icon, bool on, const char *title, const char *sub) {
  gfx->fillRoundRect(HUB_ROW_X, y, HUB_ROW_W, h, 18, on ? fill : UI_TRACK);
  gfx->drawRoundRect(HUB_ROW_X, y, HUB_ROW_W, h, 18, UI_INK);
  drawMap(icon, 16, HUB_ROW_X + 14, y + (h - 48) / 2, 3, !on);
  int dy = (h - HUB_ROW_H) / 2;  // a shorter row: the text, centred the same
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(HUB_ROW_X + 76, y + 5 + dy);
  printT(title);
  setSize(2);
  setCur(HUB_ROW_X + 76, y + 34 + dy);
  printT(sub);
}

static void hubRow(int row, uint16_t fill, const char *const *icon, bool on, const char *title, const char *sub) {
  hubRowAt(HUB_ROW_Y0 + row * HUB_ROW_STEP, HUB_ROW_H, fill, icon, on, title, sub);
}
static void hubMenuRow(int row, uint16_t fill, const char *const *icon, bool on, const char *title, const char *sub) {
  hubRowAt(HUB_MENU_Y0 + row * HUB_MENU_STEP, HUB_MENU_H, fill, icon, on, title, sub);
}

void renderHub() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_HUB_TITLE), 3), 50);
  printT(T(S_HUB_TITLE));
  char n[24];
  snprintf(n, sizeof(n), T(S_FARM_SUB_FMT), (unsigned)farmCount());
  hubMenuRow(HUB_FARM, 0xB6F2, SPR_ICON_FARM, true, T(S_HUB_FARM), farmReady() ? n : T(S_NEED_SD));
  const char *why = sportsBlocked();
  hubMenuRow(HUB_SPORTS, 0xFF2E, SPR_ICON_TROPHY, !why, T(S_HUB_SPORTS), why ? why : T(S_HUB_SPORTS_HINT));
  char b[32];
  snprintf(b, sizeof(b), T(S_BADGES_TOTAL_FMT), (unsigned)pet.totalBadges());
  hubMenuRow(HUB_GYMS, 0xAEFF, SPR_ICON_GYM, true, T(S_GYMS), b);  // the list also serves as a showcase
  hubMenuRow(HUB_FUN, C565(0xf8, 0xd0, 0xc8), SPR_ICON_FUN, true, T(S_HUB_FUN), T(S_HUB_FUN_HINT));
  hubMenuRow(HUB_LINK, C565(0xd8, 0xd8, 0xf8), SPR_ICON_LINK, true, T(S_HUB_LINK), T(S_HUB_FRIENDS_SUB));
  hubMenuRow(HUB_PGO, pgpState() == PGP_ST_CONNECTED ? C565(0xb8, 0xf0, 0xb8) : C565(0xf8, 0xd8, 0xd8), SPR_ICON_PGO, true,
             T(S_HUB_PGO), pgpEnabled() ? T((StrId)(S_PGO_ST_OFF + (int)pgpState())) : T(S_HUB_PGO_HINT));
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_SWIPE_R_BACK), 2), 392);
  printT(T(S_SWIPE_R_BACK));
  drawToast();
  gfx->flush();
}

void hubTap(int16_t x, int16_t y) {
  if (x < HUB_ROW_X || x >= HUB_ROW_X + HUB_ROW_W || y < HUB_MENU_Y0) return;
  int row = (y - HUB_MENU_Y0) / HUB_MENU_STEP;
  if (row >= HUB_MENU_ROWS || y - HUB_MENU_Y0 - row * HUB_MENU_STEP > HUB_MENU_H) return;  // between rows
  if (row == HUB_FARM) {
    sfxPlay(SFX_TAP);
    openFarm();
  } else if (row == HUB_SPORTS) {
    const char *why = sportsBlocked();
    if (why) { toast(why); return; }
    sfxPlay(SFX_TAP);
    openSports();
  } else if (row == HUB_GYMS) {
    sfxPlay(SFX_TAP);
    openGyms();
  } else if (row == HUB_FUN) {
    sfxPlay(SFX_TAP);
    openFun();
  } else if (row == HUB_PGO) {
    sfxPlay(SFX_TAP);
    openPgo();  // Pokemon GO Plus (pgo_ui.ino)
  } else {
    sfxPlay(SFX_TAP);
    openFriends();  // "好友": "见面" with the ones nearby and mail with the faraway ones (mail_ui.ino)
  }
}

void hubSwipe(int dir) {
  if (dir > 0) hubOpen = false;  // to the right: back to the main screen
}

void openFarm() {
  if (pet.ceremony) return;
  farmOpen = true;
  farmPage = 0;
  farmDetail = -1;
  farmDirty = true;
}

void closeFarm() {
  farmOpen = false;
  albumOpen = false;
  farmDetail = -1;
  galleryPmd.unload();
}

// farm grid: 3 x 3 big cells (thumbnails at x3)
#define FARM_COLS 3
#define FARM_PER_PAGE 9
#define FARM_CELL 106
#define FARM_X0 (CX - FARM_COLS * FARM_CELL / 2)
#define FARM_Y0 70
static int farmPages() { return farmCount() > 0 ? (farmCount() + FARM_PER_PAGE - 1) / FARM_PER_PAGE : 1; }

// it has gone in: to the main screen, to see it (issue #14: the farm opens from activities, and on
// closing it went back to them by itself; it looked like it hadn't worked and was repeated)
static void swappedIn() {
  closeFarm();
  hubOpen = false;
}

// sacar al elegido: el compañero actual entra en la granja en su lugar. Sin compañero
// (hueco) sale sin mas: antes el hueco contaba como huevo y no dejaba sacar a nadie
bool farmSwapIn(int idx) {
  if (pet.ceremony || idx < 0 || idx >= farmCount()) return false;
  int16_t dex = farmAt(idx).speciesId;
  if (guestAbroad(dex)) { toast(guestAbroadText(dex)); return false; }
  if (!pet.canTakeFromFarm()) { toast(T(S_HATCH_FIRST)); return false; }
  PetRec cur, sale;
  // se lee sin sacarlo y se borra de la granja lo ultimo, ya guardado el cambio (importRec guarda en
  // la NVS): si algo falla o se va la luz en medio, como mucho queda repetido, nunca se pierde
  if (!farmPeek(dex, sale)) { toast(T(S_NEED_SD)); return false; }
  if (pet.vacant) {
    pet.importRec(sale);
    farmTake(pet, dex, sale);
    swappedIn();
    return true;
  }
  pet.exportRec(cur);
  // Si se reinicio tras guardar al viajero, su fichero ya esta en su sitio.
  bool viajeroGuardado = gst.abroad.needSwap && guestAbroad(cur.speciesId) && pet.inFarm(cur.speciesId);
  if (!viajeroGuardado && cur.speciesId != dex && pet.inFarm(cur.speciesId)) {
    toast(T(S_FARM_HAS_ONE));
    return false;
  }
  if (!viajeroGuardado && !farmPut(pet, cur)) {  // no se pudo guardar al actual: todo sigue como estaba
    toast(T(S_NEED_SD));
    return false;
  }
  pet.importRec(sale);
  if (cur.speciesId != dex) farmTake(pet, dex, sale);  // same species: its file is already the one that went in
  swappedIn();
  return true;
}

void farmSwipe(int dir) {
  if (albumOpen) {
    albumSwipe(dir);
    return;
  }
  if (farmDetail >= 0) {  // in detail: back to the grid
    farmDetail = -1;
    galleryPmd.unload();
    farmDirty = true;
    return;
  }
  int np = farmPage - dir;  // swiping left goes to the next page
  if (np < 0) { closeFarm(); return; }  // going back from the first = exit
  if (np > farmPages() - 1) np = farmPages() - 1;
  if (np != farmPage) {
    farmPage = np;
    farmDirty = true;
  }
}

#define FARM_BTN_X 143
#define FARM_BTN_Y 352
#define FARM_BTN_W 180
#define FARM_BTN_H 48

#define ALBUM_BTN_X 173
#define ALBUM_BTN_Y 398  // lower down the circle cut it off
#define ALBUM_BTN_W 120
#define ALBUM_BTN_H 32

// fruits for the farm ones: the same rule as the companion (FRUITS_PER_DAY a day,
// on its card); there they don't get hungry, so past the cap nothing is spent
#define FF_Y 128
#define FAV_X (CX + 150)  // the favourite heart, on the right (between the fruits and the button)
#define FAV_Y 200
static PetRec farmRec;        // the card (SD) of the one being viewed: type and abilities
static bool farmRecOk = false;
static PetRec farmUndo;       // the card before the last fruit (FARMUNDO console, tests)
static bool farmUndoOk = false;
// still mega evolved on the farm (issue #18: its 24 h don't stop on going in)
static bool farmRecMega() { return farmRecOk && recIsMega(farmRec, pet.lastSeenEpoch); }
static int fruitRowX(int k) { return CX - 96 + k * 64; }
static bool hasStatFruit() {
  for (int k = 0; k < 4; k++)
    if (pet.bag[ITEM_FRUIT_STA + k]) return true;
  return false;
}
static void feedFarmFruit(int idx, uint8_t item) {
  if (idx < 0 || idx >= farmCount()) return;
  if (guestAbroad(farmAt(idx).speciesId)) { toast(guestAbroadText(farmAt(idx).speciesId)); return; }
  if (pet.bag[item] == 0) { toast(T(S_NONE_LEFT)); return; }
  PetRec r;
  if (!farmPeek(farmAt(idx).speciesId, r)) return;
  uint8_t hoy = (uint8_t)(pet.dayNow() & 0xFF);
  if (r.fruitDay8 != hoy) { r.fruitDay8 = hoy; r.fruitCnt = 0; }
  if (r.fruitCnt >= FRUITS_PER_DAY) { toast(T(S_FRUIT_FULL)); return; }
  if (!fruitRaise(item, r.trAtk, r.trDef, r.trSpe)) { toast(T(S_MAXED)); return; }
  farmUndo = farmRec;  // as it was (farmRec: read when opening the card)
  farmUndoOk = farmRecOk;
  r.fruitCnt++;
  if (!farmPut(pet, r)) return;
  farmRec = r;
  pet.bag[item]--;
  pet.markDirty();
  toast(T(fruitUpMsg(item)));
  sfxPlay(SFX_EAT);
}

void farmTap(int16_t x, int16_t y) {
  if (albumOpen) {
    albumTap(x, y);
    return;
  }
  if (farmDetail < 0 && x >= ALBUM_BTN_X && x <= ALBUM_BTN_X + ALBUM_BTN_W && y >= ALBUM_BTN_Y - 6) {
    albumOpen = true;  // album button, at the bottom
    albumPage = 0;
    farmDirty = true;
    return;
  }
  if (farmDetail >= 0) {
    if (x >= FARM_BTN_X && x <= FARM_BTN_X + FARM_BTN_W && y >= FARM_BTN_Y && y <= FARM_BTN_Y + FARM_BTN_H) {
      farmSwapIn(farmDetail);
      return;
    }
    if (hasStatFruit() && abs(y - FF_Y) <= 26) {  // fruit row: give it one
      for (int k = 0; k < 4; k++)
        if (abs(x - fruitRowX(k)) <= 28) {
          feedFarmFruit(farmDetail, ITEM_FRUIT_STA + k);
          return;
        }
    }
    int dx = x - FAV_X, dy = y - FAV_Y;
    if (dx * dx + dy * dy <= 28 * 28 && farmDetail < farmCount()) {  // the heart: favourite or not
      int16_t d = farmAt(farmDetail).speciesId;
      pet.setFav(d, !pet.isFav(d));
      sfxPlay(SFX_TAP);
      return;
    }
    farmDetail = -1;  // outside the button: back to the grid
    galleryPmd.unload();
    farmDirty = true;
    return;
  }
  if (y < FARM_Y0) { closeFarm(); return; }  // tapping the header = exit
  if (x < FARM_X0) return;
  int c = (x - FARM_X0) / FARM_CELL, r = (y - FARM_Y0) / FARM_CELL;
  if (c >= FARM_COLS || r >= FARM_COLS) return;
  int idx = farmPage * FARM_PER_PAGE + r * FARM_COLS + c;
  if (idx >= farmCount()) return;
  farmDetail = idx;
  tapGuard(700);  // la ficha sale bajo el dedo: un doble toque en la rejilla pulsaba "换" (cambiaba el compañero)
  const FarmEntry &e = farmAt(idx);
  farmRecOk = farmPeek(e.speciesId, farmRec);  // before the sprite: says if it's still Mega
  bool mega = farmRecMega();
  galleryPmd.load(e.speciesId, e.shiny, mega);
  if (mega && !galleryPmd.loaded) galleryPmd.load(e.speciesId, e.shiny);  // no Mega sprite on the SD: the normal one
}

// FARMUNDO console: restores the last farm one given a fruit to how it was
bool farmUndoFruit() {
  if (!farmUndoOk || guestAbroad(farmUndo.speciesId)) return false;
  farmUndoOk = false;
  if (!farmPut(pet, farmUndo)) return false;
  farmRec = farmUndo;
  return true;
}

void renderFarm() {
  if (albumOpen) {
    renderAlbum();
    return;
  }
  if (farmDetail >= 0 && farmDetail < farmCount()) {  // detail: animated, always repainted
    const FarmEntry &e = farmAt(farmDetail);
    const DexEntry &d = DEX_TBL[e.speciesId];
    gfx->fillScreen(RGB565_BLACK);
    gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
    char head[48], nb[40];
    const char *nm = e.nick[0] ? e.nick : dexName(e.speciesId);
    const MegaForm *m = farmRecMega() ? megaFor(e.speciesId) : nullptr;
    if (m) {  // mega evolved: "MEGA ... X", like petName (render.ino)
      char tag[4] = "";
      if (m->tag[0]) snprintf(tag, sizeof(tag), " %s", m->tag);
      snprintf(nb, sizeof(nb), T(S_MEGA_NAME_FMT), nm, tag);
      nm = nb;
    }
    snprintf(head, sizeof(head), "%s%s", e.shiny ? "*" : "", nm);
    gfx->setTextColor(d.accent);
    setSize(3);
    int ts = (textW(head, 3) <= 260) ? 3 : 2;
    setSize(ts);
    setCur(centerX(head, ts), 52);
    printT(head);
    // level and type on one line; below, its abilities (what counts in gyms and tournament)
    char lv[16];
    snprintf(lv, sizeof(lv), T(S_LVL_FMT), farmLevel(e, pet.lastSeenEpoch));
    uint8_t ty = typeOf(e.speciesId);
    const char *tn = T((StrId)(S_TY_NORMAL + ty));
    setSize(2);
    int wl = textW(lv, 2), x0 = CX - (wl + 16 + textW(tn, 2)) / 2;
    gfx->setTextColor(UI_INK);
    setCur(x0, 92);
    printT(lv);
    gfx->setTextColor(TYPE_COL[ty]);
    setCur(x0 + wl + 16, 92);
    printT(tn);
    if (farmRecOk) {
      char tr[48];
      snprintf(tr, sizeof(tr), T(S_TRAIN_FMT), farmRec.trAtk, farmRec.trDef, farmRec.trSpe);
      gfx->setTextColor(UI_INK);
      setCur(centerX(tr, 2), 326);
      printT(tr);
    }
    if (galleryPmd.loaded) drawPmdActM(galleryPmd, PMD_IDLE, CX, 320, millis(), true, false, 5);
    drawFavHeart(FAV_X, FAV_Y, 16, pet.isFav(e.speciesId));  // on top of the creature: always visible
    if (hasStatFruit())  // the fruits in the bag: tapping one gives it
      for (int k = 0; k < 4; k++) {
        uint8_t it = ITEM_FRUIT_STA + k;
        drawFruitIcon(it, fruitRowX(k) - 8, FF_Y, 13, pet.bag[it] == 0 || guestAbroad(e.speciesId));
        char n[8];
        snprintf(n, sizeof(n), "x%u", pet.bag[it]);
        gfx->setTextColor(UI_INK);
        setSize(2);
        setCur(fruitRowX(k) + 8, FF_Y - 7);
        printT(n);
      }
    gfx->fillRoundRect(FARM_BTN_X, FARM_BTN_Y, FARM_BTN_W, FARM_BTN_H, 12, guestAbroad(e.speciesId) ? UI_TRACK : UI_BAR_OK);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(FARM_BTN_X + (FARM_BTN_W - textW(T(S_SWAP), 2)) / 2, FARM_BTN_Y + 16);
    printT(T(S_SWAP));
    drawToast();
    gfx->flush();
    return;
  }

  // the grid is static, except while a notice lasts
  bool avisando = toastMsg && timeLeft(toastUntil);
  if (!farmDirty && !avisando) return;
  farmDirty = avisando;  // repaint once more when the notice goes off
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  char head[24];
  snprintf(head, sizeof(head), T(S_FARM_FMT), (unsigned)farmCount());
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(head, 3), 36);
  printT(head);
  if (!farmReady() || farmCount() == 0) {
    const char *m = farmReady() ? T(S_FARM_EMPTY) : T(S_NEED_SD);
    setSize(2);
    setCur(centerX(m, 2), CY - 8);
    printT(m);
  }
  for (int i = 0; i < FARM_PER_PAGE; i++) {
    int idx = farmPage * FARM_PER_PAGE + i;
    if (idx >= farmCount()) break;
    const FarmEntry &e = farmAt(idx);
    int x = FARM_X0 + (i % FARM_COLS) * FARM_CELL, y = FARM_Y0 + (i / FARM_COLS) * FARM_CELL;
    const uint8_t *t = thumbs.get(e.speciesId);
    if (t) drawThumbIn(t, x, y, 3, false, FARM_CELL);
    if (e.shiny) {
      gfx->setTextColor(UI_BAR_WARN);
      setSize(2);
      setCur(x + FARM_CELL - 22, y + 6);
      printT("*");
    }
    if (guestAbroad(e.speciesId)) {
      int bx = x + FARM_CELL - 29, by = y + FARM_CELL - 22;
      gfx->drawRoundRect(bx + 6, by - 5, 11, 8, 2, UI_INK);
      gfx->fillRoundRect(bx, by, 23, 16, 3, UI_BAR_WARN);
      gfx->drawRoundRect(bx, by, 23, 16, 3, UI_INK);
      gfx->drawFastVLine(bx + 6, by, 16, UI_INK);
      gfx->drawFastVLine(bx + 16, by, 16, UI_INK);
    }
    if (pet.isFav(e.speciesId)) drawFavHeart(x + 12, y + 12, 6, true);
  }
  if (farmPages() > 1) {  // page, left of the album button
    char pg[8];
    snprintf(pg, sizeof(pg), "%d/%d", farmPage + 1, farmPages());
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(ALBUM_BTN_X - 12 - textW(pg, 2), ALBUM_BTN_Y + 8);
    printT(pg);
  }
  // memory album button
  gfx->fillRoundRect(ALBUM_BTN_X, ALBUM_BTN_Y, ALBUM_BTN_W, ALBUM_BTN_H, 10, 0x4C98);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(ALBUM_BTN_X + (ALBUM_BTN_W - textW(T(S_ALBUM), 2)) / 2, ALBUM_BTN_Y + 8);
  printT(T(S_ALBUM));
  drawToast();
  gfx->flush();
}

// ---------- memory album: one row per companion that finished ----------

#define ALBUM_ROWS 4
#define ALBUM_X 70
#define ALBUM_Y 78
#define ALBUM_W 326
#define ALBUM_RH 76

static int albumPages() {
  int n = memoirCount();
  return n > 0 ? (n + ALBUM_ROWS - 1) / ALBUM_ROWS : 1;
}

static void albumDate(uint32_t e, char *out, size_t cap) {
  if (!e) { snprintf(out, cap, "?"); return; }
  time_t t = e;
  struct tm tm;
  gmtime_r(&t, &tm);
  snprintf(out, cap, "%d/%02d/%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

void renderAlbum() {
  bool avisando = toastMsg && timeLeft(toastUntil);
  if (!farmDirty && !avisando) return;
  farmDirty = avisando;
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  int n = memoirCount();
  char head[24];
  snprintf(head, sizeof(head), T(S_ALBUM_FMT), n);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(head, 3), 36);
  printT(head);
  if (n == 0) {
    const char *m = farmReady() ? T(S_ALBUM_EMPTY) : T(S_NEED_SD);
    setSize(2);
    setCur(centerX(m, 2), CY - 8);
    printT(m);
  }
  static const uint16_t END_COL[4] = { UI_BAR_OK, 0x8410, UI_BAR_BAD, 0x4C98 };
  for (int k = 0; k < ALBUM_ROWS; k++) {
    MemRec r;
    if (!memoirGet(albumPage * ALBUM_ROWS + k, r)) break;
    int y = ALBUM_Y + k * ALBUM_RH;
    gfx->fillRoundRect(ALBUM_X, y, ALBUM_W, ALBUM_RH - 6, 10, UI_WHITE);
    const uint8_t *t = thumbs.get(r.speciesId);
    if (t) drawThumb(t, ALBUM_X + 4, y + 3, 2, false);
    char l1[48];
    snprintf(l1, sizeof(l1), "%s%s Lv.%u", r.shiny ? "*" : "", r.nick[0] ? r.nick : dexName(r.speciesId), r.level);
    gfx->setTextColor(DEX_TBL[r.speciesId].accent);
    setSize(2);
    setCur(ALBUM_X + 76, y + 6);
    printT(l1);
    uint8_t e = (r.endType >= CER_FAREWELL && r.endType <= CER_COLLECT) ? r.endType : CER_FAREWELL;
    gfx->setTextColor(END_COL[e - CER_FAREWELL]);
    setCur(ALBUM_X + 76, y + 28);
    printT(T((StrId)(S_END_FAREWELL + e - CER_FAREWELL)));
    int medals = __builtin_popcount(r.medals & ~MED_RETIRED);
    if (medals) {  // star + number of medals
      drawMap(SPR_ICON_STAR, 16, ALBUM_X + ALBUM_W - 64, y + 26, 1, false);
      char m[8];
      snprintf(m, sizeof(m), "%d", medals);
      gfx->setTextColor(UI_INK);
      setCur(ALBUM_X + ALBUM_W - 44, y + 28);
      printT(m);
    }
    char d0[16], d1[16], l3[40];
    albumDate(r.bornEpoch, d0, sizeof(d0));
    albumDate(r.endEpoch, d1, sizeof(d1));
    snprintf(l3, sizeof(l3), "%s - %s", d0, d1);
    gfx->setTextColor(0x8410);
    setSize(1);
    setCur(ALBUM_X + 76, y + 52);
    printT(l3);
  }
  if (albumPages() > 1) {
    char pg[8];
    snprintf(pg, sizeof(pg), "%d/%d", albumPage + 1, albumPages());
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(centerX(pg, 2), 396);
    printT(pg);
  }
  drawToast();
  gfx->flush();
}

void albumSwipe(int dir) {
  int np = albumPage - dir;  // left goes forward
  if (np < 0) {              // going back from the first = back to the farm
    albumOpen = false;
    farmDirty = true;
    return;
  }
  if (np > albumPages() - 1) np = albumPages() - 1;
  if (np != albumPage) {
    albumPage = np;
    farmDirty = true;
  }
}

void albumTap(int16_t x, int16_t y) {
  if (y < 72) {  // the header goes back to the farm
    albumOpen = false;
    farmDirty = true;
  }
}
