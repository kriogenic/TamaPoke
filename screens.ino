// Creature card, settings, statistics, medals and keyboard.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- creature card (vertical swipe) ----------

// x where the card's bars start. It was fixed at 150, which was plenty
// for 3-character Latin labels but not for the wider Japanese ones:
// こうげき went into the bar. It's computed from the longest
// label so the four bars stay aligned in any language, with the
// original value as the floor (so nothing changes in the Latin languages).
// Needs text size 2 already set, because textW() needs it.
static int statBarX() {
  const StrId ids[] = { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT, S_VIN };
  int ancho = 0;
  for (StrId id : ids) {
    int w = textW(T(id), 2);
    if (w > ancho) ancho = w;
  }
  int x = 96 + ancho + 12;   // 12 px of air between label and bar
  return x < 150 ? 150 : x;
}

void drawCardStat(int y, const char *label, uint16_t val, uint16_t maxBar, uint16_t color) {
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(96, y);
  printT(label);
  char num[8];
  snprintf(num, sizeof(num), "%u", val);
  setCur(330, y);
  printT(num);
  int bx = statBarX();
  int bw = 310 - bx;   // the bar always ends at 310, leaving air up to the number
  int fw = (int)val * bw / maxBar;
  if (fw > bw) fw = bw;
  gfx->fillRoundRect(bx, y + 2, bw, 11, 3, UI_TRACK);
  if (fw > 2) gfx->fillRoundRect(bx, y + 2, fw, 11, 3, color);
}

// ---------- settings (swipe down) ----------
// The time is no longer set by hand: it corrects itself via NTP (at boot, every hour
// and in the midnight sync). Here it's only shown.

void openClock() { clockOpen = true; }

// settings: the time in big and four big buttons in 2 x 2
#define SET_BTN_W 156
#define SET_BTN_H 60
#define SET_BTN_X0 72    // columns: 72 and 238
#define SET_BTN_X1 238
#define SET_BTN_Y0 190   // rows: 190 and 262
#define SET_BTN_Y1 262
#define STATS_BTN_Y 334
#define STATS_BTN_H 48
// the bottom row is two text buttons (72 and 276) with brightness in the middle,
// narrower because it only carries its icon
#define STATS_BTN_W 118
#define STATS_BTN_X1 276
#define BRI_BTN_X 198
#define BRI_BTN_W 70
// temperature unit: a small pill between the clock and the buttons
#define TEMP_PILL_X 148  // two pills under the time: degrees (C/F) and clock (24 h / 12 h)
#define H12_PILL_X 238
#define TEMP_PILL_W 80
#define TEMP_PILL_Y 155
#define TEMP_PILL_H 28
static const char *const LANG_CODES[LANG_COUNT] = { "EN", "ZH", "ES", "FR", "DE", "IT", "PT", "JA", "KO" };

// Brightness button: a sun and three bars, the current level's ones lit.
// No text on purpose: it fits in little space and is understood in both languages.
static void drawBrightnessBtn() {
  gfx->fillRoundRect(BRI_BTN_X, STATS_BTN_Y, BRI_BTN_W, STATS_BTN_H, 14, UI_WHITE);
  gfx->drawRoundRect(BRI_BTN_X, STATS_BTN_Y, BRI_BTN_W, STATS_BTN_H, 14, UI_INK);
  int sx = BRI_BTN_X + 20, sy = STATS_BTN_Y + STATS_BTN_H / 2;
  gfx->fillCircle(sx, sy, 5, UI_INK);
  static const int8_t RAY[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 },
                                    { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };
  for (int i = 0; i < 8; i++) {
    int k = i < 4 ? 8 : 6, e = i < 4 ? 11 : 9;  // the diagonals a bit shorter
    gfx->drawLine(sx + RAY[i][0] * k, sy + RAY[i][1] * k, sx + RAY[i][0] * e, sy + RAY[i][1] * e, UI_INK);
  }
  for (int i = 0; i < BRIGHT_LEVELS; i++) {  // high: three bars; medium: two; low: one
    int bh = 9 + i * 5, x = BRI_BTN_X + 34 + i * 11, y = sy + 11 - bh;
    if (i < BRIGHT_LEVELS - userDim) gfx->fillRect(x, y, 8, bh, UI_BAR_OK);
    gfx->drawRect(x, y, 8, bh, UI_INK);
  }
}

// a settings button; ts: the size for the whole page (the same in all); sub: 2nd line
static void setButton(int x, int y, const char *l, bool on, bool apagado, int ts, const char *sub = nullptr) {
  gfx->fillRoundRect(x, y, SET_BTN_W, SET_BTN_H, 14, apagado ? UI_TRACK : on ? UI_BAR_OK : UI_WHITE);
  gfx->drawRoundRect(x, y, SET_BTN_W, SET_BTN_H, 14, UI_INK);
  gfx->setTextColor(on ? UI_BG_DAY : apagado ? UI_HINT : UI_INK);
  setSize(ts);
  int alto = 7 * ts + (sub ? 18 : 0), y0 = y + (SET_BTN_H - alto) / 2;
  setCur(x + (SET_BTN_W - textW(l, ts)) / 2, y0);
  printT(l);
  if (sub) {
    gfx->setTextColor(on ? UI_BG_DAY : apagado ? UI_HINT : UI_INK);
    setSize(2);
    setCur(x + (SET_BTN_W - textW(sub, 2)) / 2, y0 + 7 * ts + 4);
    printT(sub);
  }
}

bool backupDateText(char *out, size_t n) {
  uint32_t bk;
  if (!backupInfo(bk)) return false;
  time_t bt = bk;
  struct tm btm;
  gmtime_r(&bt, &btm);
  unsigned f1 = btm.tm_mon + 1, f2 = btm.tm_mday;
  if (langDayFirst()) { f1 = btm.tm_mday; f2 = btm.tm_mon + 1; }
  snprintf(out, n, "%u/%u", f1, f2);
  return true;
}

void renderClock() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_SET_TIME), 3), 40);
  printT(T(S_SET_TIME));

  // the current time, in big (corrects itself over Wi-Fi)
  uint32_t ahora = shownClock(pet.lastSeenEpoch ? pet.lastSeenEpoch : rtcEpoch());
  char t[8];
  const char *ap = clockHHMM(ahora, clock12, t, sizeof(t));
  // with AM/PM after it, smaller if it doesn't fit (12:59 PM) at the top of the circle
  int cs = 10, aw = *ap ? 8 + textW(ap, 3) : 0;
  if (textW(t, cs) + aw > 320) cs = 9;
  int cx0 = CX - (textW(t, cs) + aw) / 2;
  setSize(cs);
  setCur(cx0, 78);  // raised a bit: the temperature and clock pills go below
  printT(t);
  if (*ap) {
    setSize(3);
    setCur(cx0 + textW(t, cs) + 8, 78 + 7 * cs - 21);  // at the bottom, level with the foot of the digits
    printT(ap);
  }

  // temperature unit: "°C >" or "°F >", cycles on tap
  gfx->fillRoundRect(TEMP_PILL_X, TEMP_PILL_Y, TEMP_PILL_W, TEMP_PILL_H, 10, UI_WHITE);
  gfx->drawRoundRect(TEMP_PILL_X, TEMP_PILL_Y, TEMP_PILL_W, TEMP_PILL_H, 10, UI_INK);
  {
    const char *u = tempF ? "F >" : "C >";
    setSize(2);
    int x0 = TEMP_PILL_X + (TEMP_PILL_W - textW(u, 2) - 8) / 2, y0 = TEMP_PILL_Y + (TEMP_PILL_H - 14) / 2;
    gfx->drawCircle(x0 + 2, y0 + 2, 2, UI_INK);  // the degree, as in the header
    gfx->setTextColor(UI_INK);
    setCur(x0 + 8, y0);
    printT(u);
  }
  // clock: "24H >" or "12H >", cycles on tap
  gfx->fillRoundRect(H12_PILL_X, TEMP_PILL_Y, TEMP_PILL_W, TEMP_PILL_H, 10, UI_WHITE);
  gfx->drawRoundRect(H12_PILL_X, TEMP_PILL_Y, TEMP_PILL_W, TEMP_PILL_H, 10, UI_INK);
  {
    const char *u = clock12 ? "12H >" : "24H >";
    setSize(2);
    gfx->setTextColor(UI_INK);
    setCur(H12_PILL_X + (TEMP_PILL_W - textW(u, 2)) / 2, TEMP_PILL_Y + (TEMP_PILL_H - 14) / 2);
    printT(u);
  }

  // sound, wi-fi (green if there's already a network), language, the backup (its date below)
  char lp[10];
  snprintf(lp, sizeof(lp), "%s >", LANG_CODES[gLang]);
  char fecha[12];
  bool hayCopia = backupDateText(fecha, sizeof(fecha));
  const char *snd = audioEnabled() ? T(S_SND_ON) : T(S_SND_OFF);
  const StrId bl[2] = { S_STATS, S_SYNC_NOW };
  // a single size for all the buttons: 3 if they all fit, otherwise 2
  const char *grandes[4] = { snd, T(S_WIFI_SETUP), lp, T(S_BACKUP) };
  int ts = 3;
  for (const char *l : grandes)
    if (textW(l, 3) > SET_BTN_W - 16) ts = 2;
  for (StrId id : bl)
    if (textW(T(id), 3) > STATS_BTN_W - 14) ts = 2;
  static const StrId VOL_TXT[VOL_LEVELS] = { S_VOL_HIGH, S_VOL_MED, S_VOL_LOW };  // below, the volume
  setButton(SET_BTN_X0, SET_BTN_Y0, snd, audioEnabled(), false, ts,
            audioEnabled() ? T(VOL_TXT[audioVolume() % VOL_LEVELS]) : nullptr);
  setButton(SET_BTN_X1, SET_BTN_Y0, T(S_WIFI_SETUP), wifiHasCreds(), false, ts);
  setButton(SET_BTN_X0, SET_BTN_Y1, lp, false, false, ts);
  setButton(SET_BTN_X1, SET_BTN_Y1, T(S_BACKUP), false, !sdReady, ts, hayCopia ? fecha : nullptr);

  // below: statistics, brightness and sync chess now (grey without wi-fi or without a chess.com account)
  const int16_t bx[2] = { SET_BTN_X0, STATS_BTN_X1 };
  bool puedeSync = wifiHasCreds() && chessHasAccount();
  for (int i = 0; i < 2; i++) {
    gfx->fillRoundRect(bx[i], STATS_BTN_Y, STATS_BTN_W, STATS_BTN_H, 14, UI_WHITE);
    gfx->drawRoundRect(bx[i], STATS_BTN_Y, STATS_BTN_W, STATS_BTN_H, 14, UI_INK);
    gfx->setTextColor(i == 1 && !puedeSync ? UI_HINT : UI_INK);
    const char *l = T(bl[i]);
    setSize(ts);
    setCur(bx[i] + (STATS_BTN_W - textW(l, ts)) / 2, STATS_BTN_Y + (STATS_BTN_H - 7 * ts) / 2);
    printT(l);
  }
  drawBrightnessBtn();

  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_CLOCK_CANCEL), 2), 396);
  printT(T(S_CLOCK_CANCEL));

  // firmware version (discreet, at the very bottom)
  char ver[48];  // "TamaPoke v2026.11.15 (5bf7d94)": with 20 the last digit was cut
  if (FW_BUILD[0]) snprintf(ver, sizeof(ver), "TamaPoke v%s (%s)", FW_VERSION, FW_BUILD);
  else snprintf(ver, sizeof(ver), "TamaPoke v%s", FW_VERSION);
  setSize(1);
  setCur(centerX(ver, 1), 422);
  printT(ver);

  drawToast();  // "copia guardada" (o que fallo)
  drawBackupDialog(backupAsk, hayCopia ? fecha : nullptr);
  gfx->flush();
}

void drawBackupDialog(uint8_t ask, const char *fecha) {
  if (ask) {  // la copia: que hacer con ella y, despues, ¿seguro?
    gfx->fillRoundRect(64, 168, 338, 152, 16, UI_WHITE);
    gfx->drawRoundRect(64, 168, 338, 152, 16, UI_INK);
    char tit[48];
    if (ask != BK_MENU) snprintf(tit, sizeof(tit), "%s", T(ask == BK_ASK_SAVE ? S_BK_SAVE_Q : S_RESTORE_Q));
    else if (fecha) snprintf(tit, sizeof(tit), "%s %s", T(S_BACKUP), fecha);
    else snprintf(tit, sizeof(tit), "%s", T(S_NO_BACKUP));
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(centerX(tit, 2), 200);
    printT(tit);
    int ty = BK_BTN_Y + (BK_BTN_H - 14) / 2;
    if (ask == BK_MENU) {  // guardar ya / restaurar (gris si aun no hay copia)
      const char *l[2] = { T(S_BK_SAVE), T(S_RESTORE) };
      const int16_t bx[2] = { BK_MENU_X0, BK_MENU_X1 };
      for (int i = 0; i < 2; i++) {
        bool gris = i == 1 && !fecha;
        gfx->fillRoundRect(bx[i], BK_BTN_Y, BK_MENU_W, BK_BTN_H, 12, gris ? UI_TRACK : UI_WHITE);
        gfx->drawRoundRect(bx[i], BK_BTN_Y, BK_MENU_W, BK_BTN_H, 12, UI_INK);
        gfx->setTextColor(gris ? UI_HINT : UI_INK);
        setCur(bx[i] + (BK_MENU_W - textW(l[i], 2)) / 2, ty);
        printT(l[i]);
      }
    } else {
      gfx->fillRoundRect(BK_YES_X, BK_BTN_Y, BK_YN_W, BK_BTN_H, 12, UI_BAR_OK);
      gfx->setTextColor(UI_WHITE);
      setCur(BK_YES_X + (BK_YN_W - textW(T(S_YES), 2)) / 2, ty - 1);
      printT(T(S_YES));
      gfx->fillRoundRect(BK_NO_X, BK_BTN_Y, BK_YN_W, BK_BTN_H, 12, UI_BAR_BAD);
      setCur(BK_NO_X + (BK_YN_W - textW(T(S_NO), 2)) / 2, ty - 1);
      printT(T(S_NO));
    }
  }
}

// all-time statistics (from settings)
static void statRow(int y, StrId label, const char *val) {
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(78, y);
  printT(T(label));
  gfx->setTextColor(0x4C98);
  setCur(388 - textW(val, 2), y);
  printT(val);
}

void renderStats() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_STATS), 3), 40);
  printT(T(S_STATS));
  unsigned shiny = 0;
  for (int d = 1; d <= PET_DEX_MAX; d++)
    if (pet.isShinyRegistered(d)) shiny++;
  char v[24];
  int y = 76, dy = 24;  // 14 rows: closer together, so they fit in the circle
  snprintf(v, sizeof(v), "%u", pet.raisedCount);
  statRow(y, S_ST_RAISED, v);
  snprintf(v, sizeof(v), "%u/%d", pet.registeredCount(), PET_DEX_MAX);
  statRow(y += dy, S_ST_DEX, v);
  snprintf(v, sizeof(v), "%u", shiny);
  statRow(y += dy, S_ST_SHINY, v);
  snprintf(v, sizeof(v), "%u/%d", pet.unlockedRegions(), REGION_COUNT);
  statRow(y += dy, S_ST_UNLOCKED, v);
  snprintf(v, sizeof(v), "%d/%d", __builtin_popcount(pet.regionDone), REGION_COUNT);
  statRow(y += dy, S_ST_DONE, v);
  snprintf(v, sizeof(v), "%u", pet.bestStreak);
  statRow(y += dy, S_ST_STREAK, v);
  snprintf(v, sizeof(v), "%u", pet.totalMedals);
  statRow(y += dy, S_ST_MEDALS, v);
  snprintf(v, sizeof(v), "%u", pet.totalBadges());
  statRow(y += dy, S_ST_BADGES, v);
  snprintf(v, sizeof(v), "%u", pet.leagueTitles());
  statRow(y += dy, S_ST_CHAMP, v);
  snprintf(v, sizeof(v), "%lu", (unsigned long)pet.funFinds);
  statRow(y += dy, S_ST_FUN, v);
  snprintf(v, sizeof(v), "%lu", (unsigned long)pet.stepsTotal);
  statRow(y += dy, S_ST_STEPS, v);
  snprintf(v, sizeof(v), "%lu", (unsigned long)pet.chessPtsTotal);
  statRow(y += dy, S_ST_CHESS, v);
  if (farmReady()) snprintf(v, sizeof(v), "%d", farmCount());
  else snprintf(v, sizeof(v), "-");
  statRow(y += dy, S_ST_FARM, v);
  snprintf(v, sizeof(v), "%u", phoneStepsCode());  // for the phone Shortcut that sends the steps
  statRow(y += dy, S_ST_PHONE, v);
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_BACK), 2), 424);
  printT(T(S_BACK));
  gfx->flush();
}

void restoreBackupNow() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_RESTORING), 2), CY - 8);
  printT(T(S_RESTORING));
  gfx->flush();

  PetRec b;
  bool hay = backupPetRec(b, pet.lastSeenEpoch);
  bool guardar = pet.keepOnRestore(hay ? b.speciesId : -1, hay ? b.bornEpoch : 0);
  if (guardar) {
    PetRec r;
    pet.exportRec(r);
    r.farDeclinedAge = r.ageMinutes + 1440;
    if (!farmPut(pet, r)) { toast(T(S_BK_FAIL)); return; }
  }
  // que la tarea de red no escriba en la NVS antes del reinicio
  bool radio = !linkActive();
  if (radio) netRadioTake();
  if (backupRestore()) {
    uint32_t bk;
    // una placa nueva sin hora no debe quedar por detras de la copia
    if (backupInfo(bk) && rtcEpoch() < bk) rtcSetEpoch(bk);
    delay(500);
    ESP.restart();  // sin guardar nada mas: la mascota en RAM es la de antes
    return;
  }
  if (radio) netRadioGive();
  if (guardar) {
    PetRec tmp;
    farmTake(pet, pet.speciesId, tmp);
  }
  // si la copia o la NVS fallo, la partida de la RAM vuelve a la NVS
  pet.markDirty();
  pet.flushSave();
  toast(T(S_NO_BACKUP));
}

// New game, confirmed on the setup page: the farm, the album, the friends (with their photos and mail) and the
// save go; backup.bin, secrets.csv, Wi-Fi and the device settings stay. The save goes last: if anything
// before it fails, the game is still there.
// After true the board must restart without saving: the pet in RAM is the old one
bool resetGameNow() {
  if (!farmWipe(pet) || !memoirWipe() || !photoWipe()) {
    Serial.println("reset: could not clear the SD card, save kept");
    return false;
  }
  if (!linkForgetAll() || !mailWipe()) {
    Serial.println("reset: could not clear the friends, save kept");
    return false;
  }
  gst = GuestState();  // the stays were in the mail's namespace
  if (!pet.eraseSave()) {
    Serial.println("reset: could not erase the save");
    pet.markDirty();  // whatever was lost is written again from RAM
    pet.flushSave();
    return false;
  }
  Serial.println("reset: new game");
  return true;
}

void clockTap(int16_t x, int16_t y) {
  if (backupAsk) {  // any tap outside the buttons closes it
    uint8_t ask = backupAsk;
    backupAsk = BK_NONE;
    if (y < BK_BTN_Y || y > BK_BTN_Y + BK_BTN_H) return;
    if (ask == BK_MENU) {  // save now or restore: both ask first
      uint32_t bk;
      if (x >= BK_MENU_X0 && x <= BK_MENU_X0 + BK_MENU_W) backupAsk = BK_ASK_SAVE;
      else if (x >= BK_MENU_X1 && x <= BK_MENU_X1 + BK_MENU_W && backupInfo(bk)) backupAsk = BK_ASK_RESTORE;
      if (backupAsk) tapGuard(600);  // la pregunta sale bajo el dedo: un doble toque restauraba sin verla
    } else if (x < BK_YES_X || x > BK_YES_X + BK_YN_W) {
      return;  // NO
    } else if (ask == BK_ASK_SAVE) {  // YES: the new backup replaces whatever was there
      pet.flushSave();
      toast(T(backupSave(pet.lastSeenEpoch) ? S_BK_SAVED : S_BK_FAIL));
    } else {  // SI: se restaura y se reinicia
      restoreBackupNow();
    }
    return;
  }
  if (statsOpen) {  // in statistics, any tap goes back
    statsOpen = false;
    return;
  }
  if (x >= TEMP_PILL_X && x < TEMP_PILL_X + TEMP_PILL_W && y >= TEMP_PILL_Y - 4 &&
      y < TEMP_PILL_Y + TEMP_PILL_H + 4) {  // degrees C <-> F (internally everything stays in C)
    tempF = !tempF;
    Preferences p;
    p.begin("tamapoke", false);
    p.putBool("tempf", tempF);
    p.end();
    sfxPlay(SFX_TAP);
    return;
  }
  if (x >= H12_PILL_X && x < H12_PILL_X + TEMP_PILL_W && y >= TEMP_PILL_Y - 4 &&
      y < TEMP_PILL_Y + TEMP_PILL_H + 4) {  // 24 h <-> 12 h clock (issue #15)
    clock12 = !clock12;
    Preferences p;
    p.begin("tamapoke", false);
    p.putBool("h12", clock12);
    p.end();
    sfxPlay(SFX_TAP);
    return;
  }
  bool col0 = x >= SET_BTN_X0 && x < SET_BTN_X0 + SET_BTN_W, col1 = x >= SET_BTN_X1 && x < SET_BTN_X1 + SET_BTN_W;
  if (y >= STATS_BTN_Y && y < STATS_BTN_Y + STATS_BTN_H) {  // this row has its own columns
    if (x >= SET_BTN_X0 && x < SET_BTN_X0 + STATS_BTN_W) {
      statsOpen = true;
    } else if (x >= BRI_BTN_X && x < BRI_BTN_X + BRI_BTN_W) {  // cycles brightness: high, medium, low
      userDim = (userDim + 1) % BRIGHT_LEVELS;
      Preferences p;
      p.begin("tamapoke", false);
      p.putUChar("bri", userDim);
      p.end();
      sfxPlay(SFX_TAP);
    } else if (x >= STATS_BTN_X1 && x < STATS_BTN_X1 + STATS_BTN_W && wifiHasCreds()) {
      clockOpen = false;  // sync now: the summary appears on the main screen
      if (chessHasAccount()) syncRequested = true;
      else toast(T(S_NEED_CHESS));  // no account: say where it's set
    }
    return;
  }
  bool row0 = y >= SET_BTN_Y0 && y < SET_BTN_Y0 + SET_BTN_H, row1 = y >= SET_BTN_Y1 && y < SET_BTN_Y1 + SET_BTN_H;
  if (row0 && col0) {  // sound
    uint8_t n = volCycle(audioEnabled() ? audioVolume() : VOL_LEVELS);  // high, medium, low, off
    if (n < VOL_LEVELS) audioSetVolume(n);
    if (audioEnabled() != (n < VOL_LEVELS)) audioSetEnabled(n < VOL_LEVELS);
    if (audioEnabled()) sfxPlay(SFX_TAP);  // the new level is heard
  } else if (row0 && col1) {  // set up wi-fi
    clockOpen = false;
    if (linkActive()) linkStop();  // the radio can't be on both things
    wifiPortalStart(pet.easyRegions, resetGameNow);
  } else if (row1 && col0) {  // cycles language
    setLang((Lang)((gLang + 1) % LANG_COUNT));
    applyLangFont();  // the font changes with the language
    sfxPlay(SFX_TAP);
  } else if (row1 && col1) {  // la copia de seguridad: guardar una ya o restaurarla
    if (sdReady) {
      backupAsk = BK_MENU;
      tapGuard(600);
    }
  }
}

// temporary banner: new medal or streak milestone
void drawCelebration() {
  const char *l1 = nullptr, *l2 = nullptr;
  // 32 and not 20: "%u にちれんぞく！" already goes past 20 with a single digit, and snprintf
  // cut in the middle of a 3-byte character.
  char buf[48];  // 48: in Japanese each kana is 3 bytes
  char reg[40];
  char wk[64];
  static uint32_t weekUntil = 0;
  if (timeLeft(unlockUntil) && unlockShow < REGION_COUNT) {  // new region
    l1 = T(S_REGION_UNLOCK);
    l2 = T((StrId)(S_REGION_1 + unlockShow));
  } else if (timeLeft(hockeyUntil)) {  // hockey practice or home reward (phone Shortcut)
    l1 = T(phoneBanner);
    l2 = hockeyMsg;
  } else if (timeLeft(harvestUntil)) {  // farm harvest
    l1 = T(S_HARVEST);
    l2 = harvestMsg;
  } else if (pet.showRegionDone() && pet.regionJustDone >= 1 && pet.regionJustDone <= REGION_COUNT) {
    snprintf(reg, sizeof(reg), T(S_REGION_DONE_FMT), T((StrId)(S_REGION_1 + pet.regionJustDone - 1)));
    snprintf(buf, sizeof(buf), T(S_REGION_REWARD_FMT), REGION_REWARD_PTS);
    l1 = reg;
    l2 = buf;
  } else if (pet.showMedal()) {
    for (int i = 0; i < MED_COUNT; i++)
      if (pet.newMedal & medalBit(i)) { l2 = medalName(i); break; }
    l1 = T(S_MEDAL_BANNER);
  } else if (pet.showMilestone()) {
    snprintf(buf, sizeof(buf), T(S_STREAK_DAYS_FMT), pet.streak);
    l1 = T(S_GREAT);
    l2 = buf;
  } else if (timeLeft(weekUntil) || pet.ptReport) {  // last week's summary (points book)
    if (pet.ptReport) {
      weekUntil = millis() + 9000;
      pet.ptReport = false;
      pet.markDirty();
    }
    const PtsWeek &w = pet.ptLast;
    snprintf(wk, sizeof(wk), T(S_WEEK_SUM_FMT), w.cat[PT_CHESS], w.cat[PT_SHOP] + w.cat[PT_FUN]);
    l1 = T(S_WEEK_BANNER);
    l2 = wk;
  }
  if (!l1) return;
  gfx->fillRoundRect(73, 150, 320, 96, 16, UI_BAR_WARN);
  gfx->drawRoundRect(73, 150, 320, 96, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(l1, 3), 176);
  printT(l1);
  setSize(2);
  setCur(centerX(l2, 2), 212);
  printT(l2);
}

// medals on the card: badge with label, colour if earned
void drawMedalBadge(int x, int y, int i) {
  bool got = pet.hasMedal(medalBit(i));
  gfx->fillRoundRect(x, y, 100, 24, 6, got ? UI_BAR_OK : UI_TRACK);
  if (!got) gfx->drawRoundRect(x, y, 100, 24, 6, UI_TRACK);
  gfx->setTextColor(got ? UI_BG_DAY : 0x9492);
  setSize(2);
  setCur(x + (100 - textW(medalLabel(i), 2)) / 2, y + 5);
  printT(medalLabel(i));
}

// page 0: profile (big portrait, identity, streak, bond, age)
void renderCardProfile() {
  const DexEntry &d = DEX_TBL[pet.speciesId];
  char head[48], nb[40];
  snprintf(head, sizeof(head), T(S_NAME_FMT), pet.shiny ? "*" : "", petName(nb, sizeof(nb)), pet.level());
  gfx->setTextColor(d.accent);
  // auto-shrink: at size 3 long names don't fit in the narrow strip at
  // the top of the round screen, so they were cut off at the edge. The width is
  // MEASURED with textW(): strlen() counts bytes, and in a UTF-8 row there isn't one byte
  // per character nor do they all measure the same. With the classic font textW() returns
  // strlen()*6*size, i.e. exactly the previous count: it doesn't move a pixel in
  // the six Latin languages (11 characters at size 3 are those 198 px).
  setSize(3);
  int hts = (textW(head, 3) <= 198) ? 3 : 2;
  setSize(hts);
  setCur(centerX(head, hts), hts == 3 ? 34 : 40);
  printT(head);
  if (pet.nick[0]) {  // real species under the nickname
    const char *sp = dexName(pet.speciesId);
    char par[32];
    snprintf(par, sizeof(par), "(%s)", sp);
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(par, 2), 64);   // measured, not counted in bytes
    printT(par);
  }

  // big animated portrait
  if (pmd.loaded) drawPmdAct(PMD_IDLE, CX, 206, millis(), true, false, 4);

  // streak with flame
  int sx = 138, sy = 224;
  gfx->fillTriangle(sx + 8, sy, sx + 1, sy + 18, sx + 15, sy + 18, UI_BAR_BAD);
  gfx->fillTriangle(sx + 8, sy + 7, sx + 4, sy + 18, sx + 12, sy + 18, UI_BAR_WARN);
  char rl[40];  // in Japanese it loses digits with 30 from 100 days on
  snprintf(rl, sizeof(rl), T(S_STREAK_FMT), pet.streak, pet.bestStreak);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(sx + 24, sy + 2);
  printT(rl);

  drawCardStat(258, T(S_VIN), pet.bond, 100, C565(0xd4, 0x52, 0x7e));

  char info[48];
  snprintf(info, sizeof(info), T(S_INFO_FMT), (unsigned long)(pet.ageMinutes / 1440));
  char lin[96];  // personality and age
  snprintf(lin, sizeof(lin), "%s   %s", T((StrId)(S_NAT_EASY + (pet.nature < NAT_COUNT ? pet.nature : 0))), info);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(lin, 2), 296);
  printT(lin);

  gfx->setTextColor(UI_HINT);
  setCur(centerX(T(S_RENAME_HINT), 2), 332);
  printT(T(S_RENAME_HINT));
}

// page 1: battle (4 bars; trained with the shop potions)
// an ability: 0-100 bar and, below, what it does right now
static void drawAbility(int y, const char *label, uint8_t val, uint16_t color, StrId fx, uint8_t pct) {
  drawCardStat(y, label, val, 100, color);
  char l[48];
  snprintf(l, sizeof(l), T(fx), pct);
  gfx->setTextColor(pct ? UI_INK : UI_HINT);
  setSize(2);
  setCur(statBarX(), y + 20);
  printT(l);
}

void renderCardStats() {
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_BATTLE), 3), 48);
  printT(T(S_BATTLE));

  // stamina (strength potion), vitality (speed potion), endurance
  // (by caring for it well): each with its effect
  drawAbility(100, T(S_STAT_ATK), pet.trAtk, UI_BAR_BAD, S_FX_STA_FMT, pet.staminaPct());
  drawAbility(148, T(S_STAT_SPE), pet.trSpe, UI_BAR_WARN, S_FX_VIT_FMT, pet.vitalityPct());
  drawAbility(196, T(S_STAT_DEF), pet.trDef, 0x4C98, S_FX_RES_FMT, pet.resistPct());
  drawCardStat(248, T(S_STAT_WGT), pet.weight, 100, 0xB3C8);

  char pasos[40];
  snprintf(pasos, sizeof(pasos), T(S_STEPS_FMT), (unsigned long)pet.stepsToday);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(pasos, 2), 300);
  printT(pasos);
}

// pages 2 and 3: medals with a descriptive label, MED_PER_PAGE on each
#define MED_PER_PAGE 8
void renderCardMedals(int first) {
  int got = 0;
  for (int i = 0; i < MED_COUNT; i++)
    if (pet.hasMedal(medalBit(i))) got++;
  char head[24];
  snprintf(head, sizeof(head), T(S_MEDALS_FMT), got, MED_COUNT);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(head, 3), 48);
  printT(head);

  for (int i = first; i < MED_COUNT && i < first + MED_PER_PAGE; i++) {
    int k = i - first;
    int x = CX - 201 + (k % 2) * 206, y = 120 + (k / 2) * 54;  // at y=120 the circle already leaves 402 px
    bool g = pet.hasMedal(medalBit(i));
    gfx->fillRoundRect(x, y, 196, 44, 10, g ? UI_BAR_OK : UI_TRACK);
    if (g) {  // earned mark
      gfx->fillCircle(x + 22, y + 22, 11, UI_BG_DAY);
      gfx->setTextColor(UI_BAR_OK);
      setSize(2);
      setCur(x + 16, y + 13);
      printT("v");
    }
    gfx->setTextColor(g ? UI_BG_DAY : 0x8410);
    setSize(2);
    setCur(x + 44, y + 14);
    printT(medalDesc(i));
  }
}

// page 3: progress (level, evolution, care mistakes) — brings to light mechanics
// that used to be invisible (how much is left to level up/evolve and why)
void renderCardProgress() {
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_PROGRESS), 3), 44);
  printT(T(S_PROGRESS));

  // big level
  char lv[10];
  snprintf(lv, sizeof(lv), T(S_LVL_FMT), pet.level());
  setSize(5);
  setCur(centerX(lv, 5), 86);
  printT(lv);

  // progress bar to the next level (each level lasts differently: see levelOf)
  uint32_t into = 0, span = 0;
  pet.levelSpan(into, span);
  int bx = 93, bw = 280, by = 158, bh = 22;
  gfx->fillRoundRect(bx, by, bw, bh, 6, UI_TRACK);
  int fw = span ? (int)((uint64_t)(bw - 4) * into / span) : bw - 4;  // no next (level 100): full
  if (fw > 0) gfx->fillRoundRect(bx + 2, by + 2, fw, bh - 4, 5, UI_BAR_OK);
  char nx[40] = "";
  uint32_t left = span - into;
  if (span && left >= 60)
    snprintf(nx, sizeof(nx), T(S_NEXT_LVL_H_FMT), (unsigned)(left / 60), (unsigned)(left % 60), pet.level() + 1);
  else if (span)
    snprintf(nx, sizeof(nx), T(S_NEXT_LVL_FMT), (unsigned)left, pet.level() + 1);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(nx, 2), by + 32);
  printT(nx);

  // evolution state
  gfx->setTextColor(UI_HINT);
  setCur(centerX(T(S_EVO_LABEL), 2), 230);
  printT(T(S_EVO_LABEL));
  char evoBuf[48];  // 48: in Japanese each kana is 3 bytes
  const char *evo = "";
  uint16_t evoCol = UI_INK;
  uint8_t eb = pet.evoBlock();
  if (eb == EVO_FINAL) {
    evo = T(S_FINAL_FORM);
  } else if (eb == EVO_WAIT) {
    uint32_t falta = pet.evoAgeNeeded() - pet.ageMinutes;  // 3 days the 1st, 5 the 2nd (+ care mistakes)
    unsigned dias = falta / 1440, horas = (falta % 1440 + 59) / 60;
    if (horas == 24) { dias++; horas = 0; }
    snprintf(evoBuf, sizeof(evoBuf), T(S_EVO_IN_FMT), dias, horas);
    evo = evoBuf;
  } else if (eb == EVO_NEEDS) {
    evo = T(S_EVO_BLOCKED); evoCol = UI_BAR_BAD;
  } else if (eb == EVO_FARM) {
    evo = T(S_EVO_FARM); evoCol = UI_BAR_BAD;
  } else if (eb == EVO_ASLEEP) {
    evo = T(S_EVO_ASLEEP); evoCol = UI_HINT;
  } else if (eb == EVO_OK) {
    evo = T(S_EVO_READY); evoCol = UI_BAR_OK;
  }
  gfx->setTextColor(evoCol);
  setCur(centerX(evo, 2), 256);
  printT(evo);

  // care mistakes (delay evolution)
  char ms[24];
  snprintf(ms, sizeof(ms), T(S_MISTAKES_FMT), pet.careMistakes);
  gfx->setTextColor(pet.careMistakes > 0 ? UI_BAR_BAD : UI_INK);
  setCur(centerX(ms, 2), 278);
  printT(ms);

  // boton de evolucionar: rojo si puede (abre la pregunta de la principal), gris si no
  bool puede = eb == EVO_OK && !guestCompanionAbroad();  // de visita en casa de un amigo: espera a volver
  gfx->fillRoundRect(CEVO_BTN_X, CEVO_BTN_Y, CEVO_BTN_W, CEVO_BTN_H, 14, puede ? UI_BAR_BAD : UI_TRACK);
  gfx->setTextColor(puede ? UI_WHITE : UI_HINT);
  setCur(centerX(T(S_EVO_TAP), 2), CEVO_BTN_Y + 14);
  printT(T(S_EVO_TAP));
}

void renderCard() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  if (cardPage == 0) renderCardProfile();
  else if (cardPage == 1) renderCardStats();
  else if (cardPage == 2) renderCardMedals(0);
  else if (cardPage == 3) renderCardMedals(MED_PER_PAGE);
  else renderCardProgress();

  // page indicator + help
  int dot0 = CX - (CARD_PAGES - 1) * 13;
  for (int i = 0; i < CARD_PAGES; i++) {
    if (i == cardPage) gfx->fillCircle(dot0 + i * 26, 374, 5, UI_INK);
    else gfx->drawCircle(dot0 + i * 26, 374, 4, UI_INK);
  }
  gfx->setTextColor(UI_HINT);
  setSize(2);
  setCur(centerX(T(S_BACK), 2), 398);
  printT(T(S_BACK));
  gfx->flush();
}

// ---------- keyboard for renaming ----------

static const char KB_KEYS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ.-";  // 28 + DEL + OK = 30
#define KB_COLS 6
#define KB_X 40
#define KB_Y 150
#define KB_W 64
#define KB_H 52

void openKeyboard() {
  kbOpen = true;
  strncpy(nameBuf, pet.nick, sizeof(nameBuf) - 1);
  nameBuf[sizeof(nameBuf) - 1] = 0;
  nameLen = strlen(nameBuf);
}

void renderKeyboard() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_NAME), 2), 56);
  printT(T(S_NAME));
  // current buffer
  gfx->fillRoundRect(83, 84, 300, 40, 8, UI_WHITE);
  gfx->drawRoundRect(83, 84, 300, 40, 8, UI_INK);
  setSize(3);
  setCur(95, 94);
  printT(nameLen ? nameBuf : "_");

  for (int i = 0; i < 30; i++) {
    int x = KB_X + (i % KB_COLS) * KB_W, y = KB_Y + (i / KB_COLS) * KB_H;
    bool special = (i >= 28);
    gfx->fillRoundRect(x, y, KB_W - 6, KB_H - 6, 6, special ? UI_BAR_WARN : UI_WHITE);
    gfx->drawRoundRect(x, y, KB_W - 6, KB_H - 6, 6, UI_INK);
    gfx->setTextColor(UI_INK);
    setSize(2);
    if (i < 28) {
      setCur(x + KB_W / 2 - 9, y + KB_H / 2 - 10);
      printT(KB_KEYS[i]);
    } else {
      const char *lab = (i == 28) ? "<-" : "OK";
      setCur(x + KB_W / 2 - 15, y + KB_H / 2 - 10);
      printT(lab);
    }
  }
  gfx->flush();
}

void keyboardTap(int16_t x, int16_t y) {
  // filter BEFORE dividing: with x/y smaller than KB_X/KB_Y the subtraction is negative
  // and integer division truncates towards zero (not towards -inf), so col/row
  // would come out 0 instead of negative and the filter below wouldn't catch it
  if (x < KB_X || y < KB_Y) return;
  int col = (x - KB_X) / KB_W, row = (y - KB_Y) / KB_H;
  if (col >= KB_COLS || row >= 5) return;
  int i = row * KB_COLS + col;
  if (i >= 30) return;
  if (i == 28) {  // delete
    if (nameLen) nameBuf[--nameLen] = 0;
  } else if (i == 29) {  // OK
    pet.rename(nameBuf);
    kbOpen = false;
  } else if (nameLen < sizeof(nameBuf) - 1) {
    nameBuf[nameLen++] = KB_KEYS[i];
    nameBuf[nameLen] = 0;
  }
}
