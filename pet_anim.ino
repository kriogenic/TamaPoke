// The creature on screen: bath, PMD sprites, autonomous behaviour,
// emotions, bars and buttons.
// (a TamaPoke.ino tab: Arduino appends it after the main file)

// ---------- bath scene ----------

#define BATH_MS 3800

// bath: shower from above, foam on the head, soap bubbles (transparent,
// with a shine) that rise and sway, a duckling beside it and clean sparkles
void startBathClean() { startBath(true); }  // a real bath (Stack-chan)

// limpiar = false: only the animation (when it washes itself, cleanliness already went up)
void startBath(bool limpiar) {
  if (pet.isEgg() || pet.sleeping || pet.ceremony || bathUntil) return;
  uint32_t now = millis();
  bathUntil = now + BATH_MS;
  bathPending = limpiar;
  for (auto &b : bubbles) {  // positions relative to the creature
    b.x = -80 + random(160);
    b.y = random(140);
    b.r = 5 + random(12);
    b.ph = random(64);
  }
  react(PMD_NOD, BATH_MS - 400, nullptr);  // it lets it happen, contentedly
}

static void drawShine(int x, int y, int r, uint16_t c) {  // 4-point sparkle
  gfx->fillTriangle(x, y - r, x - r / 4 - 1, y, x + r / 4 + 1, y, c);
  gfx->fillTriangle(x, y + r, x - r / 4 - 1, y, x + r / 4 + 1, y, c);
  gfx->fillTriangle(x - r, y, x, y - r / 4 - 1, x, y + r / 4 + 1, c);
  gfx->fillTriangle(x + r, y, x, y - r / 4 - 1, x, y + r / 4 + 1, c);
}

static void drawDuck(int x, int y) {  // rubber duckling
  uint16_t am = C565(0xf8, 0xd0, 0x30);
  gfx->fillEllipse(x, y, 13, 8, am);
  gfx->fillCircle(x + 9, y - 9, 6, am);
  gfx->fillTriangle(x + 14, y - 10, x + 21, y - 8, x + 14, y - 6, C565(0xf0, 0x80, 0x20));
  gfx->fillCircle(x + 10, y - 11, 1, UI_INK);
  gfx->fillTriangle(x - 13, y - 2, x - 19, y - 8, x - 9, y - 4, am);
}

void drawBath() {
  uint32_t now = millis();
  if (!timeLeft(bathUntil)) {
    bathUntil = 0;
    if (bathPending) {
      bathPending = false;
      pet.clean();
      // joy pose on being clean
      if (pmd.has(PMD_POSE)) {
        beh.mode = 2;
        beh.act = PMD_POSE;
        beh.t0 = now;
        beh.until = now + pmdActTotalMs(pmd.acts[PMD_POSE]) * 2;
      }
      showEmote(EMO_SPARK, 1500);
    }
    return;
  }
  uint32_t el = BATH_MS - timeLeft(bathUntil);  // bath time elapsed
  int cx = (int)beh.x, top = gPmdTopY;
  uint16_t agua = C565(0x8c, 0xd0, 0xf8), metal = C565(0xb4, 0xc0, 0xcc);

  // duckling rocking beside it
  drawDuck(cx - 78, PET_GROUND - 8 + (int)(3 * sinf(now / 260.0f)));

  // shower (the first 2.6 seconds): showerhead on top and slanted jets
  if (el < 2600) {
    int hx = cx + 26, hy = top - 64;
    if (hy < 112) hy = 112;
    gfx->fillRect(hx + 24, hy - 26, 5, 26, metal);  // pipe
    gfx->fillRoundRect(hx - 24, hy - 6, 50, 12, 6, metal);
    for (int i = 0; i < 8; i++) gfx->fillCircle(hx - 18 + i * 5, hy + 6, 1, C565(0x60, 0x70, 0x80));
    int largo = PET_GROUND - hy - 10;
    for (int i = 0; i < 20; i++) {
      int y = hy + 10 + (int)((now / 2 + i * 41) % (largo > 20 ? largo : 20));
      int x = hx - 20 + (i * 9) % 42 - (y - hy) / 10;
      gfx->drawFastVLine(x, y, 7, agua);
      gfx->drawFastVLine(x + 1, y + 1, 5, UI_WHITE);
    }
    for (int i = 0; i < 6; i++) {  // splashes on the floor
      int k = (int)((now / 80 + i * 3) % 6);
      gfx->fillCircle(cx - 40 + i * 16, PET_GROUND - 2 - k, 2, agua);
    }
  }

  // foam on the head (from 0.5 s to 3.2 s)
  if (el > 500 && el < 3200) {
    static const int8_t ESPUMA[][3] = { { -20, 4, 10 }, { -8, -2, 13 }, { 6, -4, 14 }, { 19, 2, 11 },
                                        { -14, 12, 9 }, { 12, 11, 10 }, { 0, 8, 12 } };
    for (auto &e : ESPUMA) {
      int r = e[2] + (int)(1.5f * sinf(now / 200.0f + e[0]));
      gfx->fillCircle(cx + e[0], top + e[1], r, UI_WHITE);
      gfx->drawCircle(cx + e[0], top + e[1], r, C565(0xd4, 0xe8, 0xf8));
    }
  }

  // soap bubbles: only the coloured outline, a white shine, and they rise swaying
  if (el > 300 && el < 3500) {
    for (auto &b : bubbles) {
      int sube = (int)((el - 300) / 18) + b.y;
      int by = PET_GROUND - 30 - sube;
      if (by < 112 || by > PET_GROUND) continue;
      int bx = cx + b.x + (int)(7 * sinf(now / 300.0f + b.ph));
      uint16_t c = (b.ph & 1) ? C565(0xa8, 0xd8, 0xf8) : C565(0xe0, 0xc4, 0xf8);
      gfx->drawCircle(bx, by, b.r, c);
      gfx->drawCircle(bx, by, b.r - 1, c);
      gfx->fillCircle(bx - b.r / 3, by - b.r / 3, b.r / 4 + 1, UI_WHITE);
    }
  }

  // clean: sparkles around (the last second)
  if (el > 2800) {
    float f = (el - 2800) / 1000.0f;
    for (int i = 0; i < 6; i++) {
      int x = cx - 60 + (i * 47) % 124, y = top + 10 + (i * 37) % (PET_GROUND - top > 30 ? PET_GROUND - top - 20 : 20);
      int r = (int)(4 + 9 * sinf((f + i * 0.15f) * PI));
      if (r > 2) drawShine(x, y, r, (i & 1) ? UI_WHITE : C565(0xff, 0xe8, 0x70));
    }
  }
}

// ---------- PMD pet: behaviour ----------

uint32_t pmdActTotalMs(const PmdAct &a) {
  uint32_t t = 0;
  for (uint8_t i = 0; i < a.frames; i++) t += a.ms[i];
  return t ? t : 100;
}

uint8_t pmdFrameAt(const PmdAct &a, uint32_t t, bool loop) {
  uint32_t total = pmdActTotalMs(a);
  if (!loop && t >= total) return a.frames - 1;
  t %= total;
  uint8_t i = 0;
  // guard: never more loops than frames, in case a corrupt .bin brings ms[]=0
  // despite the load sanitising (defence in depth)
  for (uint8_t guard = 0; guard < a.frames && t >= a.ms[i]; guard++) {
    t -= a.ms[i];
    i = (i + 1) % a.frames;
  }
  return i;
}

#define PMD_TARGET_PX 136  // height (px) the idle creature is scaled to (integer scale, from 2 to maxS)

// draws an action anchored at its base (centre-x, ground) and returns its scale
// draws an action of a specific PmdMon (m); drawPmdAct uses the global pmd
void drawPmdActM(PmdMon &m, uint8_t actId, int cx, int groundY, uint32_t t, bool loop, bool sil, uint8_t maxS) {
  const PmdAct &a = m.acts[actId];
  if (!a.frames) return;
  // the scale comes from the idle creature's height (without the canvas margin): with the canvas, the ones
  // with a big margin (Mewtwo, Snorlax, Fearow...) came out small. It aims for PMD_TARGET_PX high
  uint8_t sBase = m.idleH ? PMD_TARGET_PX / m.idleH : (m.acts[PMD_IDLE].h ? 170 / m.acts[PMD_IDLE].h : 5);
  if (sBase < 2) sBase = 2;
  if (sBase > maxS) sBase = maxS;
  uint8_t s = sBase;
  while (s > 2 && a.h * s > 250) s--;  // actions with a big frame (attack)
  uint8_t fi = pmdFrameAt(a, t, loop);
  const uint8_t *fr = a.data + (uint32_t)fi * a.w * a.h;
  // anchor by the feet (a.base), not by the canvas height: that way the actions
  // with different padding (Hurt, Eat...) all stay at the same ground height
  int x0 = cx - a.w * s / 2, y0 = groundY - (a.base ? a.base : a.h) * s;
  bool top = false;
  for (int r = 0; r < a.h; r++) {
    const uint8_t *row = fr + r * a.w;
    forRuns(a.w, [&](int c) { return indexedKey(row[c], sil); },
            [&](int c0, int len, int k) {
              if (!top) {  // first row with pixels: the top
                top = true;
                gPmdTopY = y0 + r * s;
                gPmdTopX = x0 + c0 * s + len * s / 2;
              }
              gfx->fillRect(x0 + c0 * s, y0 + r * s, len * s, s, sil ? INK_K : m.pal[k]);
            });
  }
}
void drawPmdAct(uint8_t actId, int cx, int groundY, uint32_t t, bool loop, bool sil, uint8_t maxS) {
  drawPmdActM(pmd, actId, cx, groundY, t, loop, sil, maxS);
}

void showEmote(uint8_t e, uint32_t ms) {
  emote = e;
  emoteUntil = millis() + ms;
}

// "happy" gestures available in this sprite (Hop out: it jumps too
// high; Sit goes separately)
static uint8_t flairPick(uint8_t *pick) {
  static const uint8_t flair[] = { PMD_POSE, PMD_NOD, PMD_BREATH };
  uint8_t n = 0;
  for (uint8_t f : flair)
    if (pmd.has(f)) pick[n++] = f;
  return n;
}

// what the ending activity leaves behind (nap: some energy; playing alone: mood)
static void behEnd(uint32_t now) {
  if (beh.activity == ACT_DOZE) {
    pet.selfRest();
    bubbleText = T(S_SAY_STRETCH);
    bubbleUntil = now + 1800;
  } else if (beh.activity == ACT_BALL) {
    pet.selfPlay();
  }
  ball.on = false;
}

// chooses the next thing it does on its own. The weight of each thing depends on
// how it is (energy, mood, hunger, weight), its personality, the time and the
// weather outside: the lazy one takes naps, the playful one plays ball,
// the glutton goes looking for food, at night it dozes, in the cold it stays still...
void behNext() {
  uint32_t now = millis();
  behEnd(now);
  bool anda = pmd.has(PMD_WALKL) || pmd.has(PMD_WALKR);
  uint8_t gestos[3];
  uint8_t nGestos = flairPick(gestos);
  int w[ACT_COUNT] = { 0 };
  w[ACT_IDLE] = 14;
  w[ACT_LOOK] = anda ? 10 : 0;
  w[ACT_WALK] = anda ? 20 : 0;
  w[ACT_GESTURE] = nGestos ? 14 : 0;
  w[ACT_HOP] = 7;
  w[ACT_BALL] = anda ? 6 : 0;
  w[ACT_DOZE] = 2;
  w[ACT_SIT] = pmd.has(PMD_SIT) ? 4 : 0;
  if (pet.energy < 50) { w[ACT_DOZE] += 10; w[ACT_SIT] += 5; w[ACT_HOP] /= 2; w[ACT_BALL] /= 3; }
  if (pet.energy < 25) { w[ACT_DOZE] += 20; w[ACT_WALK] /= 2; }
  if (pet.joy > 70 && pet.energy >= 40) { w[ACT_HOP] += 6; w[ACT_BALL] += anda ? 6 : 0; }
  if (pet.fullness < 40 && anda) w[ACT_SEEK] += 15;
  switch (pet.nature) {
    case NAT_LAZY: w[ACT_DOZE] += 8; w[ACT_SIT] += 6; w[ACT_WALK] /= 2; break;
    case NAT_PLAYFUL: w[ACT_BALL] += anda ? 10 : 0; w[ACT_HOP] += 6; break;
    case NAT_GLUTTON: if (anda) w[ACT_SEEK] += 6; break;
    case NAT_TIDY: w[ACT_GESTURE] += nGestos ? 6 : 0; break;
    default: w[ACT_IDLE] += 4; break;
  }
  int h = sceneHour();
  if (h >= 21 || h < 6) w[ACT_DOZE] += 8;
  if (pet.weatherFeel() > 0) w[ACT_HOP] += 8;
  if (pet.feelsCold()) { w[ACT_SIT] += 6; w[ACT_BALL] = 0; }
  if (pet.weight > 60) { w[ACT_SIT] += 6; w[ACT_BALL] /= 2; }
  if (vis.on) w[ACT_LOOK] += 20;  // it looks at the one that came
  if (!pmd.has(PMD_SLEEP)) w[ACT_DOZE] = 0;
  int total = 0;
  for (int v : w) total += v;
  int r = random(total > 0 ? total : 1), a = 0;
  while (a < ACT_COUNT - 1 && r >= w[a]) r -= w[a++];
  if (forceAct >= 0 && forceAct < ACT_COUNT) a = forceAct;
  forceAct = -1;

  beh.activity = a;
  beh.t0 = now;
  beh.mode = 0;
  switch (a) {
    case ACT_LOOK:
      beh.until = now + 2600;
      if (!random(3)) showEmote(EMO_QUESTION, 1500);
      break;
    case ACT_WALK:
      beh.mode = 1;
      beh.targetX = 90 + random(287);
      beh.until = now + 15000;
      break;
    case ACT_SEEK:  // goes towards the food button and misses it
      beh.mode = 1;
      beh.targetX = 120 + random(30);
      beh.until = now + 15000;
      showEmote(EMO_QUESTION, 1500);
      break;
    case ACT_GESTURE:
      beh.mode = 2;
      beh.act = gestos[random(nGestos)];
      beh.until = now + pmdActTotalMs(pmd.acts[beh.act]);
      if (!random(3)) showEmote(EMO_HEART, 1500);
      break;
    case ACT_HOP:
      beh.until = now + 1800 + random(1000);
      showEmote(EMO_NOTE, 1800);
      break;
    case ACT_BALL:
      ball.on = true;
      ball.x = beh.x + (random(2) ? 60 : -60);
      ball.vx = 0;
      ball.last = now;
      beh.until = now + 9000 + random(5000);
      showEmote(EMO_EXCLAIM, 1000);
      break;
    case ACT_DOZE:
      beh.until = now + (pet.nature == NAT_LAZY ? 25000 : 15000) + random(15000);
      break;
    case ACT_SIT:
      beh.until = now + 5000 + random(5000);
      if (pet.energy < 30) showEmote(EMO_SWEAT, 2000);
      else if (!random(3)) showEmote(EMO_DOTS, 2000);
      break;
    default:  // ACT_IDLE: sometimes it says how it is with an expression
      beh.until = now + 2000 + random(3000);
      if (!random(3)) showEmote(pet.joy > 70 ? EMO_HEART : pet.hygiene < 40 ? EMO_ANGRY : EMO_NOTE, 1600);
      break;
  }
}

// ball: rolls, slows down, bounces off the sides; the creature goes after it and kicks it
static uint8_t ballStep(uint32_t now) {
  float dt = (now - ball.last) / 1000.0f;
  if (dt > 0.3f) dt = 0.3f;
  ball.last = now;
  ball.x += ball.vx * dt;
  ball.vx *= powf(0.35f, dt);
  if (ball.x < 70) { ball.x = 70; ball.vx = -ball.vx * 0.7f; }
  if (ball.x > 396) { ball.x = 396; ball.vx = -ball.vx * 0.7f; }
  float d = ball.x - beh.x;
  if (fabsf(d) > 36) {
    float step = 55.0f * dt;
    if (step > fabsf(d) - 32) step = fabsf(d) - 32;
    beh.x += d > 0 ? step : -step;
    return d > 0 ? PMD_WALKR : PMD_WALKL;
  }
  if (fabsf(ball.vx) < 25) {  // it's beside it and still: kick
    ball.vx = (d >= 0 ? 1 : -1) * (110 + pet.trAtk + random(80));  // with more stamina, further
    if (!random(3)) showEmote(EMO_NOTE, 900);
  }
  return PMD_IDLE;
}

// expression in a round speech bubble next to the head
void drawEmote(int x, int y, uint32_t now) {
  if (!emote || !timeLeft(emoteUntil)) return;
  if (y < 112) y = 112;
  gfx->fillCircle(x, y, 15, UI_WHITE);
  gfx->drawCircle(x, y, 15, UI_INK);
  gfx->fillCircle(x - 12, y + 16, 3, UI_WHITE);
  gfx->drawCircle(x - 12, y + 16, 3, UI_INK);
  switch (emote) {
    case EMO_HEART: heartShape(x, y - 3, 8, C565(0xe8, 0x40, 0x68)); break;
    case EMO_NOTE:
      gfx->fillCircle(x - 4, y + 5, 4, UI_INK);
      gfx->fillRect(x - 1, y - 9, 2, 14, UI_INK);
      gfx->fillTriangle(x + 1, y - 9, x + 8, y - 5, x + 1, y - 3, UI_INK);
      break;
    case EMO_EXCLAIM:
      gfx->fillRoundRect(x - 2, y - 10, 5, 13, 2, C565(0xe8, 0x50, 0x30));
      gfx->fillCircle(x, y + 8, 3, C565(0xe8, 0x50, 0x30));
      break;
    case EMO_QUESTION:
      gfx->setTextColor(0x4C98);
      setSize(3);
      setCur(x - textW("?", 3) / 2, y - 10);
      printT("?");
      break;
    case EMO_SWEAT:
      gfx->fillCircle(x, y + 3, 6, C565(0x60, 0xb0, 0xf0));
      gfx->fillTriangle(x - 5, y + 1, x + 5, y + 1, x, y - 11, C565(0x60, 0xb0, 0xf0));
      break;
    case EMO_DOTS:
      for (int k = -1; k <= 1; k++) gfx->fillCircle(x + k * 8, y + 1, 2, UI_INK);
      break;
    case EMO_ZZZ: {
      gfx->setTextColor(0x4C98);
      int sube = (int)((now / 120) % 6);
      setSize(2);
      setCur(x - 9, y - 4 - sube);
      printT("z");
      setCur(x + 1, y - 12 - sube / 2);
      printT("z");
      break;
    }
    case EMO_ANGRY: {
      uint16_t c = C565(0xd8, 0x30, 0x30);
      gfx->fillRect(x - 7, y - 7, 5, 2, c); gfx->fillRect(x - 7, y - 7, 2, 5, c);
      gfx->fillRect(x + 3, y - 7, 5, 2, c); gfx->fillRect(x + 6, y - 7, 2, 5, c);
      gfx->fillRect(x - 7, y + 5, 5, 2, c); gfx->fillRect(x - 7, y + 2, 2, 5, c);
      gfx->fillRect(x + 3, y + 5, 5, 2, c); gfx->fillRect(x + 6, y + 2, 2, 5, c);
      break;
    }
    case EMO_SPARK: {
      uint16_t c = C565(0xf0, 0xb8, 0x20);
      gfx->fillTriangle(x, y - 11, x - 3, y, x + 3, y, c);
      gfx->fillTriangle(x, y + 11, x - 3, y, x + 3, y, c);
      gfx->fillTriangle(x - 11, y, x, y - 3, x, y + 3, c);
      gfx->fillTriangle(x + 11, y, x, y - 3, x, y + 3, c);
      break;
    }
    case EMO_FOOD: drawMap(SPR_ICON_FOOD, 16, x - 8, y - 8, 1, false); break;
  }
}

// food in front of the mouth, in bites (3 sizes) and crumbs falling
static void drawFood(int cx, uint32_t now) {
  uint32_t t = now - eatStart;
  if (t >= EAT_ANIM_MS) return;
  int mordisco = (int)(t * 3 / EAT_ANIM_MS);  // 0, 1, 2
  int s = 3 - mordisco;
  const char *const *ic = pet.lastFood == FOOD_CANDY ? SPR_ICON_CANDY : SPR_ICON_FOOD;
  int fx = cx + 34, fy = PET_GROUND - 34;
  drawMap(ic, 16, fx - 8 * s, fy - 8 * s, s, false);
  for (int i = 0; i < 4; i++) {  // crumbs
    int k = (int)((t / 90 + i * 5) % 12);
    gfx->fillRect(fx - 10 + i * 6, fy + k * 2, 3, 3, C565(0xc8, 0x70, 0x40));
  }
}

void drawPetPMD() {
  uint32_t now = millis();

  if (pet.evolving()) {
    drawEvolveFX(now);
    return;
  }
  if (evoPmd.loaded) evoPmd.unload();  // the evolution finished: frees the previous form

  PetMood m = pet.mood();
  uint8_t act;
  bool loop = true;
  bool dizzy = timeLeft(dizzyUntil) > 0 && m != MOOD_SLEEPING;
  if (dizzy) {
    act = pmd.has(PMD_HURT) ? PMD_HURT : PMD_IDLE;
    beh.mode = 0;
  } else if (timeLeft(reactUntil) && m != MOOD_SLEEPING) {  // reacts to a gesture
    if (reactAct == REACT_SPIN) act = ((now / 200) & 1) ? PMD_WALKL : PMD_WALKR;
    else if (reactAct == REACT_BOUNCE) act = PMD_IDLE;
    else act = pmd.has(reactAct) ? reactAct : PMD_IDLE;
    if (!dragOn) beh.mode = 0;
  } else if (m == MOOD_SLEEPING && pmd.has(PMD_SLEEP)) {
    act = PMD_SLEEP;
    beh.mode = 0;
  } else if (m == MOOD_EATING) {
    // each meal its own way: chewing, chewing while hopping, nodding
    // ("mmm, tasty") or sitting down to eat
    beh.mode = 0;
    act = PMD_EAT;
    if (eatStyle == 2 && pmd.has(PMD_NOD)) act = PMD_NOD;
    if (eatStyle == 3 && pmd.has(PMD_SIT)) act = PMD_SIT;
    if (!pmd.has(act)) act = PMD_IDLE;
    beh.t0 = eatStart;
  } else if (m == MOOD_SAD && pmd.has(PMD_HURT)) {
    act = PMD_HURT;
    if (!timeLeft(emoteUntil) && now % 9000 < 40)  // now and then it says it isn't well
      showEmote(pet.sick ? EMO_SWEAT : pet.fullness < 25 ? EMO_FOOD : EMO_DOTS, 2000);
  } else {
    // contento: el planificador decide (idle / paseo / gesto)
    if (!timeLeft(beh.until)) behNext();  // a prueba de la vuelta de millis() (49,7 dias enchufada); 0 = ya
    if (beh.mode != 1) walkLast = 0;  // al volver a caminar no se cuenta el tiempo parado
    if (beh.mode == 1) {
      float d = beh.targetX - beh.x;
      if (fabsf(d) < 4) {
        if (beh.activity == ACT_SEEK) {  // it reached the food: misses it
          beh.activity = ACT_IDLE;
          beh.mode = 0;
          beh.until = now + 2500;
          showEmote(EMO_FOOD, 2500);
        } else {
          behNext();
        }
        act = PMD_IDLE;
      } else {
        // 30 px/s by design (3 px per frame at 10 fps), measuring real time: with fewer frames
        // per second it walks just as fast
        uint32_t dt = walkLast ? now - walkLast : 100;
        uint32_t cap = frameIntervalMs(powerCtx(now)) + 100;  // a bigger gap (another screen in between) isn't a long step
        if (dt > cap) dt = cap;
        walkLast = now;
        // at normal pace, vitality makes it a bit more agile (up to +50%)
        float vel = walkSpeed == 30.0f ? 30.0f * (1.0f + pet.trSpe / 200.0f) : walkSpeed;
        float step = vel * dt / 1000.0f;
        if (step > fabsf(d)) step = fabsf(d);  // a slow frame doesn't overshoot the target
        beh.x += d > 0 ? step : -step;
        act = (d > 0) ? PMD_WALKR : PMD_WALKL;
      }
    } else if (beh.mode == 2) {
      act = beh.act;
      loop = false;
    } else {
      switch (beh.activity) {
        case ACT_LOOK:  // looks to one side and then the other (still)
          act = timeLeft(beh.until) > 1300 ? PMD_WALKL : PMD_WALKR;
          beh.t0 = now;  // fixed frame: it doesn't walk
          break;
        case ACT_BALL: act = ballStep(now); break;
        case ACT_DOZE: act = PMD_SLEEP; break;
        case ACT_SIT: act = PMD_SIT; break;
        default: act = PMD_IDLE; break;
      }
    }
    if (!pmd.has(act)) act = PMD_IDLE;
  }

  // from the cold it shivers now and then (1.5 s out of every 4)
  int tirita = (pet.feelsCold() && !pet.sleeping && now % 4000 < 1500) ? (((now / 70) & 1) ? 2 : -2) : 0;
  bool brinca = (reactAct == REACT_BOUNCE && timeLeft(reactUntil) && m != MOOD_SLEEPING) ||
                (m == MOOD_HAPPY && !timeLeft(reactUntil) && beh.activity == ACT_HOP && beh.mode == 0) ||
                (m == MOOD_EATING && eatStyle == 1);
  int salto = brinca ? (int)((m == MOOD_EATING ? 10 : 22) * fabsf(sinf(now * 0.012f))) : 0;
  drawPmdAct(act, (int)beh.x + tirita, PET_GROUND - salto, now - beh.t0, loop || act == PMD_IDLE, false, 5);
  if (gHoliday == HOL_CHRISTMAS) drawSantaHat(gPmdTopX, gPmdTopY + 8);
  else if (gHoliday == HOL_BIRTHDAY) drawPartyHat(gPmdTopX, gPmdTopY + 8);
  else if (pet.accWorn) drawAccessory(pet.accWorn - 1, gPmdTopX, gPmdTopY + 8);
  if (ball.on && beh.activity == ACT_BALL) drawMap(SPR_ICON_PLAY, 16, (int)ball.x - 16, PET_GROUND - 30, 2, false);
  if (m == MOOD_EATING) drawFood((int)beh.x, now);
  if (beh.activity == ACT_DOZE && m == MOOD_HAPPY && beh.mode == 0 && !timeLeft(reactUntil)) showEmote(EMO_ZZZ, 300);
  drawEmote(gPmdTopX + 40, gPmdTopY - 4, now);
  if (pet.shiny && !pet.sleeping) drawSparkles(gPmdTopX, gPmdTopY, now);
  if (timeLeft(levelUpUntil)) drawLevelUp(gPmdTopX, gPmdTopY, now);
  drawBubble(gPmdTopX, gPmdTopY);
  if (dizzy) drawDizzy(gPmdTopX, gPmdTopY, now);

  if (pet.showHeart()) drawMap(SPR_HEART, 32, (int)beh.x + 50, PET_GROUND - 190, 2, false);
}

// animated sprite from the SD: integer zoom per pixel, frames at their own pace
void drawPetSD() {
  int s = mon.scale;
  int w = mon.w * s, h = mon.h * s;
  int x = CX - w / 2;
  int y = PET_CY - h / 2;

  bool sil = false;
  if (pet.evolving()) {
    sil = (millis() / 300) % 2;
  } else if (pet.mood() == MOOD_HAPPY && (millis() / 500) % 2) {
    y -= 6;  // little hop
  }

  uint16_t fm = mon.frameMs ? mon.frameMs : 100;
  uint16_t fi = pet.sleeping ? 0 : (millis() / fm) % mon.frames;
  const uint8_t *fr = mon.data + (uint32_t)fi * mon.w * mon.h;
  for (int r = 0; r < mon.h; r++) {
    const uint8_t *row = fr + r * mon.w;
    forRuns(mon.w, [&](int c) { return indexedKey(row[c], sil); },
            [&](int c0, int len, int k) { gfx->fillRect(x + c0 * s, y + r * s, len * s, s, sil ? INK_K : mon.pal[k]); });
  }

  // emotes instead of expressions (imported sprites have no anchors)
  if (pet.showHeart()) drawMap(SPR_HEART, 32, x + w - 30, y - 50, 2, false);
  if (timeLeft(dizzyUntil) && !pet.sleeping) drawDizzy(CX, y, millis());
}

// closed eye: erases the 3x4 eye and draws the eyelid
void overlayEye(const Species &sp, int x, int y, int s, int col) {
  gfx->fillRect(x + col * s, y + sp.eyeRow * s, 3 * s, 4 * s, sp.bodyColor);
  gfx->fillRect(x + col * s, y + (sp.eyeRow + 2) * s, 3 * s, s, INK_K);
}

// erases the base smile and paints an open mouth (eating) or a frown (sad)
void overlayMouth(const Species &sp, int x, int y, int s, bool open) {
  int mc = sp.mouthCol, mr = sp.mouthRow;
  gfx->fillRect(x + (mc - 3) * s, y + mr * s, 7 * s, 2 * s, sp.bodyColor);
  if (open) {
    gfx->fillRect(x + (mc - 2) * s, y + mr * s, 5 * s, 2 * s, INK_K);
  } else {
    gfx->fillRect(x + (mc - 2) * s, y + mr * s, 5 * s, s, INK_K);
    gfx->fillRect(x + (mc - 3) * s, y + (mr + 1) * s, s, s, INK_K);
    gfx->fillRect(x + (mc + 3) * s, y + (mr + 1) * s, s, s, INK_K);
  }
}

void drawPoops() {
  for (int i = 0; i < pet.poops; i++) {
    drawMap(SPR_POOP, 32, 36 + i * 46, 244, 2, false);
  }
}

void drawBars() {
  drawBar(78, 318, T(S_BAR_FOOD), pet.fullness);
  drawBar(244, 318, T(S_BAR_JOY), pet.joy);
  drawBar(78, 346, T(S_BAR_ENE), pet.energy);
  drawBar(244, 346, T(S_BAR_HYG), pet.hygiene);
}

// Spacing between the label and its bar in the needs row. It was fixed
// at 48 px, exactly what 4 Latin letters take at scale 2, with no margin. The
// Japanese labels are wider (ごきげん is 4 kana, ~64 px) and went
// into the bar. It's derived from the longest label, with 48 as the floor
// so nothing changes in the Latin languages.
// Needs text size 2 already set, because textW() needs it.
static int barLabelGap() {
  const StrId ids[] = { S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG };
  int ancho = 0;
  for (StrId id : ids) {
    int w = textW(T(id), 2);
    if (w > ancho) ancho = w;
  }
  // below the original threshold it stays EXACTLY 48, so nothing moves in
  // the Latin languages; above it some air is added so the label breathes
  return ancho + 8 < 48 ? 48 : ancho + 8;  // "FOOD" (48 px) was stuck to its bar
}

void drawBar(int x, int y, const char *label, uint8_t val) {
  gfx->setTextColor(inkColor());
  setSize(2);
  setCur(x, y);
  printT(label);
  int gap = barLabelGap();
  // the two columns start at 78 and 244: the first one's bar has to
  // end before the second one's label, and both are painted equally wide
  int bw = 232 - (78 + gap);
  if (bw > 100) bw = 100;   // with Latin labels it comes out 100, as it was
  int bx = x + gap, bh = 15;
  uint16_t fill = (val >= 50) ? UI_BAR_OK : (val >= 25) ? UI_BAR_WARN : UI_BAR_BAD;
  gfx->fillRoundRect(bx, y, bw, bh, 4, UI_TRACK);
  int fw = (bw - 4) * val / 100;
  if (fw > 0) gfx->fillRoundRect(bx + 2, y + 2, fw, bh - 4, 3, fill);
}

void drawButtons() {
  for (int i = 0; i < 4; i++) {
    bool off = (pet.sleeping && i != 2) || (pet.sick && i == 1);  // sleeping only LIGHT; sick doesn't play
    int bx = buttons[i].cx - BTN_HALF, by = buttons[i].cy - BTN_HALF;
    if (!pet.sleeping) gfx->fillRoundRect(bx, by, 2 * BTN_HALF, 2 * BTN_HALF, 14, UI_WHITE);
    gfx->drawRoundRect(bx, by, 2 * BTN_HALF, 2 * BTN_HALF, 14, inkColor());
    if (!off) drawMap(buttons[i].icon, 16, buttons[i].cx - 16, buttons[i].cy - 16, 2, false);
  }
}

const char *eggMsg() {
  switch (pet.eggCracks()) {
    case 0: return T(S_EGG_TOUCH);
    case 1: return T(S_EGG_MOVES);
    default: return T(S_EGG_ALMOST);
  }
}

const char *statusMsg() {
  if (pet.questAway()) return T(S_AWAY);  // on an expedition (fun.ino)
  if (pet.evolving()) return T(S_EVOLVING);
  if (bathUntil) return "Splish splash!";  // universal onomatopoeia
  if (pet.sleeping) return "Zzz...";
  if (pet.eating()) return T(S_EATING);
  if (pet.showHeart()) return T(S_LIKES);
  if (pet.sick) return T(S_SICK);
  if (pet.fullness < 25) return T(S_HUNGRY);
  if (pet.hygiene < 25) return T(S_NEEDS_BATH);
  if (pet.energy < 25) return T(S_EXHAUSTED);
  if (pet.joy < 25) return T(S_SAD);
  if (pet.weight > 60) return T(S_CHUBBY);
  if (pet.shiny && pet.ageMinutes < 15) return T(S_IS_SHINY);
  static char visitMsg[64];
  if (vis.on) {  // someone from the farm came
    snprintf(visitMsg, sizeof(visitMsg), T(S_VISIT_FMT), vis.name);
    return visitMsg;
  }
  if (gHoliday == HOL_BIRTHDAY) {  // with the owner's name (config.h)
    snprintf(visitMsg, sizeof(visitMsg), T(S_HOL_BIRTHDAY), shownName(OWNER_NAME));
    return visitMsg;
  }
  if (gHoliday) return T((StrId)(S_HOL_NEWYEAR + gHoliday - 1));  // holiday: congratulates
  // the weather outside: cold, rain it doesn't like, or the weather it likes
  if (pet.feelsCold()) return T(S_WX_COLD);
  int8_t wf = pet.weatherFeel();
  if (wf < 0) return T(S_WX_HATE_RAIN);
  if (wf > 0) {
    uint8_t b = DEX_TBL[pet.speciesId].biome;
    return T(b == 5 ? S_WX_LIKE_SNOW : b == 2 ? S_WX_LIKE_SUN : S_WX_LIKE_RAIN);
  }
  return T(S_HAPPY);
}

// draws an n x n pixel map scaled; silhouette=true paints it in ink
void drawMap(const char *const *map, int n, int x, int y, int s, bool silhouette) {
  for (int r = 0; r < n; r++) {
    const char *row = map[r];
    forRuns(n, [&](int c) { return charKey(row[c], silhouette); },
            [&](int c0, int len, int k) { gfx->fillRect(x + c0 * s, y + r * s, len * s, s, silhouette ? INK_K : spriteColor((char)k)); });
  }
}
