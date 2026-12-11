// render(): chooses the screen and draws it; header, ceremonies and buttons.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// Draws a frame and returns true if it flushed it to the panel.
bool render() {
  // plugged in and untouched: standby clock (before anything else: it isn't a "still" screen)
  if (!pet.awaitingStarter() && !wifiPortalActive() && standbyClock(powerCtx(millis()))) {
    screenKeyValid = false;
    // sus rejillas solo se repintan si estan sucias: al despertar seguia el reloj y el toque caia a ciegas
    farmDirty = shopDirty = galleryDirty = true;
    renderStandby();
    return true;
  }
  if (staticScreen()) {
    uint32_t k = screenKey();
    if (screenKeyValid && k == lastScreenKey) return false;
    lastScreenKey = k;
    screenKeyValid = true;
  } else {
    screenKeyValid = false;
  }
  if (pet.awaitingStarter()) {  // first game: choose starter (top priority)
    renderStarterSelect();
    return true;
  }
  if (wifiPortalActive()) {
    renderWifiPortal();
    return true;
  }
  if (shopOpen) {
    renderShop();
    return true;
  }
  if (farmOpen) {
    renderFarm();
    return true;
  }
  if (chOpen) {
    renderSports();
    return true;
  }
  if (gymsOpen) {
    renderGyms();
    return true;
  }
  if (funOpen) {
    renderFun();
    return true;
  }
  if (linkOpen) {
    renderLink();
    return true;
  }
  if (pgoOpen) {
    renderPgo();
    return true;
  }
  if (friendsOpen) {
    renderFriends();
    return true;
  }
  if (hubOpen) {
    renderHub();
    return true;
  }
  if (galleryOpen) {
    renderGallery();
    return true;
  }
  if (kbOpen) {
    renderKeyboard();
    return true;
  }
  if (clockOpen) {
    if (statsOpen) renderStats();
    else renderClock();
    return true;
  }
  if (cardOpen) {
    renderCard();
    return true;
  }
  if (guestSceneOn()) {
    renderGuestScene(millis());
    return true;
  }
  gWxView = weatherNow();
  if (gWxForce >= 0) {
    gWxView.valid = true;
    gWxView.kind = (uint8_t)gWxForce;
  }
  int mod = pet.lastSeenEpoch ? (int)((pet.lastSeenEpoch / 60) % 1440) : 13 * 60;
  gPhase = gPhaseForce >= 0 ? (uint8_t)gPhaseForce : dayPhase(mod, gWxView.sunriseMin, gWxView.sunsetMin);
  gNight = pet.sleeping || gPhase == PH_NIGHT;
  gHoliday = todayHoliday();
  // drawScene covers the full 466x466: no prior fillScreen(BLACK) so
  // an overlapping DMA flush never captures half black (anti-flicker)
  drawBackground();
  drawWeather(millis());
  drawSeason(millis());
  if (!pet.ceremony) drawHoliday(millis());

  if (pet.ceremony) {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    const char *msg = (pet.ceremony == CER_FAREWELL) ? T(S_FAREWELL)
                      : (pet.ceremony == CER_RUNAWAY) ? T(S_RUNAWAY)
                      : (pet.ceremony == CER_COLLECT) ? T(S_TO_FARM)
                                                      : T(S_GOODBYE);
    drawHeader(dexName(pet.speciesId), d.accent, msg);
    drawCeremony();
    gfx->flush();
    return true;
  }

  if (pet.vacant) {
    drawHeader(T(S_NO_PARTNER), inkColor(), T(S_PICK_EGG));
    drawVacant();
  } else if (pet.isEgg()) {
    drawHeader(T(S_EGG_HDR), inkColor(), eggMsg());
    int s = 5, x = CX - 16 * s, y = PET_CY - 16 * s;
    drawMap(SPR_EGG, SPRITE_H, x, y, s, false);
    if (pet.eggCracks() >= 1)
      for (auto &c : CRACK1) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggCracks() >= 2)
      for (auto &c : CRACK2) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggRarity() >= R_RARO) {
      const char *rar = (pet.eggRarity() == R_LEGENDARIO) ? T(S_EGG_LEGEND) : T(S_EGG_RARE);
      gfx->setTextColor(pet.eggRarity() == R_LEGENDARIO ? UI_BAR_WARN : 0x4C98);
      setSize(2);
      setCur(centerX(rar, 2), 316);
      printT(rar);
    }
    char reg[24];
    snprintf(reg, sizeof(reg), T(S_POKEDEX_FMT), pet.registeredCount());
    gfx->fillRect(0, 312, 466, 154, gNight ? UI_BG_NIGHT : UI_BG_DAY);
    gfx->setTextColor(inkColor());
    setSize(2);
    setCur(centerX(reg, 2), 348);
    printT(reg);
  } else {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    char name[48], nb[40];
    snprintf(name, sizeof(name), T(S_NAME_FMT), pet.shiny ? "*" : "", petName(nb, sizeof(nb)), pet.level());
    drawHeader(name, gNight ? UI_INK_NIGHT : d.accent, statusMsg());
    drawVisitor(millis());
    drawMailVisitor(millis());  // el mensajero de un amigo lejos
    drawGuestVisitor(millis());  // el que esta de visita (guest_scene.ino): detras del compañero y de los botones
    drawGrassPrize();  // detras del bicho, delante de los visitantes (su toque gana: mvCovered, guestVisitorTap)
    if (pet.questAway()) drawAwaySign();  // de expedicion (fun.ino)
    else drawPet();
    drawBath();
    drawPoops();
    drawGuestBubble();  // lo que dice el invitado: delante del compañero, detras de los botones
    // panel inferior: base limpia para barras y botones sobre el paisaje
    gfx->fillRect(0, 312, 466, 154, gNight ? UI_BG_NIGHT : UI_BG_DAY);
    drawBars();
    drawButtons();
    drawCelebration();
    if (pet.questAway() || guestCompanionAbroad()) {}      // de expedicion o de visita: nada que decidirle
    else if (pet.wantEvolveButton()) drawEvolveButton();   // CTA rojo: evolucionar
    else if (pet.canRunawayNow()) drawRunawayButton();     // CTA sombrio: escapada (abandono)
    else if (pet.wantFarewellButton()) drawFarewellButton();  // CTA dorado: despedida
  }

  if (pet.sleeping && !pet.questAway()) {
    gfx->setTextColor(UI_INK_NIGHT);
    setSize(3);
    setCur(320, 130);
    printT("Zz");
  }
  if (pet.sick && !pet.isEgg() && !pet.ceremony) drawMap(SPR_ICON_PILL, 16, 112, 118, 2, false);

  // long press in progress: ring that fills up to 3 s
  if (wasPressed && holdOnPet() && millis() - tStart > 500) {
    float f = (millis() - tStart - 500) / 2500.0f;
    int n = f >= 1.0f ? 24 : (int)(24 * f);
    for (int i = 0; i < n; i++) {
      float a = -PI / 2 + i * (2 * PI / 24);
      gfx->fillCircle(tX0 + (int)(36 * cosf(a)), tY0 + (int)(36 * sinf(a)), 4, inkColor());
    }
  }

  // food picker
  if (feedMenuUntil) {
    if (!timeLeft(feedMenuUntil)) {
      feedMenuUntil = 0;
    } else {
      gfx->fillRoundRect(FEED_X, FEED_Y, 3 * 66, FEED_H, 14, UI_WHITE);
      gfx->drawRoundRect(FEED_X, FEED_Y, 3 * 66, FEED_H, 14, inkColor());
      const char *const *items[3] = { SPR_ICON_FOOD, SPR_ICON_CANDY, SPR_ICON_PILL };
      for (int i = 0; i < 3; i++) drawMap(items[i], 16, FEED_X + 9 + i * 66, FEED_Y + 4, 3, false);
      gfx->setTextColor(UI_INK);
      setSize(2);
      // candy and medicine: how many are left in the bag (the berry is free)
      for (int i = 1; i < 3; i++) {
        char n[8];
        snprintf(n, sizeof(n), "x%u", pet.bag[i == 1 ? ITEM_CANDY : ITEM_MEDICINE]);
        setCur(FEED_X + 33 + i * 66 - textW(n, 2) / 2, FEED_Y + 52);
        printT(n);
      }
      // on top: fish and fruits from leisure, if any
      uint8_t ex[5];
      int ne = feedExtras(ex);
      if (ne) {
        int x0 = CX - ne * 33;
        gfx->fillRoundRect(x0, FEED_Y2, ne * 66, FEED_H, 14, UI_WHITE);
        gfx->drawRoundRect(x0, FEED_Y2, ne * 66, FEED_H, 14, inkColor());
        for (int i = 0; i < ne; i++) {
          drawItemIcon(ex[i], x0 + 9 + i * 66, FEED_Y2 + 2);
          char n[8];
          snprintf(n, sizeof(n), "x%u", pet.bag[ex[i]]);
          gfx->setTextColor(UI_INK);
          setSize(2);
          setCur(x0 + 33 + i * 66 - textW(n, 2) / 2, FEED_Y2 + 52);
          printT(n);
        }
      }
    }
  }

  // long-press dialog: COLLECT (farm) / RELEASE
  if (actionUntil) {
    if (!timeLeft(actionUntil)) {
      actionUntil = 0;
    } else {
      gfx->fillRoundRect(94, 168, 278, 152, 16, UI_WHITE);
      gfx->drawRoundRect(94, 168, 278, 152, 16, UI_INK);
      const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(centerX(nm, 2), 196);
      printT(nm);
      gfx->fillRoundRect(118, 252, 100, 52, 12, farmReady() ? UI_BAR_OK : UI_TRACK);
      gfx->setTextColor(farmReady() ? UI_WHITE : UI_HINT);
      setCur(118 + (100 - textW(T(S_COLLECT), 2)) / 2, 270);
      printT(T(S_COLLECT));
      gfx->setTextColor(UI_WHITE);
      gfx->fillRoundRect(248, 252, 100, 52, 12, UI_BAR_BAD);
      setCur(248 + (100 - textW(T(S_RELEASE), 2)) / 2, 270);
      printT(T(S_RELEASE));
    }
  }

  // "release?" dialog (confirmation after choosing RELEASE)
  if (confirmUntil) {
    if (!timeLeft(confirmUntil)) {
      confirmUntil = 0;
    } else {
      gfx->fillRoundRect(94, 168, 278, 152, 16, UI_WHITE);
      gfx->drawRoundRect(94, 168, 278, 152, 16, UI_INK);
      // 48 and not 28: the buffer was sized when every string was one byte
      // per character. With a UTF-8 row, "%s 놓아줄까요?" plus the name goes
      // past 28 and snprintf cuts in the middle of a 3-byte sequence, which the
      // font can no longer draw.
      char q[48];
      snprintf(q, sizeof(q), T(S_RELEASE_FMT), dexName(pet.speciesId));
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(centerX(q, 2), 196);
      printT(q);
      gfx->fillRoundRect(118, 252, 100, 52, 12, UI_BAR_OK);
      gfx->setTextColor(UI_WHITE);
      setCur(118 + (100 - textW(T(S_YES), 2)) / 2, 270);
      printT(T(S_YES));
      gfx->fillRoundRect(248, 252, 100, 52, 12, UI_BAR_BAD);
      setCur(248 + (100 - textW(T(S_NO), 2)) / 2, 270);
      printT(T(S_NO));
    }
  }

  // decision dialog (evolve/keep, say goodbye/stay together)
  if (choiceKind) {
    if (!timeLeft(choiceUntil)) choiceKind = 0;
    else drawChoiceDialog();
  }

  drawMailPanel();  // what the messenger brings, on top of everything
  if (reportPending) drawReport();
  drawToast();
  gfx->flush();
  return true;
}

// ---------- chess summary (what was earned in the last sync) ----------

void drawReport() {
  gfx->fillRoundRect(78, 120, 310, 150, 16, UI_WHITE);
  gfx->drawRoundRect(78, 120, 310, 150, 16, UI_INK);
  char l1[40], l2[24];
  snprintf(l1, sizeof(l1), T(S_REPORT_FMT), lastReport.games, lastReport.wins);
  snprintf(l2, sizeof(l2), T(S_REPORT_PTS_FMT), (long)lastReport.total());
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(l1, 2), 146);
  printT(l1);
  gfx->setTextColor(UI_BAR_WARN);
  setSize(3);
  setCur(centerX(l2, 3), 186);
  printT(l2);
  if (lastReport.bonusPts > 0) {
    gfx->setTextColor(UI_BAR_OK);
    setSize(2);
    setCur(centerX(T(S_REPORT_BEST), 2), 234);
    printT(T(S_REPORT_BEST));
  }
}

void drawBattery(int x, int y) {
  int pc = batPercent();
  if (pc < 0) return;  // no battery connected
  int w = 24, h = 11;
  bool charging = batCharging();
  uint16_t col = charging ? UI_BAR_OK
                 : (pc >= 40) ? inkColor()
                 : (pc >= 15) ? UI_BAR_WARN
                              : UI_BAR_BAD;
  gfx->drawRoundRect(x, y, w, h, 2, col);
  gfx->fillRect(x + w, y + 3, 3, 5, col);  // terminal
  if (charging) {
    // charging bolt (zigzag) instead of the level bar
    uint16_t bolt = C565(0xff, 0xd9, 0x4a);
    int bx = x + w / 2;
    gfx->fillTriangle(bx + 3, y + 1, bx - 4, y + 6, bx + 1, y + 6, bolt);
    gfx->fillTriangle(bx - 1, y + 5, bx + 4, y + 5, bx - 3, y + 10, bolt);
  } else {
    int fw = (w - 4) * pc / 100;
    if (fw > 0) gfx->fillRect(x + 2, y + 2, fw, h - 4, col);
  }
}

// real temperature at the top (x: where it starts)
void drawTemp(int x, int y) {
  Weather w = weatherNow();
  if (!w.valid) return;
  char t[8];
  snprintf(t, sizeof(t), "%d", tempF ? w.tempF : w.tempC);
  setSize(2);
  gfx->setTextColor(inkColor());
  setCur(x, y);
  printT(t);
  gfx->drawCircle(x + textW(t, 2) + 4, y + 2, 2, inkColor());  // degree
}

// companion name: the nickname or its species', with "MEGA ... X" if mega evolved
const char *petName(char *buf, size_t n) {
  const char *base = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  const MegaForm *m = pet.isMega() ? megaFor(pet.speciesId) : nullptr;
  if (!m) return base;
  char tag[4] = "";
  if (m->tag[0]) snprintf(tag, sizeof(tag), " %s", m->tag);
  snprintf(buf, n, T(S_MEGA_NAME_FMT), base, tag);
  return buf;
}

// chess luck clover (played today; with a golden centre if won)
static void drawClover(int cx, int cy, bool won) {
  for (int k = 0; k < 4; k++) gfx->fillCircle(cx + (k % 2 ? 4 : -4), cy + (k / 2 ? 4 : -4), 5, UI_BAR_OK);
  gfx->drawLine(cx + 2, cy + 2, cx + 8, cy + 11, C565(0x3c, 0x8a, 0x4c));
  gfx->fillCircle(cx, cy, 2, won ? UI_BAR_WARN : C565(0x3c, 0x8a, 0x4c));
}

// top row: GO Plus (while it's on), streak (flame), temperature, battery and points, all centred together. At the top
// the round screen is narrow: with the flame apart (on the 2nd row) it overlapped the name
static void drawStatusRow() {
  char rs[6] = "", ts[8] = "", ps[12];
  if (pet.streak >= 1 && !pet.isEgg()) snprintf(rs, sizeof(rs), "%u", pet.streak);
  Weather w = weatherNow();
  if (w.valid) snprintf(ts, sizeof(ts), "%d", tempF ? w.tempF : w.tempC);
  snprintf(ps, sizeof(ps), "%ld", (long)pet.points);
  setSize(2);
  int wr = rs[0] ? 18 + textW(rs, 2) : 0, wt = ts[0] ? textW(ts, 2) + 8 : 0;
  int wb = batPercent() >= 0 ? 27 : 0, wp = 18 + textW(ps, 2), wg = pgoStatusW(), gap = 10;
  int total = wp + (wg ? wg + gap : 0) + (wr ? wr + gap : 0) + (wt ? wt + gap : 0) + (wb ? wb + gap : 0);
  int x = CX - total / 2, y = STATUS_Y;
  if (wg) {
    drawPgoStatus(x, y);  // pgo_ui.ino
    x += wg + gap;
  }
  if (wr) {
    gfx->fillTriangle(x + 8, y - 2, x + 1, y + 15, x + 15, y + 15, UI_BAR_BAD);
    gfx->fillTriangle(x + 8, y + 5, x + 4, y + 15, x + 12, y + 15, UI_BAR_WARN);
    gfx->setTextColor(inkColor());
    setCur(x + 18, y);
    printT(rs);
    x += wr + gap;
  }
  if (wt) {
    drawTemp(x, y);
    x += wt + gap;
  }
  if (wb) {
    drawBattery(x, y + 2);
    x += wb + gap;
  }
  drawPointsBadge(x, y);
  gPtsX0 = x;
  gPtsX1 = x + wp;
}

// text with a border around it (to be readable over the landscape: moon, clouds, falling leaves)
static void printOutlined(const char *s, int x, int y, uint16_t col, uint16_t borde, int g) {
  gfx->setTextColor(borde);
  for (int dy = -g; dy <= g; dy += g)
    for (int dx = -g; dx <= g; dx += g)
      if (dx || dy) {
        setCur(x + dx, y + dy);
        printT(s);
      }
  gfx->setTextColor(col);
  setCur(x, y);
  printT(s);
}

void drawHeader(const char *name, uint16_t nameColor, const char *msg) {
  drawStatusRow();
  // at the top the round screen only leaves ~290 px: a long name (MEGA ..., nicknames) drops to 2.
  // With a border: a long English name went over the moon and couldn't be read
  uint16_t borde = gNight ? UI_BG_NIGHT : UI_WHITE;
  setSize(3);
  int ts = textW(name, 3) <= 290 ? 3 : 2;
  setSize(ts);
  printOutlined(name, centerX(name, ts), ts == 3 ? 52 : 58, nameColor, borde, 2);
  setSize(2);
  printOutlined(msg, centerX(msg, 2), 90, inkColor(), borde, 1);
  uint8_t luck = pet.isEgg() ? LUCK_NONE : pet.chessLuck();
  if (luck) drawClover(centerX(msg, 2) - (msg[0] ? 18 : 0), 98, luck == LUCK_WON);  // chess was played today
}

// ceremony animation (10s): farewell = bow with hearts and it
// walks away; running away = it gets scared and runs off. Replaces idle.
void drawCeremony() {
  if (!pmd.loaded) { drawPet(); return; }  // fallback if there's no PMD sprite
  uint32_t now = millis();
  float t = pet.ceremonyT();               // 0..1 over the 10s
  bool panic = (pet.ceremony == CER_RUNAWAY);
  int x = CX, y = PET_GROUND;
  uint8_t act = PMD_IDLE;

  if (panic) {
    // sad ending: bluish gloom + rain
    for (int i = 0; i < 46; i++) {
      int rx = (i * 47 + now / 3) % 466;
      int ry = (i * 91 + now / 2) % 470;
      gfx->drawLine(rx, ry, rx - 3, ry + 12, C565(0x6a, 0x84, 0xb0));
    }
    bool fade = false;
    if (t < 0.30f) {                       // head down, trembling
      act = pmd.has(PMD_HURT) ? PMD_HURT : PMD_IDLE;
      x = CX + (int)(4 * sinf(now * 0.04f));
    } else {                               // walks away slowly and fades
      act = pmd.has(PMD_WALKL) ? PMD_WALKL : PMD_IDLE;
      x = CX - (int)(((t - 0.30f) / 0.70f) * (CX + 120));
      fade = (t > 0.6f) && ((now / 160) % 2 == 0);  // flickers towards the silhouette
    }
    drawPmdAct(act, x, y, now, true, fade, 5);  // fade=silhouette: blurs as it leaves
    // tear falling from the creature
    if (t < 0.55f) {
      int ty = y - 150 + (int)((now / 6) % 40);
      gfx->fillRect(x + 6, ty, 3, 6, C565(0x9a, 0xc4, 0xe8));
    }
    return;
  }

  // epic farewell: pulsing golden halo + rising sparks and hearts
  int gcy = PET_GROUND - 96;
  for (int k = 0; k < 4; k++) {
    int r = 60 + k * 34 + (int)(10 * sinf(now * 0.02f));
    gfx->drawCircle(CX, gcy, r, C565(0xff, 0xdf, 0x8a));
  }
  for (int i = 0; i < 16; i++) {
    int px = (i * 71 + 28) % 466;
    int py = 410 - (int)((now / 8 + i * 70) % 360);   // they rise and reappear at the bottom
    if (py < 30) continue;
    if (i % 4 == 0) drawMap(SPR_HEART, 32, px - 8, py - 8, 1, false);  // little heart
    else gfx->fillRect(px, py, 4, 4, (i % 2) ? C565(0xff, 0xe7, 0x9f) : C565(0xff, 0x9a, 0xc0));
  }

  if (t < 0.45f) {                         // bow / farewell pose
    act = pmd.has(PMD_POSE) ? PMD_POSE : (pmd.has(PMD_NOD) ? PMD_NOD : PMD_IDLE);
  } else {                                 // walks away to the right
    act = pmd.has(PMD_WALKR) ? PMD_WALKR : PMD_IDLE;
    x = CX + (int)(((t - 0.45f) / 0.55f) * (CX + 140));
  }
  drawPmdAct(act, x, y, now, true, false, 5);
  if (pet.showHeart())                     // big heart following the creature
    drawMap(SPR_HEART, 32, x + 50, y - 190, 2, false);
}

// decision dialog (2 stacked buttons): evolve/keep or say goodbye/stay together
void drawChoiceDialog() {
  const char *q, *o1, *o2;
  uint16_t c1, c2, t1, t2;
  if (choiceKind == 1) {  // evolution
    q = T(S_EVO_Q); o1 = T(S_EVO_TAP); o2 = T(S_EVO_KEEP);
    c1 = UI_BAR_BAD; t1 = UI_WHITE; c2 = UI_TRACK; t2 = UI_INK;
  } else {                // farewell
    q = T(S_FAR_Q); o1 = T(S_FAR_GO); o2 = T(S_FAR_STAY);
    c1 = UI_BAR_WARN; t1 = UI_INK; c2 = UI_BAR_OK; t2 = UI_WHITE;
  }
  gfx->fillRoundRect(73, 156, 320, 188, 16, UI_WHITE);
  gfx->drawRoundRect(73, 156, 320, 188, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(q, 2), 176);
  printT(q);
  gfx->fillRoundRect(93, 206, 280, 52, 12, c1);     // action button
  gfx->setTextColor(t1);
  setCur(centerX(o1, 2), 224);
  printT(o1);
  gfx->fillRoundRect(93, 268, 280, 52, 12, c2);     // keep/stay together button
  gfx->setTextColor(t2);
  setCur(centerX(o2, 2), 286);
  printT(o2);
}

// big red CTA button to evolve (pulses to draw attention)
void drawEvolveButton() {
  uint32_t now = millis();
  int p = (int)(5 * sinf(now * 0.006f));  // beats: -5..5
  int x = EVO_BTN_X - p, y = EVO_BTN_Y - p, w = EVO_BTN_W + 2 * p, h = EVO_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 18, UI_BAR_BAD);
  gfx->drawRoundRect(x, y, w, h, 18, UI_WHITE);
  gfx->drawRoundRect(x + 2, y + 2, w - 4, h - 4, 16, UI_WHITE);
  gfx->setTextColor(UI_WHITE);
  setSize(3);
  const char *t = T(S_EVO_TAP);
  setCur(centerX(t, 3), y + h / 2 - 11);
  printT(t);
}

// golden farewell CTA button: "<name> wants to tell you something..."
void drawFarewellButton() {
  uint32_t now = millis();
  int p = (int)(4 * sinf(now * 0.005f));
  int x = FAR_BTN_X - p, y = FAR_BTN_Y - p, w = FAR_BTN_W + 2 * p, h = FAR_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 16, UI_BAR_WARN);
  gfx->drawRoundRect(x, y, w, h, 16, UI_INK);
  char buf[52];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  snprintf(buf, sizeof(buf), T(S_FAREWELL_BTN), nm);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(buf, 2), y + h / 2 - 8);
  printT(buf);
}

// gloomy neglect run-away CTA button: "<name> feels abandoned..."
// (sad ending: dark blue-grey, slow and dim heartbeat)
void drawRunawayButton() {
  uint32_t now = millis();
  int p = (int)(3 * sinf(now * 0.003f));
  int x = FAR_BTN_X - p, y = FAR_BTN_Y - p, w = FAR_BTN_W + 2 * p, h = FAR_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 16, C565(0x3a, 0x44, 0x5a));
  gfx->drawRoundRect(x, y, w, h, 16, C565(0x70, 0x80, 0x98));
  char buf[52];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  snprintf(buf, sizeof(buf), T(S_RUNAWAY_BTN), nm);
  gfx->setTextColor(C565(0xc8, 0xd2, 0xe0));
  setSize(2);
  setCur(centerX(buf, 2), y + h / 2 - 8);
  printT(buf);
}

// epic evolution animation: radial halo + spinning rays + sprite flicker
// speeding up + sparks shooting out + final flash
void drawEvolveFX(uint32_t now) {
  float t = pet.evolveT();          // 0..1
  int cx = CX, cy = PET_GROUND - 96;

  // radial halo that grows and pulses
  int halo = 36 + (int)(t * 150) + (int)(8 * sinf(now * 0.02f));
  for (int k = 0; k < 4; k++) {
    int r = halo - k * 7;
    if (r > 0) gfx->drawCircle(cx, cy, r, UI_WHITE);
  }
  // spinning rays from the creature's centre
  float base = now * 0.004f;
  for (int i = 0; i < 12; i++) {
    float a = base + i * (float)(PI / 6);
    int len = 90 + (int)(70 * (0.5f + 0.5f * sinf(now * 0.012f + i)));
    gfx->drawLine(cx, cy, cx + (int)(cosf(a) * len), cy + (int)(sinf(a) * len), UI_WHITE);
  }
  // flicker between the PREVIOUS and the NEW form (silhouettes), speeding up; at
  // the end (t>0.9) it stays fixed on the new one for the reveal flash
  int period = 60 + (int)(220 * (1.0f - t));
  bool showOld = t < 0.9f && evoPmd.loaded && ((now / period) % 2) == 0;
  if (showOld) drawPmdActM(evoPmd, PMD_IDLE, cx, PET_GROUND, 0, true, true, 5);
  else drawPmdAct(PMD_IDLE, cx, PET_GROUND, 0, true, true, 5);
  // sparks shooting out
  for (int i = 0; i < 10; i++) {
    float a = i * (float)(PI / 5) + t * 4.0f;
    int d = (int)((now / 14 + i * 33) % 200);
    int sx = cx + (int)(cosf(a) * d), sy = cy + (int)(sinf(a) * d);
    gfx->fillRect(sx - 2, sy - 2, 5, 5, (i & 1) ? C565(0xff, 0xe0, 0x70) : UI_WHITE);
  }
  // final flash before revealing the new form
  if (t > 0.9f) gfx->fillCircle(cx, cy, (int)(300 * (t - 0.9f) / 0.1f), UI_WHITE);
}

void drawPet() {
  if (pmd.loaded) {
    drawPetPMD();
    return;
  }
  if (mon.loaded) {
    drawPetSD();
    return;
  }
  int fi = flashIdxForDex(pet.speciesId);
  if (fi < 0) {
    // no SD and no flash sprite: clear notice that sprites are missing
    gfx->setTextColor(inkColor());
    setSize(6);
    setCur(CX - 18, PET_CY - 80);
    printT("?");
    setSize(2);
    const char *l1 = T(S_NO_SPRITES);
    setCur(centerX(l1, 2), PET_CY - 4);
    printT(l1);
    const char *l2 = T(S_LOAD_SPRITES);
    setCur(centerX(l2, 2), PET_CY + 20);
    printT(l2);
    return;
  }
  const Species &sp = SPECIES[fi];
  int s = sp.scale;
  int x = CX - 16 * s;
  int y = PET_CY - 16 * s;

  // evolution animation: alternates the previous and new form silhouettes
  if (pet.evolving()) {
    bool flash = (millis() / 300) % 2;
    int16_t showDex = (flash && pet.prevSpeciesId >= 0) ? pet.prevSpeciesId : pet.speciesId;
    int sfi = flashIdxForDex(showDex);
    if (sfi >= 0) {
      const Species &show = SPECIES[sfi];
      drawMap(show.sprite, SPRITE_H, CX - 16 * show.scale, PET_CY - 16 * show.scale, show.scale, flash);
    }
    return;
  }

  PetMood m = pet.mood();
  if (m == MOOD_HAPPY && (millis() / 500) % 2) y -= 6;  // little hop

  drawMap(sp.sprite, SPRITE_H, x, y, s, false);

  // overlaid expressions using the species' anchors
  bool blink = (millis() % 3500 < 300);
  if (m == MOOD_SLEEPING || blink) {
    overlayEye(sp, x, y, s, sp.eyeColL);
    overlayEye(sp, x, y, s, sp.eyeColR);
  }
  if (m == MOOD_EATING) overlayMouth(sp, x, y, s, true);
  else if (m == MOOD_SAD) overlayMouth(sp, x, y, s, false);

  if (pet.showHeart()) drawMap(SPR_HEART, 32, x + 20 * s, y - 2 * s, 2, false);
  if (timeLeft(dizzyUntil) && !pet.sleeping) drawDizzy(CX, y, millis());
}

// dizziness: three stars spinning in a ring over the head
void drawDizzy(int cx, int topY, uint32_t now) {
  int cy = topY - 6;
  for (int i = 0; i < 3; i++) {
    float a = now * 0.006f + i * (2 * PI / 3);
    int sx = cx + (int)(44 * cosf(a)) - 16, sy = cy + (int)(12 * sinf(a)) - 16;
    drawMap(SPR_ICON_STAR, 16, sx, sy, 2, false);
  }
}
