// Touch input: taps, swipes and gestures on the creature.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- touch input ----------

// Lo que aparece debajo del dedo (un panel, una pregunta, una rejilla) no recoge el toque que ya venia:
// un doble toque, o un toque rapido seguido, elegia en lo nuevo sin haberlo visto. Durante `ms` despues
// de abrirse, los toques no hacen nada (deslizar si)
static uint32_t tapGuardAt = 0, tapGuardMs = 0, tapGuardSeq = 0;

void tapGuard(uint32_t ms) {
  tapGuardAt = millis();
  tapGuardMs = ms;
  tapGuardSeq++;
}

// lo que tapa la principal (o un dialogo encima): si un toque lo abre o lo cierra, el siguiente toque
// seguido no cae en lo que aparece (cerrar la ficha con un doble toque jugaba o apagaba la luz; "换" en la
// granja, lo mismo con el compañero nuevo). Lo que pone su propia espera (tapGuard) manda
static uint32_t tapLayers() {
  return (uint32_t)friendsOpen | (uint32_t)farmOpen << 1 | (uint32_t)hubOpen << 2 | (uint32_t)chOpen << 3 |
         (uint32_t)gymsOpen << 4 | (uint32_t)funOpen << 5 | (uint32_t)linkOpen << 6 | (uint32_t)galleryOpen << 7 |
         (uint32_t)kbOpen << 8 | (uint32_t)clockOpen << 9 | (uint32_t)cardOpen << 10 | (uint32_t)shopOpen << 11 |
         (uint32_t)(choiceKind != 0) << 12 | (uint32_t)(actionUntil != 0) << 13 | (uint32_t)(confirmUntil != 0) << 14 |
         (uint32_t)(feedMenuUntil != 0) << 15 | (uint32_t)mailPanelOpen() << 16 | (uint32_t)reportPending << 17 |
         (uint32_t)statsOpen << 18 | (uint32_t)(backupAsk != BK_NONE) << 19 |  // ajustes: bajo, idioma y Wi-Fi
         (uint32_t)friendOverlay() << 20 |  // la pregunta de un amigo: contestada con doble toque, el 2.o caia en el menu
         (uint32_t)friendScreenOpen() << 21;  // su pagina sale bajo el dedo: un doble toque en "见面" abria 交换
}

static bool pgoSliding = false;  // the finger is on the LED slider (pgo_ui.ino)

static bool tapGuarded() {
  if (!tapGuardMs) return false;
  if (millis() - tapGuardAt < tapGuardMs) return true;
  tapGuardMs = 0;
  return false;
}

bool inPetZone(int16_t x, int16_t y) {
  return x > 110 && x < 356 && y > 95 && y < 310;
}

// gesture in progress that counts as a long press on the creature (without looking at
// time). It does NOT look at swallowGesture: the tap that wakes the dimmed screen
// must not trigger buttons, but holding it 3 s on the creature is deliberate
// (before, it was swallowed and "the long press did nothing" when coming back to the board).
bool holdOnPet() {
  return !guestSceneOn() && !holdFired && !gestureMoved && !strokeFired && !dragFired && !galleryOpen && !farmOpen && !hubOpen && !chOpen && !gymsOpen && !funOpen && !linkOpen && !friendsOpen && !pgoOpen && !cardOpen && !pet.questAway() && !kbOpen && !clockOpen &&
         abs(tXl - tX0) < 30 && abs(tYl - tY0) < 30 && inPetZone(tX0, tY0) &&
         !pet.isEgg() && !confirmUntil && !actionUntil && !pet.ceremony && !touchOnGuest && !touchInScene && !touchOnMail &&
         !guestCompanionAbroad() &&  // de visita en casa de un amigo: no se suelta ni se recoge
         mainScreenFree();           // ni debajo de la tienda, el resumen o la comida
}

// stroke: the finger started on the creature and goes back and forth horizontally; every two
// turns (changes of direction of more than 15 px) is a stroke (at most one
// every 1.2 s)
void strokeTrack(int16_t x, int16_t y) {
  if (!inPetZone(tX0, tY0) || !mainScreenFree() || pet.isEgg() || pet.sleeping || pet.ceremony || swallowGesture ||
      touchOnGuest || touchInScene || touchOnMail)  // empezo sobre el invitado, en su juego o en el mensajero: no es una caricia al compañero
    return;
  int8_t d = x > strokeLastX ? 1 : x < strokeLastX ? -1 : 0;
  if (d && d == strokeDir && ((d > 0 && x > strokeExt) || (d < 0 && x < strokeExt))) strokeExt = x;
  if (d && d != strokeDir && abs(x - strokeExt) > 15) {  // turn
    if (strokeDir) strokeTurns++;
    strokeDir = d;
    strokeExt = x;
  } else if (!strokeDir && abs(x - tX0) > 15) {
    strokeDir = d;
    strokeExt = x;
  }
  strokeLastX = x;
  uint32_t now = millis();
  if (strokeTurns >= 2 && now - lastStroke > 1200) {
    strokeTurns = 0;
    lastStroke = now;
    strokeFired = true;
    pet.stroke();
    if (!pet.sleeping) sfxPlay(SFX_HEART);
    react(PMD_NOD, 1600, T(S_SAY_STROKE));
  }
}

// dragging: the finger started on the creature, stayed still 250 ms and then
// moves horizontally: the creature goes (fast) towards where the finger is
void dragTrack(int16_t x, int16_t y) {
  uint32_t dt = millis() - tStart;
  if (dt < 250) {
    if (abs(x - tX0) > 20 || abs(y - tY0) > 20) earlyMove = true;  // that's a swipe
    return;
  }
  if (!dragOn) {
    if (earlyMove || strokeFired || swallowGesture || touchOnGuest || touchInScene || touchOnMail || !mainScreenFree() || pet.isEgg() || pet.sleeping ||
        pet.ceremony || !pmd.loaded || abs(tX0 - (int)beh.x) > 70 || tY0 < gPmdTopY - 20 || abs(x - tX0) < 25)
      return;
    dragOn = dragFired = true;
    walkSpeed = 160.0f;
  }
  beh.mode = 1;
  beh.targetX = x < 80 ? 80 : x > 386 ? 386 : x;
  beh.until = millis() + 4000;
}

// circle around the creature (away from it, 60-200 px): a full turn = it spins
void circleTrack(int16_t x, int16_t y) {
  // un circulo alrededor del compañero no es para un mensajero que este cerca: solo el panel abierto lo para
  if (circFired || dragOn || swallowGesture || touchInScene || mailPanelOpen() || !mainScreenFree() || pet.isEgg() ||
      pet.sleeping || pet.ceremony)
    return;
  float cx = beh.x, cy = (gPmdTopY + PET_GROUND) / 2.0f, dx = x - cx, dy = y - cy;
  float r = sqrtf(dx * dx + dy * dy);
  if (r < 60 || r > 200) return;
  float a = atan2f(dy, dx);
  if (circHave) {
    float d = a - circLast;
    if (d > PI) d -= 2 * PI;
    if (d < -PI) d += 2 * PI;
    circAng += d;
  }
  circHave = true;
  circLast = a;
  if (fabsf(circAng) > 2 * PI * 0.9f) {
    circFired = true;
    pet.caress();
    react(REACT_SPIN, 1600, T(S_SAY_SPIN));
  }
}

// which side of the screen faces up: learnt every time it's touched (it's touched face up)
void learnFaceUp() {
  static AccelerometerData a;
  if (imuOk && imu.readAccel(a)) {
    float gz = a.mps2.z / 9.80665f;
    if (fabsf(gz) > 0.7f) faceUpSign = gz > 0 ? 1 : -1;
  }
}

// the tap is resolved when LIFTING the finger to tell a tap from a swipe
void handleTouch() {
  static uint32_t lastPoll = 0;
  if (millis() - lastPoll < 20) return;  // 50 Hz is plenty for a finger
  lastPoll = millis();
  // we only touch the bus if the chip signalled on INT or the finger is still down (the
  // lift has to be detected). Reading the sleeping CST9217 hung for ~1s and
  // froze the whole loop; SensorLib doesn't respect Wire's timeout.
  // turned off with the PWR button, a touch doesn't turn it on (in a pocket it turned on by itself): the
  // chip isn't even read; only the button (or flipping it over, if it was turned off face down) turns it back on
  if (screenOff) {
    gTouchIrq = false;
    wasPressed = false;
    if (pgoSliding) {  // turned off with the finger on the slider
      pgoSliding = false;
      pgpSaveLedLevel();
    }
    return;
  }
  if (!gTouchIrq && !wasPressed) return;
  gTouchIrq = false;
  // An address-only cycle before reading. Without this, getPoint() hung for
  // exactly 1000 ms (the I2C driver's default timeout, which SensorLib doesn't
  // bound) and froze the whole loop: that's what was perceived as "the minigame
  // freezes 2-3 seconds when tapping the ball" (issue #16), because there the taps
  // are fast and back to back.
  //
  // Measured on the board, playing the same (~470 reads, score ~50):
  //   without this line: 5 stalls of 1000 ms in 60 s
  //   with it:           0
  // The rejection counter came out 0 in both cases, so it does NOT work
  // by skipping reads when the chip doesn't answer: what it does is wake it,
  // so the next read doesn't find the CST9217 asleep.
  Wire.beginTransmission(TOUCH_ADDR);
  if (Wire.endTransmission() != 0) return;  // no answer: retried in 20 ms
  int16_t x, y;
  bool pressed = touch.getPoint(&x, &y, 1) > 0;

  if (pressed && !wasPressed) {  // the gesture starts
    tX0 = tXl = x;
    tY0 = tYl = y;
    tStart = millis();
    holdFired = false;
    touchOnGuest = guestTouchAt(x, y);  // al empezar: el invitado se mueve y el dedo se queda
    touchInScene = guestSceneOn();
    touchOnMail = mailHoldsTouch(x, y);
    gestureMoved = false;
    strokeFired = false;
    dragOn = dragFired = earlyMove = false;
    circHave = circFired = false;
    circAng = 0;
    learnFaceUp();
    strokeTurns = 0;
    strokeDir = 0;
    strokeLastX = strokeExt = x;
    swallowGesture = dimStage > 0;  // if it was dimmed, it only wakes
    wakeUI();
    pgoSliding = !swallowGesture && pgoOnSlider(x, y) && !tapGuarded();
    if (pgoSliding) pgoSlide(x);
    if (gTouchLog) Serial.printf("down %d,%d swallow=%d pet=%d\n", x, y, swallowGesture, inPetZone(x, y));
  } else if (pressed) {  // still pressed
    tXl = x;
    tYl = y;
    if (abs(x - tX0) > 30 || abs(y - tY0) > 30) gestureMoved = true;
    if (pgoSliding) pgoSlide(x);
    if (!dragOn) strokeTrack(x, y);
    dragTrack(x, y);
    circleTrack(x, y);
    // long press without moving on the creature -> release dialog
    if (holdOnPet() && millis() - tStart > 3000) {
      actionUntil = millis() + 10000;
      holdFired = true;
    }
  } else if (wasPressed) {  // finger lifted: resolve gesture
    wakeUI();
    int dx = tXl - tX0, dy = tYl - tY0;
    uint32_t dt = millis() - tStart;
    if (gTouchLog) Serial.printf("up dt=%lu dx=%d dy=%d hold=%d\n", (unsigned long)dt, dx, dy, holdFired);
    // RECOGER/SOLTAR salio bajo el dedo: un toque rapido justo despues mandaba el bicho a la granja
    if (holdFired && actionUntil) tapGuard(600);
    // el toque que solo despierta (reloj de espera, pantalla apagada): el segundo de un doble toque
    // caia en lo que habia debajo sin verlo (p. ej. un huevo del selector)
    if (swallowGesture) tapGuard(600);
    if (dragOn) {  // al soltarlo vuelve a su paso normal
      dragOn = false;
      walkSpeed = 30.0f;
    }
    bool sceneGone = touchInScene && !guestSceneOn();  // el juego acabo con el dedo puesto: nada en la principal
    if (pgoSliding) {
      pgoSliding = false;
      pgpSaveLedLevel();
    } else if (!holdFired && !swallowGesture && !strokeFired && !dragFired && !circFired && !sceneGone) {
      if (abs(dx) > 80 && abs(dy) < 70 && dt < 800) onSwipe(dx > 0 ? 1 : -1);
      else if (abs(dy) > 80 && abs(dx) < 70 && dt < 800) onSwipeV(dy > 0 ? 1 : -1);
      // tap: the finger didn't move during the whole gesture (not just at the end). A fast swipe
      // could end with the last read near the start and counted as a tap where it started
      // (issue #3: when changing page in the shop it bought what was underneath)
      else if (dt < 1500 && !gestureMoved && abs(dx) < 40 && abs(dy) < 40) onTap(tX0, tY0);
    }
    touchOnGuest = touchInScene = touchOnMail = false;  // la consola (TAP) llama a onTap sin dedo
  }
  wasPressed = pressed;
}

// vertical swipe: opens/closes the creature card
void openClock();  // prototype

void onSwipeV(int dir) {
  if (guestSceneOn()) { guestStopScene(); return; }
  if (pet.awaitingStarter()) return;  // bloqueado durante la eleccion de inicial
  if (galleryOpen) {
    gallerySwipeV(dir);
    return;
  }
  if (farmOpen || hubOpen || chOpen || gymsOpen || funOpen || linkOpen || friendsOpen || pgoOpen || shopOpen || kbOpen || pet.ceremony) return;
  if (clockOpen) { clockOpen = statsOpen = false; return; }
  if (cardOpen) {
    if (dir < 0) cardOpen = false;  // up closes the card
    return;
  }
  if (dir > 0) {                    // swipe down: set time
    if (!confirmUntil && !actionUntil && !feedMenuUntil) openClock();
  } else if (!pet.isEgg() && !confirmUntil && !actionUntil && !feedMenuUntil) {
    cardOpen = true;                // swipe up: card
    cardPage = 0;
  }
}

// swipe: dir +1 = to the right
void onSwipe(int dir) {
  if (guestSceneOn()) { guestStopScene(); return; }
  if (pet.awaitingStarter()) return;  // bloqueado durante la eleccion de inicial
  if (kbOpen || clockOpen) return;
  if (shopOpen) {
    shopSwipe(dir);
    return;
  }
  if (farmOpen) {
    farmSwipe(dir);
    return;
  }
  if (chOpen) {
    sportsSwipe(dir);
    return;
  }
  if (gymsOpen) {
    gymsSwipe(dir);
    return;
  }
  if (funOpen) {
    funSwipe(dir);
    return;
  }
  if (linkOpen) {
    linkSwipe(dir);
    return;
  }
  if (pgoOpen) {
    pgoSwipe(dir);
    return;
  }
  if (friendsOpen) {
    friendsSwipe(dir);
    return;
  }
  if (hubOpen) {
    hubSwipe(dir);
    return;
  }
  if (cardOpen) {  // inside the card: switch between the CARD_PAGES pages
    int p = (int)cardPage + (dir > 0 ? -1 : 1);  // left goes forward
    cardPage = p < 0 ? 0 : (p > CARD_PAGES - 1 ? CARD_PAGES - 1 : p);
    return;
  }
  // from the main screen: right = pokedex, left = activities (farm and events)
  // (like three pages in a row: [pokedex] [main] [activities])
  if (!galleryOpen) {
    if (!pet.ceremony && !confirmUntil && !actionUntil) {
      if (dir > 0) {
        galleryOpen = true;
        galleryRegion = 0;  // the Kanto cover, the one next to the main screen
        galleryGrid = false;
        galleryPage = 0;
        galleryDetail = 0;
        galleryDirty = true;
      } else {
        openHub();
      }
    }
    return;
  }
  if (galleryDetail) {  // in detail: back to the grid
    galleryDetail = 0;
    galleryPmd.unload();
    galleryDirty = true;
    return;
  }
  if (galleryGrid) {  // in the grid: back to the region cover
    galleryGrid = false;
    galleryDirty = true;
    return;
  }
  // the covers are to the left of the main screen, in a row: to the right
  // the next region, to the left the previous one; from Kanto to the left, home
  int nr = galleryRegion + (dir > 0 ? 1 : -1);
  if (nr < 0) {
    galleryOpen = false;
    return;
  }
  if (nr > REGION_COUNT - 1) return;
  galleryRegion = nr;
  galleryPage = 0;
  galleryDirty = true;
}

// inside a region (grid), up/down turns its pages
void gallerySwipeV(int dir) {
  if (galleryDetail || !galleryGrid) return;
  int np = galleryPage + (dir < 0 ? 1 : -1);  // swiping up = the next one
  if (np < 0 || np > regionPages(galleryRegion) - 1) return;
  galleryPage = np;
  galleryDirty = true;
}

void onTap(int16_t x, int16_t y) {
  if (tapGuarded()) {  // acaba de abrirse (o cerrarse) algo debajo del dedo
    // con una pregunta que no tiene vuelta (evolucionar, despedirse) o los huevos: si sigue tocando seguido
    // (cosquillas), espera a que pare y mire; si no, el tercer toque caia en "si"
    if (choiceKind || (pet.vacant && mainScreenFree())) tapGuard(600);
    return;
  }
  uint32_t antes = tapLayers(), seq = tapGuardSeq;
  onTapRoute(x, y);
  if (tapLayers() != antes && tapGuardSeq == seq) tapGuard(500);
}

static void onTapRoute(int16_t x, int16_t y) {
  if (guestSceneOn()) { guestSceneTap(x, y); return; }
  // Serial.printf("TOUCH %d %d\n", x, y);  // diagnostico (silenciado: satura el log)
  if (pet.awaitingStarter()) {  // primera partida: elegir inicial
    if (starterAskRestore) {
      starterAskRestore = false;
      if (x >= BK_YES_X && x <= BK_YES_X + BK_YN_W && y >= BK_BTN_Y && y <= BK_BTN_Y + BK_BTN_H)
        restoreBackupNow();  // si sale bien se reinicia; si falla, vuelve la lista
      // las filas de las iniciales estan debajo: un doble toque (en "no" o en un "si" que fallo) elegia una
      tapGuard(600);
      return;
    }
    for (int i = 0; i < 3; i++) {
      int ry = STARTER_ROW_Y + i * (STARTER_ROW_H + STARTER_ROW_GAP);
      if (x >= 70 && x <= 396 && y >= ry && y <= ry + STARTER_ROW_H) {
        pet.chooseStarter(STARTER_DEX[i]);
        sfxPlay(SFX_TAP);
        return;
      }
    }
    uint32_t bk;
    if (x >= STARTER_BK_X && x <= STARTER_BK_X + STARTER_BK_W &&
        y >= STARTER_BK_Y && y <= STARTER_BK_Y + STARTER_BK_H && sdReady && backupInfo(bk)) {
      starterAskRestore = true;
      tapGuard(600);  // la pregunta sale bajo el dedo: un doble toque restauraba la copia sin verla
      sfxPlay(SFX_TAP);
    }
    return;
  }
  if (wifiPortalActive()) {  // tap = cancel the setup
    wifiPortalStop();
    tapGuard(600);  // la principal sale bajo el dedo
    return;
  }
  if (shopOpen) {
    shopTap(x, y);
    return;
  }
  if (farmOpen) {
    farmTap(x, y);
    return;
  }
  if (chOpen) {
    sportsTap(x, y);
    return;
  }
  if (gymsOpen) {
    gymsTap(x, y);
    return;
  }
  if (funOpen) {
    funTap(x, y);
    return;
  }
  if (linkOpen) {
    linkTap(x, y);
    return;
  }
  if (pgoOpen) {
    pgoTap(x, y);
    return;
  }
  if (friendsOpen) {
    friendsTap(x, y);
    return;
  }
  if (hubOpen) {
    hubTap(x, y);
    return;
  }
  if (galleryOpen) {
    galleryTap(x, y);
    return;
  }
  if (kbOpen) {
    keyboardTap(x, y);
    return;
  }
  if (clockOpen) {
    clockTap(x, y);
    return;
  }
  if (pet.ceremony) return;  // during the farewell there are no buttons
  if (cardOpen) {
    if (cardPage == 0 && y < 84) openKeyboard();  // tapping the name = rename
    else if (cardPage == CARD_PAGES - 1 && x >= CEVO_BTN_X && x <= CEVO_BTN_X + CEVO_BTN_W &&
             y >= CEVO_BTN_Y && y <= CEVO_BTN_Y + CEVO_BTN_H) {
      // boton de evolucionar de "成长": si puede, la misma pregunta que el boton rojo de la
      // principal (un toque para volver no evoluciona sin querer); apagado no hace nada
      if (pet.canEvolveNow() && guestCompanionAbroad()) toast(guestAbroadText(pet.speciesId));
      else if (pet.canEvolveNow()) {
        cardOpen = false;
        choiceKind = 1;
        choiceUntil = millis() + 12000;
        tapGuard(600);
      }
    } else cardOpen = false;
    return;
  }
  // el resumen del ajedrez se cierra con un toque. Antes que los dialogos: se dibuja encima de ellos
  // (render.ino) y el toque que lo cerraba contestaba al dialogo de debajo sin verlo
  if (reportPending) {
    reportPending = false;
    return;
  }
  if (choiceKind) {          // dialogo de decision: boton accion (arriba) / mantener (abajo)
    bool b1 = (x >= 93 && x <= 373 && y >= 206 && y <= 258);  // accion
    bool b2 = (x >= 93 && x <= 373 && y >= 268 && y <= 320);  // mantener / quedaros
    if (choiceKind == 1) {                 // evolucion
      if (b1) { int16_t old = pet.speciesId; pet.evolve(); evoPmd.load(old, pet.shiny); }
      else if (b2) pet.declineEvolve();
    } else if (choiceKind == 2) {          // farewell
      if (b1) farewellToFarm();  // it goes to the farm (farm_ui.ino)
      else if (b2) pet.declineFarewell();
    }
    choiceKind = 0;
    return;
  }
  if (actionUntil) {         // long-press dialog: COLLECT / RELEASE
    if (timeLeft(actionUntil) && y >= 252 && y <= 304) {
      if (x >= 118 && x <= 218) collectCurrent();
      else if (x >= 248 && x <= 348) confirmUntil = millis() + 10000;  // release: confirm
    }
    actionUntil = 0;
    return;
  }
  if (confirmUntil) {        // "release?" dialog: YES / NO
    if (timeLeft(confirmUntil) && x >= 118 && x <= 218 && y >= 252 && y <= 304) {
      pet.release();
    }
    confirmUntil = 0;
    return;
  }
  if (feedMenuUntil) {       // food picker
    uint8_t ex[5];
    int ne = feedExtras(ex), ex0 = CX - ne * 33;
    if (timeLeft(feedMenuUntil) && ne && y >= FEED_Y2 && y < FEED_Y2 + FEED_H && x >= ex0 && x < ex0 + ne * 66) {
      uint8_t it = ex[(x - ex0) / 66];  // fish or fruit (the leisure stuff)
      if (it == ITEM_FISH) {
        if (pet.eatFish()) { sfxPlay(SFX_EAT); toast(T(S_FISH_YUM)); }
      } else {
        uint8_t r = pet.eatFruit(it);
        if (r == FRUIT_UP || r == FRUIT_FULL) sfxPlay(SFX_EAT);
        toast(r == FRUIT_UP ? T(fruitUpMsg(it)) : r == FRUIT_FULL ? T(S_FRUIT_FULL) : T(S_MAXED));
      }
    } else if (timeLeft(feedMenuUntil) && y >= FEED_Y && y <= FEED_Y + FEED_H && x >= FEED_X && x < FEED_X + 3 * 66) {
      int item = (x - FEED_X) / 66;  // 0 berry, 1 candy, 2 medicine
      if (item == 2 && pet.bag[ITEM_MEDICINE] == 0) toast(T(S_NONE_LEFT));
      else if (item == 2 && !pet.sick) toast(T(S_NOT_SICK));
      else if (item == 1 && pet.bag[ITEM_CANDY] == 0) toast(T(S_NONE_LEFT));
      else {
        if (item == 2) pet.giveMedicine();
        else if (item == 1) pet.feedCandy();
        else pet.feed();
        sfxPlay(SFX_EAT);
      }
    }
    feedMenuUntil = 0;
    return;
  }
  if (guestVisitorTap(x, y)) return;
  if (mailVisitorTap(x, y)) return;  // el mensajero de un amigo lejos (mail_ui.ino)
  if (y < 48 && x >= gPtsX0 - 12 && x <= gPtsX1 + 12) {  // contador de puntos: abre la tienda
    openShop(0);
    return;
  }
  if (pet.vacant) {
    vacantTap(x, y);
    return;
  }
  if (pet.isEgg()) {
    pet.eggTap();
    sfxPlay(SFX_TAP);
    return;
  }
  if (pet.questAway()) {  // on an expedition: not around for buttons or cuddles
    toast(T(S_AWAY));
    return;
  }
  bool abroad = guestCompanionAbroad();  // de visita en casa de un amigo: sin evolucionar ni despedirse (render.ino)
  // boton de evolucion: abre el dialogo evolucionar/mantener
  if (!abroad && pet.wantEvolveButton() && x >= EVO_BTN_X && x <= EVO_BTN_X + EVO_BTN_W &&
      y >= EVO_BTN_Y && y <= EVO_BTN_Y + EVO_BTN_H) {
    choiceKind = 1; choiceUntil = millis() + 12000;
    tapGuard(600);  // la pregunta sale bajo el dedo: un doble toque evolucionaba
    return;
  }
  // botones de final (mismo recuadro): escapada directa; despedida abre dialogo
  if (!abroad && x >= FAR_BTN_X && x <= FAR_BTN_X + FAR_BTN_W &&
      y >= FAR_BTN_Y && y <= FAR_BTN_Y + FAR_BTN_H) {
    if (pet.canRunawayNow()) { pet.startRunaway(); return; }
    if (pet.wantFarewellButton()) { choiceKind = 2; choiceUntil = millis() + 12000; tapGuard(600); return; }
  }
  for (int i = 0; i < 4; i++) {
    int dx = x - buttons[i].cx, dy = y - buttons[i].cy;
    if (dx * dx + dy * dy <= BTN_HIT * BTN_HIT) {
      Serial.printf("BTN %d\n", i);
      sfxPlay(SFX_TAP);
      if (i == 0) {
        if (!pet.sleeping) feedMenuUntil = millis() + 6000;
      } else if (i == 1) {
        if (!pet.sick) pet.play();  // play right away (no minigame); sick doesn't play
      } else if (i == 2) {
        pet.toggleLight();
      } else {
        startBath(true);
      }
      return;
    }
  }
  if (grassTap(x, y)) return;  // the tuft with a prize (scene.ino)
  // tapping the creature = stroke (and depending on how: double tap, tickles, head or belly)
  if (inPetZone(x, y)) {
    Serial.println("PET");
    petTap(x, y);
  }
}

// how many taps on the creature in the last `ms`
static int tapsWithin(uint32_t now, uint32_t ms) {
  int n = 0;
  for (int i = 0; i < tapCount; i++)
    if (now - tapTimes[i] <= ms) n++;
  return n;
}

void petTap(int16_t x, int16_t y) {
  uint32_t now = millis();
  if (pet.sleeping) {  // asleep: a stroke and nothing more
    pet.caress();
    return;
  }
  if (tapCount == 16) {
    memmove(tapTimes, tapTimes + 1, 15 * sizeof(uint32_t));
    tapCount--;
  }
  tapTimes[tapCount++] = now;
  bool doble = lastPetTap && now - lastPetTap < 400;
  lastPetTap = doble ? 0 : now;
  if (tapsWithin(now, 5000) >= 14 && now - lastAnnoy > 6000) {  // too many: fed up
    lastAnnoy = now;
    pet.pester();
    react(PMD_HURT, 1400, T(S_SAY_ANNOYED));
    return;
  }
  pet.caress();
  sfxPlay(SFX_HEART);
  if (tapsWithin(now, 2000) >= 6 && now - lastTickle > 3000) {  // tickles
    lastTickle = now;
    react(REACT_BOUNCE, 2000, T(S_SAY_TICKLE));
  } else if (doble) {  // double tap: jumps
    react(REACT_BOUNCE, 900, nullptr);
  } else if (abs(x - (int)beh.x) < 70 && !timeLeft(reactUntil)) {  // head or belly
    int cabeza = gPmdTopY + (PET_GROUND - gPmdTopY) * 2 / 5;
    if (y < cabeza) react(PMD_NOD, 1200, T(S_SAY_HEAD));
    else react(REACT_BOUNCE, 1200, T(S_SAY_BELLY));
  }
}

// visible reaction to a gesture (PMD action and, if given, what it says)
void react(uint8_t act, uint32_t ms, const char *say) {
  uint32_t now = millis();
  reactAct = act;
  reactUntil = now + ms;
  beh.t0 = now;
  if (say) {
    bubbleText = say;
    bubbleUntil = now + ms + 400;
  }
}
