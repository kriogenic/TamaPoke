// Serial console: SD provisioning and debug commands (SHOT, PTS, ...).
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- serial console (SD provisioning + debugging) ----------

// accelerometer every 20 ms: shaking the egg counts as tapping it (3 = hatches);
// shaking the companion hard makes it dizzy for a while (doesn't lower its mood)
// ---------- accelerometer: QMI8658 FIFO ----------
//
// Read by hand, at most 30 bytes per I2C transfer. SensorLib asks for
// up to 240 at once, and a read of more than 32 bytes (the controller's I2C
// FIFO) is drained by interrupt halfway: if the other core writes to flash
// right then (Wi-Fi while connecting), ESP-IDF aborts (spinlock_release in
// i2c_isr_receive_handler) and the board keeps rebooting. Reading 6
// bytes at a time, as before, that never happened.
bool imuReg(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)imuAddr, (int)n) != n) return false;
  for (uint8_t k = 0; k < n; k++) buf[k] = Wire.read();
  return true;
}
static bool imuPut(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}
// CTRL9 command with its handshake (STATUSINT.bit7 = done; then ACK)
static bool imuCtrl9(uint8_t cmd) {
  if (!imuPut(0x0A, cmd)) return false;
  bool hecho = false;
  uint8_t st;
  for (int k = 0; k < 50 && !hecho; k++) {
    if (imuReg(0x2D, &st, 1) && (st & 0x80)) hecho = true;
    else delayMicroseconds(100);
  }
  imuPut(0x0A, 0x00);  // CTRL_CMD_ACK
  for (int k = 0; k < 50; k++) {
    if (imuReg(0x2D, &st, 1) && !(st & 0x80)) break;
    delayMicroseconds(100);
  }
  return hecho;
}

// The FIFO samples, each with its instant (the last one is now):
// with the screen off and on battery the loop only wakes every 200 ms, and
// reading only the current value lost almost every step.
void handleShake(uint32_t now) {
  static uint32_t last = 0, lastLog = 0, lastT = 0;
  if (!imuOk || !imuFifoOk || now - last < 50) return;
  last = now;
  uint8_t c[2];
  if (!imuReg(0x15, c, 2)) return;  // FIFO_SMPL_CNT and FIFO_STATUS[1:0]: 2-byte words
  uint16_t n = (uint16_t)(((c[1] & 0x03) << 8) | c[0]) * 2 / 6;
  if (!n) return;
  if (n > 128) n = 128;  // no more fit: it would be a bad read
  bool leido = imuCtrl9(0x05);  // CTRL_CMD_REQ_FIFO: read mode (meanwhile, no samples come in)
  uint8_t ev = 0;
  float gx = 0, gy = 0, gz = 0;
  uint8_t buf[30];
  for (uint16_t i = 0; leido && i < n;) {
    uint8_t k = n - i > 5 ? 5 : (uint8_t)(n - i);
    if (!imuReg(0x17, buf, k * 6)) break;  // FIFO_DATA
    for (uint8_t j = 0; j < k; j++, i++) {
      const uint8_t *b = buf + j * 6;
      gx = (int16_t)(b[0] | b[1] << 8) / IMU_LSB_PER_G;
      gy = (int16_t)(b[2] | b[3] << 8) / IMU_LSB_PER_G;
      gz = (int16_t)(b[4] | b[5] << 8) / IMU_LSB_PER_G;
      uint32_t t = now - (uint32_t)(n - 1 - i) * IMU_SAMPLE_MS;
      if ((int32_t)(t - lastT) <= 0) t = lastT + 1;  // without going back between batches
      lastT = t;
      ev |= shaker.feed(gx, gy, gz, t);
      stepper.feed(sqrtf(gx * gx + gy * gy + gz * gz), t);
    }
  }
  imuPut(0x14, imuFifoCtrl);  // out of read mode: samples come in again
  if (!leido || (gx == 0 && gy == 0 && gz == 0)) return;
  if (gImuLog && (ev || now - lastLog >= 200)) {
    lastLog = now;
    Serial.printf("imu |a|=%.2f x=%.2f y=%.2f z=%.2f ev=%u\n", sqrtf(gx * gx + gy * gy + gz * gz), gx, gy, gz, ev);
  }
  orientation(gy, gz, now);
  if (!ev || screenOff || pet.awaitingStarter() || pet.ceremony) return;
  if (galleryOpen || farmOpen || hubOpen || chOpen || gymsOpen || funOpen || linkOpen || friendsOpen || pgoOpen || shopOpen || cardOpen || kbOpen || clockOpen || wifiPortalActive()) return;
  wakeUI();
  if (pet.isEgg()) {
    if (!pet.vacant && (ev & SHAKE_SOFT)) {
      pet.eggTap();
      sfxPlay(SFX_TAP);
    }
  } else if ((ev & SHAKE_HARD) && !pet.sleeping) {
    if (!timeLeft(dizzyUntil)) sfxPlay(SFX_DENY);
    dizzyUntil = now + DIZZY_MS;
  }
}

void openClock();  // prototype (CLOCK console)

// face down for 1.5 s: the screen turns off and it sleeps (like the PWR button); turning it
// over turns it on. Tilted sideways more than ~25 degrees for 0.6 s: the pet goes
// towards the lower side, once (it doesn't go again until it's level).
// On this board the x axis runs from the bottom to the top of the screen (standing on its stand
// it reads x ~ 0.75) and y from left to right: the side is y.
void orientation(float gy, float gz, uint32_t now) {
  static uint32_t downSince = 0, tiltSince = 0, tiltWalkUntil = 0;
  static bool tiltDone = false;
  bool bocaAbajo = gz * faceUpSign < -0.75f;
  if (bocaAbajo) {
    if (!downSince) downSince = now;
    if (now - downSince > 1500 && !screenOff) {
      screenOff = true;
      faceDownOff = true;
      pet.screenNap(true);
    }
  } else {
    downSince = 0;
    if (faceDownOff && gz * faceUpSign > 0.3f) {  // face up again
      faceDownOff = false;
      if (screenOff) {
        screenOff = false;
        pet.screenNap(false);
        wakeUI();
      }
    }
  }
  bool inclinada = fabsf(gy) > 0.42f && gz * faceUpSign > 0.2f;
  if (tiltWalkUntil && (int32_t)(now - tiltWalkUntil) > 0) {  // the downhill run is over
    tiltWalkUntil = 0;
    if (!dragOn && walkSpeed > 30.0f) walkSpeed = 30.0f;
  }
  if (!inclinada || screenOff || dragOn || !mainScreenFree() || pet.isEgg() || pet.sleeping || pet.ceremony) {
    tiltSince = 0;
    if (!inclinada) tiltDone = false;
    return;
  }
  if (tiltDone) return;
  if (!tiltSince) tiltSince = now;
  if (now - tiltSince < 600) return;
  tiltDone = true;
  walkSpeed = 60.0f;
  beh.mode = 1;
  // tilted to the right, the top ends up towards the left: y < 0
  beh.targetX = (gy * TILT_SIGN < 0) ? 386 : 80;
  beh.until = now + 3000;
  tiltWalkUntil = now + 3000;
}

void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;
  if (sdSerialCommand(line)) return;

  if (line == "HATCH") {
    pet.eggTap(); pet.eggTap(); pet.eggTap();
    Serial.println("DONE");
  } else if (line.startsWith("SPEC ")) {
    int n = line.substring(5).toInt();
    if (n >= 1 && n <= DEX_COUNT) {
      pet.prevSpeciesId = pet.speciesId;
      pet.speciesId = n;
      Serial.printf("species #%d %s\n", n, DEX_TBL[n].name);
    }
    Serial.println("DONE");
  } else if (line.startsWith("LVL ")) {
    uint32_t a = ageForLevel(pet.speciesId, pet.evoCount, (uint16_t)line.substring(4).toInt());
    if (a != UINT32_MAX) pet.ageMinutes = a;  // the first age with that level
    Serial.println("DONE");
  } else if (line.startsWith("TIME ")) {
    uint32_t e = (uint32_t)line.substring(5).toInt();
    rtcSetEpoch(e);
    pet.setClock(e);
    clockSure();
    Serial.printf("rtc=%u\n", rtcEpoch());
    Serial.println("DONE");
  } else if (line.startsWith("RTCSET ")) {  // RTC only (simulating power-offs in tests)
    rtcSetEpoch((uint32_t)line.substring(7).toInt());
    Serial.printf("rtc=%u\n", rtcEpoch());
    Serial.println("DONE");
  } else if (line == "TIME") {
    Serial.printf("rtc=%u\n", rtcEpoch());
    Serial.println("DONE");
  } else if (line.startsWith("LANG ")) {  // language n (Lang order) in RAM only, for screenshots
    int n = line.substring(5).toInt();
    if (n >= 0 && n < LANG_COUNT) {
      gLang = (Lang)n;
      applyLangFont();
    }
    Serial.printf("lang=%u\n", (unsigned)gLang);
    Serial.println("DONE");
  } else if (line == "GAL") {
    galleryOpen = !galleryOpen;
    galleryRegion = 0;
    galleryGrid = false;
    galleryPage = 0;
    galleryDetail = 0;
    galleryDirty = true;
    if (!galleryOpen) galleryPmd.unload();
    Serial.println("DONE");
  } else if (line == "SICK") {  // makes the current one sick / cures it (medicine tests)
    pet.sick = !pet.sick;
    pet.sickMinutes = 0;
    Serial.printf("sick=%d\n", pet.sick);
    Serial.println("DONE");
  } else if (line.startsWith("TAP ")) {  // a tap at x y (tests, like a finger)
    int sp = line.indexOf(' ', 4);
    if (sp > 0) onTap(line.substring(4, sp).toInt(), line.substring(sp + 1).toInt());
    Serial.println("DONE");
  } else if (line.startsWith("SWIPE ")) {  // swipe: 1 right, -1 left (tests)
    onSwipe(line.substring(6).toInt() > 0 ? 1 : -1);
    Serial.println("DONE");
  } else if (line.startsWith("MISTAKES ")) {  // sets the care mistakes (maintenance)
    pet.dbgSetMistakes((uint8_t)constrain(line.substring(9).toInt(), 0, 255));
    Serial.printf("mistakes=%u\n", pet.careMistakes);
    Serial.println("DONE");
  } else if (line.startsWith("BOND ")) {  // sets the bond (maintenance)
    pet.dbgSetBond((uint8_t)constrain(line.substring(5).toInt(), 0, 100));
    Serial.printf("bond=%u\n", pet.bond);
    Serial.println("DONE");
  } else if (line.startsWith("NEEDS ")) {  // NEEDS food mood energy cleanliness (tests)
    char *p = (char *)line.c_str() + 6;
    long v[4];
    for (int i = 0; i < 4; i++) v[i] = strtol(p, &p, 10);
    pet.dbgNeeds(v[0], v[1], v[2], v[3]);
    Serial.println("DONE");
  } else if (line == "IDLE10") {  // as if nobody had touched it for 10 min (self-care test)
    lastInteract = lastUserAt = millis() - 10UL * 60 * 1000 - 1000;
    Serial.println("DONE");
  } else if (line == "HEAL") {  // everything to max: healthy, clean, no poops (maintenance)
    pet.dbgHeal();
    Serial.println("DONE");
  } else if (line.startsWith("PTS ")) {  // adds (or subtracts) points by hand
    pet.addPoints(line.substring(4).toInt());
    Serial.printf("points=%ld\n", (long)pet.points);
    Serial.println("DONE");
  } else if (line == "SYNC") {  // syncs chess now
    syncRequested = true;
    Serial.println("DONE");
  } else if (line == "WIFI") {
    Serial.printf("wifi=%d sday=%u today=%u points=%ld\n", wifiHasCreds(), chessSyncDay(),
                  rtcEpoch() / 86400, (long)pet.points);
    Serial.println("DONE");
  } else if (line == "SHOP") {
    if (shopOpen) closeShop(); else openShop(0);
    Serial.println("DONE");
  } else if (line.startsWith("SHOPPG ")) {  // shop on page n (tests)
    openShop(line.substring(7).toInt());
    Serial.println("DONE");
  } else if (line == "CLOCK") {  // settings (tests)
    statsOpen = false;
    if (clockOpen) clockOpen = false; else openClock();
    Serial.println("DONE");
  } else if (line == "STATSPG") {  // statistics (tests)
    openClock();
    statsOpen = true;
    Serial.println("DONE");
  } else if (line.startsWith("ACCTEST ")) {  // see an accessory worn without buying it (RAM only)
    pet.accWorn = (uint8_t)line.substring(8).toInt();
    Serial.println("DONE");
  } else if (line == "WX") {  // current weather and ask for a new one
    Weather w = weatherNow();
    Serial.printf("wx valid=%d kind=%u %dC sun=%d-%d phase=%u mcp=%d online=%d usb=%d\n", w.valid, w.kind,
                  w.tempC, w.sunriseMin, w.sunsetMin, gPhase, mcpConfigured(), mcpOnline(), usbPresent());
    weatherRefresh();
    Serial.println("DONE");
  } else if (line.startsWith("WXSET ")) {  // force the weather to see it (-1 = the real one)
    gWxForce = line.substring(6).toInt();
    Serial.println("DONE");
  } else if (line.startsWith("PHASE ")) {  // force 0 day, 1 dawn/dusk, 2 night (-1 = real)
    gPhaseForce = line.substring(6).toInt();
    Serial.println("DONE");
  } else if (line.startsWith("BDAY ")) {  // the owner's birthday: BDAY month day (BDAY 0 0 = none)
    int sp = line.indexOf(' ', 5);
    int m = line.substring(5, sp).toInt(), d = sp > 0 ? line.substring(sp + 1).toInt() : 0;
    if (m < 0 || m > 12 || d < 0 || d > 31) m = d = 0;
    gBdayM = m;
    gBdayD = d;
    Preferences f;
    f.begin("fest", false);
    f.putUChar("bm", gBdayM);
    f.putUChar("bd", gBdayD);
    f.end();
    Serial.printf("bday=%u/%u\n", gBdayM, gBdayD);
    Serial.println("DONE");
  } else if (line.startsWith("SEASON ")) {  // see a season: SEASON n (-1 = today's)
    gSeasonForce = line.substring(7).toInt();
    if (gSeasonForce > 3) gSeasonForce = -1;
    Serial.println("DONE");
  } else if (line.startsWith("HOLI ")) {  // see a holiday: HOLI n (-1 = today's)
    gHolForce = line.substring(5).toInt();
    if (gHolForce >= HOL_COUNT) gHolForce = -1;
    Serial.printf("holiday=%d\n", gHolForce);
    Serial.println("DONE");
  } else if (line.startsWith("REGTEST ")) {  // just the region-complete banner (no reward)
    pet.dbgRegionBanner(line.substring(8).toInt());
    Serial.println("DONE");
  } else if (line == "SHOT" || line.startsWith("SHOT START")) {  // captura de pantalla: "SHOT w h\n" + w*h*2 bytes RGB565 (para revisar en el PC)
    if (line.startsWith("SHOT START")) {  // SHOT START [ASK]: la eleccion de inicial, sin tocar la partida
      bool antes = starterAskRestore;
      starterAskRestore = line.endsWith("ASK");
      renderStarterSelect();
      starterAskRestore = antes;
    } else {
      render();  // un frame fresco en el lienzo
    }
    uint16_t *fb = gfx->getFramebuffer();
    Serial.setTxTimeoutMs(500);  // here we do wait for the PC (otherwise pieces are lost)
    Serial.printf("SHOT %d %d\n", LCD_WIDTH, LCD_HEIGHT);
    Serial.flush();
    const uint8_t *b = (const uint8_t *)fb;
    size_t n = (size_t)LCD_WIDTH * LCD_HEIGHT * 2;
    uint32_t avance = millis();
    for (size_t i = 0; i < n;) {
      size_t w = Serial.write(b + i, n - i < 512 ? n - i : 512);
      if (w) avance = millis();
      else if (millis() - avance > 3000) break;  // the PC stopped reading (disconnected): don't hang the game
      else delay(2);  // buffer full: retry the same piece
      i += w;
    }
    Serial.flush();
    Serial.setTxTimeoutMs(0);
    Serial.println("DONE");
  } else if (line.startsWith("MCPURL ")) {  // MCP endpoint without going through the portal (tests; "-" deletes it)
    String u = line.substring(7);
    u.trim();
    Preferences w;
    w.begin("wifi", false);
    if (u == "-") w.remove("mcp");
    else w.putString("mcp", u);
    w.end();
    Serial.println("DONE");
  } else if (line == "BACKUP") {  // backup now
    pet.flushSave();
    Serial.printf("backup %s\n", backupSave(pet.lastSeenEpoch) ? "ok" : "FAILED");
    Serial.println("DONE");
  } else if (line == "BKINFO") {
    uint32_t e = 0;
    bool hay = backupInfo(e);
    Serial.printf("backup=%d time=%lu\n", hay, (unsigned long)e);
    Serial.println("DONE");
  } else if (line.startsWith("SPORT ")) {  // opens training event n: no reward or tiredness (tests)
    int n = line.substring(6).toInt();
    if (n >= 0 && n < EV_COUNT) sportsPractice(n);
    else if (chOpen) sportsSwipe(1);
    Serial.println("DONE");
  } else if (line.startsWith("LUCK ")) {  // LUCK 0/1/2: today "none / played / won" at chess; LUCK -1 leaves what was there
    static uint16_t d0, w0;
    static bool guardado = false;
    int n = line.substring(5).toInt();
    if (n < 0) {
      if (guardado) { pet.chessDay = d0; pet.chessWinDay = w0; guardado = false; }
    } else {
      if (!guardado) { d0 = pet.chessDay; w0 = pet.chessWinDay; guardado = true; }
      pet.chessDay = n >= 1 ? pet.dayNow() : 0;
      pet.chessWinDay = n >= 2 ? pet.dayNow() : 0;
    }
    Serial.printf("luck=%u\n", pet.chessLuck());
    Serial.println("DONE");
  } else if (line.startsWith("BKFARM")) {  // BKFARM: who is in the SD backup; BKFARM 1: to the farm
    PetRec r;
    if (!backupPetRec(r, pet.lastSeenEpoch)) {
      Serial.println("backup: can't be read");
    } else {
      Serial.printf("backup: dex=%d lv=%u age=%lu min genes=%u/%u/%u tr=%u/%u/%u bond=%u medals=0x%X shiny=%u nick=%s\n",
                    r.speciesId, levelOf(r.speciesId, r.ver >= 4 ? r.evoCount : 0, r.ageMinutes), (unsigned long)r.ageMinutes, r.geneAtk, r.geneDef,
                    r.geneSpe, r.trAtk, r.trDef, r.trSpe, r.bond, r.medals, r.shiny, r.nick);
      if (line.endsWith(" 1")) {
        bool ya = pet.speciesId == r.speciesId;
        for (int i = 0; i < farmCount() && !ya; i++) ya = farmAt(i).speciesId == r.speciesId;
        if (ya) Serial.println("there's already one of that species (companion or farm): nothing is touched");
        else Serial.printf("to the farm: %s\n", farmPut(pet, r) ? "ok" : "ERROR");
      }
    }
    Serial.println("DONE");
  } else if (line == "HKCLEAR") {  // clears today's hockey minutes (tests; points already given stay)
    pet.hockeyMin = 0;
    pet.hockeyPts = 0;
    Serial.println("DONE");
  } else if (line == "WEEKFX") {  // the weekly summary banner, again (tests)
    pet.ptReport = true;
    Serial.println("DONE");
  } else if (line == "FARMUNDO") {  // undoes the last fruit given to one on the farm (tests)
    Serial.printf("farm undone=%d\n", farmUndoFruit());
    Serial.println("DONE");
  } else if (line.startsWith("FAV ")) {  // FAV n: sets or removes the heart for species n (tests)
    int n = line.substring(4).toInt();
    bool ok = n >= 1 && n <= PET_DEX_MAX;  // before turning it into int16_t
    if (ok) pet.setFav(n, !pet.isFav(n));
    farmDirty = true;  // the farm grid paints it now
    Serial.printf("fav %d=%d\n", n, ok && pet.isFav(n));
    Serial.println("DONE");
  } else if (line.startsWith("GRASSFX ")) {  // GRASSFX s: the grass tuft shows for s seconds (visual only)
    grassFxUntil = millis() + line.substring(8).toInt() * 1000UL;
    Serial.println("DONE");
  } else if (line.startsWith("BAG ")) {  // BAG i n: leaves n of item i in the bag (tests)
    int i = line.substring(4).toInt(), sp = line.indexOf(' ', 4);
    if (sp > 0 && i >= 0 && i < ITEM_COUNT) pet.bag[i] = (uint16_t)line.substring(sp + 1).toInt();
    Serial.println("DONE");
  } else if (line.startsWith("AWAY ")) {  // AWAY s: the companion "on an expedition" for s seconds (banner); 0 removes it
    long s = line.substring(5).toInt();
    pet.questEnd = s > 0 ? pet.lastSeenEpoch + s : 0;
    pet.questDex = pet.speciesId;
    Serial.println("DONE");
  } else if (line.startsWith("FUN ")) {  // FUN a: leisure activity a, as a test (no points or rewards, 600x); -1 exits
    funPractice(line.substring(4).toInt());
    Serial.println("DONE");
  } else if (line.startsWith("GYM ")) {  // GYM r k: card of gym k (8 = league) in region r, as a test
    int r = line.substring(4).toInt(), sp = line.indexOf(' ', 4);
    if (sp > 0) gymsPractice((uint8_t)r, (uint8_t)line.substring(sp + 1).toInt());
    Serial.println("DONE");
  } else if (line.startsWith("MEGA ")) {  // looks mega evolved for n seconds (0 = no longer), without using a stone (tests)
    long s = line.substring(5).toInt();
    pet.megaUntil = s > 0 && pet.lastSeenEpoch ? pet.lastSeenEpoch + s : 0;
    Serial.printf("mega=%d until=%lu\n", pet.isMega(), (unsigned long)pet.megaUntil);
    Serial.println("DONE");
  } else if (line.startsWith("SHOTNAME")) {  // screenshots: SHOTNAME Ash = that name on screen; SHOTNAME = the real ones
    String n = line.substring(8);
    n.trim();
    strncpy(shotName, n.c_str(), sizeof(shotName) - 1);
    shotName[sizeof(shotName) - 1] = 0;
    Serial.printf("shotname=%s\n", shotName);
    Serial.println("DONE");
  } else if (line.startsWith("FRIENDTEST")) {  // FRIENDTEST 1/0: games with a friend without effects (RAM only)
    friendSetTest(line.substring(10).toInt() != 0);
    Serial.printf("friendtest=%d\n", friendTestMode());
    Serial.println("DONE");
  } else if (line.startsWith("GUEST ")) {
    consoleGuest(line.substring(6));
  } else if (line.startsWith("MAIL")) {  // correo con amigos lejos (mailbox.h): pruebas
    consoleMail(line.substring(4));
  } else if (line.startsWith("PGO")) {  // Pokemon GO Plus (pgp.h, pgo_ui.ino)
    consolePgo(line.substring(3));
  } else if (line.startsWith("LINK")) {  // Meet without the page (tests with two boards; see link.h)
    consoleLink(line.substring(4));
  } else if (line == "VISIT") {  // have someone from the farm come now (tests)
    nextVisit = millis();
    Serial.println("DONE");
  } else if (line.startsWith("CLOCKAT ")) {  // the clocks show this time: CLOCKAT hh mm (CLOCKAT -1 = the real one)
    int h = line.substring(8).toInt(), sp = line.indexOf(' ', 8);
    int m = sp > 0 ? line.substring(sp + 1).toInt() : 0;
    gClockForce = (h >= 0 && h < 24 && m >= 0 && m < 60) ? (int16_t)(h * 60 + m) : -1;
    Serial.println("DONE");
  } else if (line == "BATHFX") {  // just the bath animation, without cleaning (screenshots)
    startBath(false);
    Serial.println("DONE");
  } else if (line == "WAKE") {  // like a touch: turns on the screen and removes the standby clock (screenshots)
    wakeUI();
    Serial.println("DONE");
  } else if (line == "SAY") {  // have it say something now (tests)
    nextBubble = millis();
    Serial.println("DONE");
  } else if (line == "ALBUM") {  // opens the farm on the album (tests)
    openFarm();
    albumOpen = true;
    albumPage = 0;
    Serial.println("DONE");
  } else if (line.startsWith("CARD ")) {  // opens the card on page n (tests; -1 closes it)
    int n = line.substring(5).toInt();
    cardOpen = n >= 0 && n < CARD_PAGES;
    if (cardOpen) cardPage = n;
    Serial.println("DONE");
  } else if (line == "STEPS") {
    Serial.printf("steps today=%lu points given=%u detected=%lu\n", (unsigned long)pet.stepsToday, pet.stepPts,
                  (unsigned long)stepper.total);
    Serial.println("DONE");
  } else if (line.startsWith("ACT ")) {  // have it do one of its own activities now (tests)
    forceAct = line.substring(4).toInt();
    beh.until = 0;
    Serial.println("DONE");
  } else if (line == "BATH") {  // bath (tests)
    startBath(true);
    Serial.println("DONE");
  } else if (line.startsWith("REACT ")) {  // see a reaction to a gesture without touching (tests)
    int n = line.substring(6).toInt();
    if (n == 1) react(PMD_NOD, 3000, T(S_SAY_HEAD));
    else if (n == 2) react(REACT_BOUNCE, 3000, T(S_SAY_BELLY));
    else if (n == 3) react(REACT_BOUNCE, 3000, T(S_SAY_TICKLE));
    else if (n == 4) react(PMD_HURT, 3000, T(S_SAY_ANNOYED));
    else if (n == 5) react(REACT_SPIN, 3000, T(S_SAY_SPIN));
    Serial.println("DONE");
  } else if (line.startsWith("FXTEST ")) {  // see a celebration without it really happening (tests)
    int n = line.substring(7).toInt();
    if (n == 1) {  // level up
      levelUpShow = pet.level() + 1;
      levelUpUntil = millis() + 3000;
    } else if (n == 2) {  // harvest
      char p1[16];
      snprintf(p1, sizeof(p1), T(S_HARVEST_PTS_FMT), 1);
      snprintf(harvestMsg, sizeof(harvestMsg), "%s  %s", p1, T(ITEM_NAME[ITEM_CANDY]));
      harvestUntil = millis() + 6000;
    }
    Serial.println("DONE");
  } else if (line == "LIGHT") {  // sleep / wake (tests)
    pet.toggleLight();
    Serial.println("DONE");
  } else if (line == "IMULOG") {
    gImuLog = !gImuLog;
    Serial.printf("imu=%d imulog=%d\n", imuOk, gImuLog);
    Serial.println("DONE");
  } else if (line == "TOUCHLOG") {
    gTouchLog = !gTouchLog;
    Serial.printf("touchlog=%d\n", gTouchLog);
    Serial.println("DONE");
  } else if (line == "FARM") {  // opens/closes the farm
    if (farmOpen) closeFarm(); else openFarm();
    Serial.printf("farm=%d\n", farmCount());
    Serial.println("DONE");
  } else if (line.startsWith("DEXSHOW ")) {  // pokedex card of a species (tests; with DEXALL)
    int16_t d = line.substring(8).toInt();
    if (d >= 1 && d <= DEX_COUNT) {
      galleryOpen = true;
      galleryRegion = regionOf(d);
      galleryGrid = true;
      galleryPage = (d - REGIONS[galleryRegion].first) / 16;
      galleryDetail = d;
      galleryPmd.load(d, false);
      galleryDirty = true;
    }
    Serial.println("DONE");
  } else if (line.startsWith("REGPAGE ")) {  // pokedex on a region's cover (tests)
    int r = line.substring(8).toInt();
    if (r >= 0 && r < REGION_COUNT) {
      galleryOpen = true;
      galleryRegion = r;
      galleryGrid = false;
      galleryPage = 0;
      galleryDetail = 0;
      galleryDirty = true;
    }
    Serial.println("DONE");
  } else if (line == "DEXALL") {  // see the whole pokedex without registering it (tests)
    galleryShowAll = !galleryShowAll;
    galleryDirty = true;
    Serial.printf("dexall=%d\n", galleryShowAll);
    Serial.println("DONE");
  } else if (line == "EGGS") {
    // simulates 20 egg rolls (doesn't change the game state)
    for (int i = 0; i < 20; i++) {
      int16_t d = pet.pickEggSpecies();
      Serial.printf("%d:%s(r%u) ", d, DEX_TBL[d].name, DEX_TBL[d].rarity);
    }
    Serial.println();
    Serial.println("DONE");
  } else if (line == "SHINY") {  // toggles shiny on the current one (tests)
    pet.shiny = !pet.shiny;
    Serial.printf("shiny=%d\n", pet.shiny);
    Serial.println("DONE");
  } else if (line.startsWith("NICK ")) {
    pet.rename(line.substring(5).c_str());
    Serial.printf("nick=%s\n", pet.nick);
    Serial.println("DONE");
  } else if (line == "CAREDAY") {  // simulates a new day of care (tests)
    pet.setClock(pet.lastSeenEpoch + 86400);
    pet.caress();
    Serial.printf("streak=%u bond=%u medals=0x%X\n", pet.streak, pet.bond, pet.medals);
    Serial.println("DONE");
  } else if (line == "BYE") {
    farewellToFarm();
    Serial.println("DONE");
  } else if (line == "RUN") {
    pet.startRunaway();
    Serial.println("DONE");
  } else if (line == "BEEP") {
    sfxPlay(SFX_HATCH);  // audio test
    Serial.println("DONE");
  } else if (line == "ABANDON") {
    pet.dbgRunawayReady();  // forces the "ready to run away" state (button test)
    Serial.println("DONE");
  } else if (line == "WIPE") {
    pet.factoryReset();     // erases NVS and reboots -> new game (starter choice)
    Serial.println("DONE");
    delay(100);
    ESP.restart();
  } else if (line == "REG") {
    Serial.printf("pokedex %u/%d:", pet.registeredCount(), DEX_COUNT);
    for (int i = 1; i <= DEX_COUNT; i++)
      if (pet.isRegistered(i)) Serial.printf(" %d", i);
    Serial.println();
    Serial.println("DONE");
  } else if (line.startsWith("VOICE ")) {  // VOICE <friend hex> <n>: plays that recording (voice.h)
    int sp = line.indexOf(' ', 6);
    uint64_t pid = (uint64_t)strtoul(line.substring(6, sp > 0 ? sp : line.length()).c_str(), nullptr, 16) << 32;
    int clip = sp > 0 ? line.substring(sp + 1).toInt() : 0;
    uint32_t n;
    int16_t *pcm = sdLoadVoice(pid, clip, n);
    bool ok = pcm && voicePlay(pcm, n);
    if (pcm && !ok) free(pcm);
    Serial.printf("voice: %s (%lu ms)\n", !pcm ? "none" : ok ? "playing" : "can't play right now",
                  (unsigned long)(n / (VOICE_RATE / 1000)));
    Serial.println("DONE");
  } else if (line == "POWER") {  // charging and last boots (why it shut down / rebooted)
    powerReport();
    Serial.println("DONE");
  } else if (line == "HEALTH") {
    Serial.printf("up=%lus heap=%u min=%u sd=%d mon=%d",
                  (unsigned long)(millis() / 1000), ESP.getFreeHeap(),
                  ESP.getMinFreeHeap(), sdReady, pmd.loaded || mon.loaded);
    printMemHealth();
    Serial.println("DONE");
  } else if (line == "STATS") {
    Serial.printf("spec=%d lv=%u food=%u joy=%u ene=%u hyg=%u mistakes=%u sd=%d mon=%d bat=%d usb=%d rtc=%u\n",
                  pet.speciesId, pet.level(), pet.fullness, pet.joy, pet.energy,
                  pet.hygiene, pet.careMistakes, sdReady, mon.loaded,
                  batPercent(), usbPresent(), rtcEpoch());
    Serial.printf("weight=%u str=%u def=%u spd=%u genes=%u/%u/%u tr=%u/%u/%u\n",
                  pet.weight, pet.atkStat(), pet.defStat(), pet.speStat(),
                  pet.geneAtk, pet.geneDef, pet.geneSpe,
                  pet.trAtk, pet.trDef, pet.trSpe);
    Serial.printf("beh x=%d act=%u mode=%u walk=%.0f slp=%d idle=%lus user=%lus\n", (int)beh.x, beh.activity,
                  beh.mode, walkSpeed, pet.sleeping, (unsigned long)(idleSince(millis(), lastInteract) / 1000),
                  (unsigned long)(idleSince(millis(), lastUserAt) / 1000));
    Serial.printf("shiny=%d streak=%u/%u bond=%u medals=0x%X(%u) nick=%s\n",
                  pet.shiny, pet.streak, pet.bestStreak, pet.bond, pet.medals,
                  pet.totalMedals, pet.nick);
    Serial.println("DONE");
  }
}

// PGO ON | OFF | STATUS | DEV n | IDLE s (0 = 5 min) | CATCH 0/1 | SPIN 0/1 | LED 0/1 | PAGE | EV caught|spun|fled|bag|box|balls|hi|off
// EV acts as if it came from the phone: it really counts (today's points and items, with their caps)
void consolePgo(String a) {
  a.trim();
  a.toUpperCase();
  char st[160];
  if (a == "ON" || a == "OFF") {
    pgpSetEnabled(a == "ON");
  } else if (a.startsWith("DEV")) {
    int n = pgpDeviceCount();
    for (int i = 0; i < n; i++)
      Serial.printf("  %d %s (as \"%s\")%s\n", i, pgpDeviceName(i), pgpDeviceAdvName(i), i == pgpDevice() ? " *" : "");
    a = a.substring(3);
    a.trim();
    if (a.length()) pgpSetDevice(a.toInt());
  } else if (a.startsWith("IDLE")) {
    pgpSetIdleTimeout((uint32_t)a.substring(4).toInt() * 1000UL);
  } else if (a.startsWith("CATCH")) {
    pgpSetAutoCatch(a.substring(5).toInt() != 0);
  } else if (a.startsWith("SPIN")) {
    pgpSetAutoSpin(a.substring(4).toInt() != 0);
  } else if (a.startsWith("LED")) {
    pgpSetLed(a.substring(3).toInt() != 0);
  } else if (a == "PAGE") {
    if (pgoOpen) pgoOpen = false;
    else { hubOpen = true; openPgo(); }
  } else if (a.startsWith("EV")) {
    a = a.substring(2);
    a.trim();
    static const struct { const char *k; uint8_t ev; } EVS[] = {
      { "CAUGHT", PGP_EV_CAUGHT }, { "SPUN", PGP_EV_SPUN }, { "FLED", PGP_EV_FLED }, { "BAG", PGP_EV_BAG_FULL },
      { "BOX", PGP_EV_BOX_FULL }, { "BALLS", PGP_EV_BALLS_EMPTY }, { "HI", PGP_EV_CONNECTED }, { "OFF", PGP_EV_AUTO_OFF } };
    int n = 0;
    for (auto &e : EVS)
      if (a.startsWith(e.k)) {
        int sp = a.indexOf(' ');
        n = sp > 0 ? a.substring(sp + 1).toInt() : 1;
        if (n < 1) n = 1;
        if (n > 200) n = 200;
        for (int i = 0; i < n; i++) pgoInject(e.ev);
        break;
      }
    if (!n) Serial.println("PGO EV caught|spun|fled|bag|box|balls|hi|off [n]");
    Serial.printf("go+: since on %u caught, %u spun, %u fled; today %u/%u points, %u/%u items\n", pet.pgoCatch, pet.pgoSpin,
                  pet.pgoFled, pet.pgoPts, PGO_PTS_MAX, pet.pgoItems, PGO_ITEMS_MAX);
  } else if (a != "STATUS" && a.length()) {
    Serial.println("PGO ON | OFF | STATUS | DEV [n] | IDLE s | CATCH 0/1 | SPIN 0/1 | LED 0/1 | PAGE | EV caught|spun|fled|bag|box|balls|hi|off [n]");
  }
  pgpStatusLine(st, sizeof(st));
  Serial.println(st);
  Serial.println("DONE");
}

// LINK ON [min] / OFF / INFO / PAIRTEST / PING n [bytes] / BIG n / VER [a.b] / FORGET i|ALL / PAGE
// PAIRTEST and VER only change RAM; FORGET really deletes saved friends (only for cleaning up)
void consoleLink(String a) {
  a.trim();
  if (a.startsWith("ON")) {
    int min = a.substring(2).toInt();
    bool ok = linkStart((uint32_t)(min > 0 ? min : 10) * 60000UL);
    Serial.println(ok ? "link: ON" : "link: couldn't start");
  } else if (a == "OFF") {
    if (linkOpen) closeLink();
    else linkStop();
  } else if (a == "INFO") {
    linkInfo();
  } else if (a == "PAIRTEST") {
    Serial.println(linkPairTest() ? "link: pairing (RAM only)..." : "link: no new board nearby");
  } else if (a.startsWith("PING") || a.startsWith("BIG")) {
    bool big = a.startsWith("BIG");
    a = a.substring(big ? 3 : 4);
    a.trim();
    int n = a.toInt(), sp = a.indexOf(' ');
    int len = big ? LINK_BODY_MAX : sp > 0 ? a.substring(sp + 1).toInt() : LINK_PING_MIN;
    if (linkPingTest(n > 0 ? n : 20, len)) return;  // the result (and DONE) comes out when it finishes
    Serial.println("link: no friend answering nearby");
  } else if (a.startsWith("VER")) {
    a = a.substring(3);
    a.trim();
    int dot = a.indexOf('.');
    if (a.length() && dot > 0) linkSetVersion(a.substring(0, dot).toInt(), a.substring(dot + 1).toInt());
    else linkSetVersion(LINK_VER_MAJOR, LINK_VER_MINOR);
    linkInfo();
  } else if (a.startsWith("FORGET")) {
    a = a.substring(6);
    a.trim();
    if (!linkActive()) Serial.println("link: LINK ON first (friends are read on opening)");
    else if (a == "ALL") while (linkFriendCount()) linkForget(0);
    else if (a.length()) Serial.println(linkForget(a.toInt()) ? "link: forgotten" : "link: doesn't exist");
  } else if (a == "PAGE") {
    if (linkOpen) closeLink();
    else { hubOpen = true; openLink(); }
  } else {
    Serial.println("LINK ON [min] | OFF | INFO | PAIRTEST | PING n [bytes] | BIG n | VER [a.b] | FORGET i|ALL | PAGE");
  }
  Serial.println("DONE");
}

// MAIL INFO | SYNC | FAKE v|c|g (visual only: a fake messenger on the main screen) |
// SEND v|c|g i [phrase/item] (for real: to friend i; with FRIENDTEST a gift doesn't leave the bag)
void consoleMail(String a) {
  a.trim();
  if (a == "INFO") {
    mailInfo();
    mailVisitorInfo();
  } else if (a == "SYNC") {
    mailSyncSoon();
    Serial.println("mail: collected on the network's next pass");
  } else if (a.startsWith("FAKE")) {
    MailMsg m;
    char k = a.length() > 5 ? a[5] : 'c';
    m.type = k == 'v' ? MT_VISIT : k == 'g' ? MT_GIFT : MT_CARD;
    linkFriendsLoad();
    m.from = linkFriendCount() ? linkFriendAt(0).pid : 0;
    m.species = 25;
    m.level = 12;
    m.phrase = 1;
    m.sticker = 0;
    m.item = ITEM_CANDY;
    m.qty = 1;
    m.id = esp_random();
    Serial.println(mailFakeArrival(m) ? "mail: test messenger on its way (visual only)" : "mail: full");
    if (m.type == MT_GIFT && !friendTestMode()) Serial.println("mail: WARNING, without FRIENDTEST the test gift does go into the bag");
  } else if (a.startsWith("SEND")) {
    a = a.substring(4);
    a.trim();
    char k = a.length() ? a[0] : 'c';
    int sp = a.indexOf(' '), sp2 = sp > 0 ? a.indexOf(' ', sp + 1) : -1;
    int fi = sp > 0 ? a.substring(sp + 1).toInt() : 0;
    int arg = sp2 > 0 ? a.substring(sp2 + 1).toInt() : 0;
    if (arg < 0) arg = 0;  // negative: m.item outside the bag
    linkFriendsLoad();
    if (fi < 0 || fi >= linkFriendCount() || !mailFriendReady(linkFriendAt(fi).pid)) {
      Serial.println("mail: that friend isn't there or their mailbox isn't known yet");
    } else {
      MailMsg m;
      m.type = k == 'v' ? MT_VISIT : k == 'g' ? MT_GIFT : MT_CARD;
      m.species = pet.isEgg() ? 25 : pet.speciesId;
      m.shiny = pet.shiny;
      m.level = pet.level();
      m.phrase = (uint8_t)(arg % MAIL_PHRASES);
      m.sticker = (uint8_t)(arg % MAIL_STICKERS);
      m.item = (uint8_t)(arg < ITEM_COUNT ? arg : 0);
      m.qty = 1;
      bool deMochila = m.type == MT_GIFT && !friendTestMode();
      if (deMochila && !pet.bag[m.item]) {  // otherwise the gift came out of nowhere (and came back after 14 days)
        Serial.println("mail: that item isn't in the bag (FRIENDTEST 1 to test without using it)");
      } else {
        bool ok = mailSend(linkFriendAt(fi).pid, m);
        if (ok && deMochila) {
          pet.bag[m.item]--;
          pet.markDirty();
          pet.flushSave();
        }
        Serial.println(ok ? "mail: queued (goes out on the network's next pass)" : "mail: queue full");
      }
    }
  } else {
    Serial.println("MAIL INFO | SYNC | FAKE v|c|g | SEND v|c|g friend [phrase|item]");
  }
  Serial.println("DONE");
}

static void printGuestHere(const char *label, const GuestHere &h) {
  Serial.printf("%s on=%u from=%016llx dex=%d shiny=%u level=%u mode=%u invite=%08lx since=%lu end=%u greeted=%u\n",
                label, h.on, (unsigned long long)h.from, h.dex, h.shiny, h.level, h.mode,
                (unsigned long)h.inviteId, (unsigned long)h.since, h.end, h.greeted);
}

void consoleGuest(String a) {
  a.trim();
  uint32_t wall = guestNow();
  int mode, dex, shiny = 0, hours;
  if (a == "INFO") {
    Serial.printf("guest ver=%u wall=%lu offset=%ld lastInviteAt=%lu played=%u playDay=%u declined=%016llx\n",
                  gst.version, (unsigned long)wall, (long)guestTimeOffset, (unsigned long)gst.lastInviteAt,
                  gst.played, gst.playDay, (unsigned long long)guestDeclinedPid);
    Serial.printf("pending id=%08lx to=%016llx mode=%u deadline=%u\n", (unsigned long)gst.pending.id,
                  (unsigned long long)gst.pending.to, gst.pending.mode, gst.pending.deadline);
    printGuestHere("here", gst.here);
    printGuestHere("fake", guestFake);
    const GuestAbroad &v = gst.abroad;
    Serial.printf("abroad on=%u dex=%d shiny=%u host=%016llx mode=%u msg=%08lx start=%lu end=%u arrived=%u needSwap=%u\n",
                  v.on, v.dex, v.shiny, (unsigned long long)v.host, v.mode, (unsigned long)v.msgId,
                  (unsigned long)v.start, v.end, v.arrived, v.needSwap);
    const GuestReport &r = gst.report;
    Serial.printf("report on=%u dex=%d shiny=%u mode=%u start=%lu end=%lu\n",
                  r.on, r.dex, r.shiny, r.mode, (unsigned long)r.start, (unsigned long)r.end);
    for (uint8_t i = 0; i < linkFriendCount(); i++) {
      uint64_t pid = linkFriendAt(i).pid;
      Serial.printf("friend %016llx guestCaps=%d\n", (unsigned long long)pid, mailFriendGuestCaps(pid));
    }
  } else if (sscanf(a.c_str(), "FAKE %d %d %d", &mode, &dex, &shiny) >= 2 &&
             mode >= 0 && mode <= GS_WORK && dex >= 1 && dex <= DEX_COUNT && (shiny == 0 || shiny == 1) && wall) {
    guestStopScene();
    guestFake = GuestHere();
    guestFake.on = 1;
    guestFake.mode = mode;
    guestFake.dex = dex;
    guestFake.shiny = shiny;
    guestFake.level = 1;
    guestFake.from = linkFriendCount() ? linkFriendAt(0).pid : 0;
    guestFake.since = wall;
    guestFake.end = (uint16_t)(guestHour(wall) + 2);
    wakeUI();
    Serial.println("estancia de prueba en casa");
  } else if (sscanf(a.c_str(), "SCENE %d", &mode) == 1 && mode >= 0 && mode <= GS_WORK) {
    wakeUI();
    Serial.println(guestStartScene(mode) ? "escena de estancia" : "hace falta un invitado en la principal");
  } else if (sscanf(a.c_str(), "TIME %d", &hours) == 1) {
    int64_t offset = hours ? (int64_t)guestTimeOffset + (int64_t)hours * 3600 : 0;
    if (offset >= INT32_MIN && offset <= INT32_MAX) guestTimeOffset = (int32_t)offset;
    Serial.printf("estancia: ajuste=%ld s\n", (long)guestTimeOffset);
  } else if (a == "END" && wall) {
    guestEndStays(millis(), wall, pet.lastSeenEpoch, true);
    Serial.println("estancia terminada");
  } else if (sscanf(a.c_str(), "BACK %d", &dex) == 1 && dex >= 1 && dex <= DEX_COUNT) {
    wakeUI();
    guestDebugBack(dex);
    Serial.println("regreso de prueba");
  } else {
    Serial.println("GUEST INFO | FAKE modo dex [shiny] | SCENE 0-2 | TIME +horas | END | BACK dex");
  }
  Serial.println("DONE");
}
