#include "pet.h"
#include "dex.h"
#include "regions.h"  // each region's ranges (the landscapes aren't used here: the compiler drops them)
#include "audio.h"
#include "mega.h"
#include "fun.h"
#include "pgp_proto.h"  // PGP_EV_*: Pokemon GO Plus

// points book (below, with leisure)
static void ptAdd(uint16_t &v, int32_t n);
static void ptLog(Pet &p, uint8_t src, int32_t n);
#include <string.h>
#include <time.h>

static_assert(PET_DEX_MAX == DEX_COUNT, "PET_DEX_MAX (pet.h) doesn't match DEX_COUNT (dex.h)");
static_assert(PET_DEX_BYTES == DEX_BITMAP_BYTES, "pokedex bitmap misaligned");

// evolution targets of one species at most (Eevee: 8)
#define MAX_EVO_TARGETS 12

// a species' evolution targets: evolvesTo + its branches. Returns how many.
static int evoTargets(int16_t dex, int16_t *out, int max) {
  int n = 0;
  if (dex < 1 || dex > DEX_COUNT || DEX_TBL[dex].evolvesTo == 0) return 0;
  out[n++] = DEX_TBL[dex].evolvesTo;
  for (int i = 0; i < NUM_DEX_BRANCHES && n < max; i++)
    if (DEX_BRANCHES[i].from == dex) out[n++] = DEX_BRANCHES[i].to;
  return n;
}

// targets not already on the farm (there can't be two of the same species)
static int freeTargets(const Pet &p, int16_t dex, int16_t *out) {
  int16_t all[MAX_EVO_TARGETS];
  int nAll = evoTargets(dex, all, MAX_EVO_TARGETS), n = 0;
  for (int i = 0; i < nAll; i++)
    if (!p.inFarm(all[i])) out[n++] = all[i];
  return n;
}

void Pet::begin() {
  prefs.begin("tamapoke", false);
  if (!prefs.getBool("init", false)) {
    prefs.putBool("init", true);
    newEgg();
  } else {
    load();
  }
  lastTick = millis();
}

// device settings kept in the save's namespace (i18n.cpp, audio.cpp, screens.ino); all are stored as u8
static const char *const DEVICE_KEYS[] = { "lang2", "snd", "vol", "bri", "tempf", "h12" };
#define DEVICE_KEYS_N (sizeof(DEVICE_KEYS) / sizeof(DEVICE_KEYS[0]))

bool Pet::eraseSave() {
  uint8_t v[DEVICE_KEYS_N];
  bool has[DEVICE_KEYS_N];
  for (size_t i = 0; i < DEVICE_KEYS_N; i++) {
    has[i] = prefs.isKey(DEVICE_KEYS[i]);
    v[i] = has[i] ? prefs.getUChar(DEVICE_KEYS[i], 0) : 0;
  }
  if (!prefs.clear()) return false;
  for (size_t i = 0; i < DEVICE_KEYS_N; i++)
    if (has[i]) prefs.putUChar(DEVICE_KEYS[i], v[i]);
  return true;
}

void Pet::newEgg(uint8_t kind) {
  if (kind >= EGG_KINDS) kind = EGG_COMMON;
  lvFloor = 0;
  vacant = false;
  ceremony = CER_NONE;
  neglectTicks = 0;
  weight = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  eggTarget = pickEggSpecies(kind);  // hidden species by rarity and pokedex
  starterPick = (registeredCount() == 0);  // first game: the player chooses a starter
  // shiny roll: 1/48 base, better with a farewell and with a high streak/bond;
  // a shiny charm from the bag (used up here) divides it by 4
  int shinyBase = (lastEnd == CER_FAREWELL ? 24 : 48) - careBonus();
  if (shinyBase < 8) shinyBase = 8;
  if (bag[ITEM_SHINY_CHARM] > 0) {
    bag[ITEM_SHINY_CHARM]--;
    shinyBase /= 4;
    if (shinyBase < 2) shinyBase = 2;
  }
  eggShiny = (random(shinyBase) == 0);
  eggTaps = 0;
  fullness = 80;
  joy = 80;
  energy = 80;
  hygiene = 100;
  poops = 0;
  ageMinutes = 0;
  careMistakes = 0;
  mistakeCooldown = 0;
  sleeping = false;
  sick = false;
  sickMinutes = 0;
  fromFarm = false;
  save();
}

// floor: v drops by d, but never below fl (if it's already below, it doesn't drop)
static uint8_t dropTo(uint8_t v, uint8_t d, uint8_t fl) {
  if (v <= fl) return v;
  return (v - fl > d) ? v - d : fl;
}

void Pet::setClock(uint32_t nowEpoch) {
  lastSeenEpoch = nowEpoch;
  if (nowEpoch) save();  // persist now: a power cut doesn't lose the reference
}

void Pet::syncClock(uint32_t nowEpoch) {
  uint32_t seen = prefs.getUInt("seen", 0);
  lastSeenEpoch = nowEpoch;
  if (nowEpoch == 0) return;
  uint32_t mins = (seen && nowEpoch > seen) ? (nowEpoch - seen) / 60 : 0;
  if (mins < 2 || ceremony != CER_NONE || starterPick || vacant) {
    save();  // first time, with no time to apply or still choosing a starter
    return;
  }
  if (mins > 14UL * 24 * 60) mins = 14UL * 24 * 60;  // cap: 2 weeks

  // off = asleep: recovers energy and the needs drop slowly and with a
  // floor, like asleep live (no poops, care mistakes, sickness or
  // running away). On power-up it carries on as it was: if it was awake, it's already awake.
  // Evolution is NOT applied offline: it stays ready and the user triggers it
  // by touching the pet when they come back (so they see the transformation).
  for (uint32_t i = 0; i < mins; i++) {
    ageMinutes++;
    if (isEgg()) {
      if (ageMinutes >= 3) hatch();  // hatches while you're away
      continue;
    }
    energy = clamp100(energy + 6);
    if (ageMinutes % 2 == 0) {
      fullness = dropTo(fullness, 1, 30);
      joy = dropTo(joy, 1, 35);
    }
    if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
  }
  Serial.printf("offline: %u min applied (lv.%u)\n", mins, level());
  save();
}

void Pet::update(uint32_t nowMs) {
  // end of ceremony: the creature leaves and NO egg appears by itself; the slot stays empty
  // until one from the bag is opened or one is taken off the farm
  if (ceremony != CER_NONE && !timeLeft(ceremonyUntil)) {
    becomeVacant();
    return;
  }
  while (nowMs - lastTick >= PET_TICK_MS) {
    lastTick += PET_TICK_MS;
    tick();
  }
}

void Pet::tick() {
  if (megaUntil && lastSeenEpoch >= megaUntil) {  // the day has passed: back to its form
    megaUntil = 0;
    megaEvent = 2;
    pendingSave = true;
  }
  if (ceremony != CER_NONE) return;  // time stops during the farewell
  if (vacant) return;                // without a companion nothing happens
  if (starterPick) return;  // the game doesn't start until a starter is chosen: if
                            // time ran here, the egg would hatch by itself after
                            // 3 min with the drawn species and the player's
                            // choice would be lost
  const uint16_t lvAntes = level();  // for the level-up sound
  ageMinutes++;

  if (isEgg()) {
    if (ageMinutes >= 3) hatch();  // if you don't touch it, it hatches by itself after 3 min
    return;
  }
  // on an expedition (leisure): it's out having fun; its needs don't drop and it doesn't get sick
  // (it can't be looked after on the main screen). It grows all the same.
  if (questAway()) return;

  // sleep is rest: energy recovers and needs drop MUCH more
  // slowly than awake and with a floor (it wakes up wanting a bit of fuss, not at
  // zero, with no care mistakes or running away). awake: food -2/min, hyg/joy -1/min.
  // Weight still burns off. The good-care streak (goodTicks) is paused, except during the
  // screen-off daytime nap (issue #8: on battery the screen turns itself off after
  // 5 min and stamina barely rose); at night or with the light off it's real sleep.
  if (sleeping) {
    energy = clamp100(energy + (nature == NAT_LAZY ? 8 : 6));  // suits the lazy one better
    if (weight > 0 && ageMinutes % 3 == 0) weight--;
    if (ageMinutes % 2 == 0) {                 // ~4x slower than awake
      fullness = dropTo(fullness, 1, 30);
      joy = dropTo(joy, 1, 35);
    }
    if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
    if (napping && !(lastSeenEpoch && isNightMinute((int)((lastSeenEpoch / 60) % 1440)))) forgeEndurance();
    checkMedals();  // it can still cross a level by age while asleep
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  if (level() > lvAntes) sfxPlay(SFX_LEVEL);  // levelled up (awake)

  fullness = clamp100(fullness - 2);
  // stamina: some minutes energy doesn't drop (staminaPct out of 100)
  if ((int)(ageMinutes % 100) >= staminaPct()) energy = clamp100(energy - 1);
  if (fullness > 40 && poops < 3 && random(100) < 15) poops++;

  hygiene = clamp100(hygiene - 1 - 4 * poops);
  // being overweight makes it lazy: energy drops twice as fast
  if (weight > 50) energy = clamp100(energy - 1);
  if (weight > 0 && ageMinutes % 3 == 0) weight--;

  forgeEndurance();

  // sickness: poor care gives a per-mille chance per minute of
  // falling ill. Sick, food and mood drop faster and every 2 h without
  // medicine count as a care mistake (delays evolution). While it looks after
  // itself (guardian) it doesn't get sick.
  if (!sick) {
    int riesgo = (poops >= 2 ? 4 : 0) + (weight > 50 ? 3 : 0) + (lowestStat() <= 20 ? 4 : 0);
    // stamina: lower chance (in thousandths x10 so the reduction isn't lost)
    if (!guardian && riesgo && (int)random(10000) < riesgo * (100 - resistPct()) / 10) {
      sick = true;
      sickMinutes = 0;
    }
  } else {
    fullness = clamp100(fullness - 1);
    joy = clamp100(joy - 1);
    // after a while it takes a medicine by itself, if there's one in the bag. It never spends
    // points: buying it is the player's job
    if (sickMinutes >= SELF_MED_MIN && bag[ITEM_MEDICINE] > 0) {
      bag[ITEM_MEDICINE]--;  // like giveMedicine, but it doesn't count as the player's care
      sick = false;
      sickMinutes = 0;
      joy = clamp100(joy - 5);
      checkMedals(MED_CURED);
      selfMed = true;
      pendingSave = true;
    }
    if (sick && ++sickMinutes % SICK_MISTAKE_MIN == 0) {
      if (careMistakes < 255) careMistakes++;  // uint8_t: capped, so it doesn't wrap back to 0
      if (bond > 1) bond--;
    }
  }

  // vitality: some minutes the mood doesn't drop by itself
  int dJoy = (int)(ageMinutes % 100) >= vitalityPct() ? -1 : 0;
  if (fullness < 30) dJoy -= 2;
  if (hygiene < 30) dJoy -= 2;
  joy = clamp100(joy + dJoy);

  if (guardian) autoCare();

  // nature: its need drops 1 more every 4 min
  if (ageMinutes % 4 == 0) {
    if (nature == NAT_GLUTTON) fullness = clamp100(fullness - 1);
    else if (nature == NAT_PLAYFUL) joy = clamp100(joy - 1);
    else if (nature == NAT_TIDY) hygiene = clamp100(hygiene - 1);
    else if (nature == NAT_LAZY) energy = clamp100(energy - 1);
  }

  // the outside weather, a little every 5 min: water types like rain, ice types
  // like snow and grass types like sun; fire types don't like
  // rain and snow makes the rest cold (tires them)
  if (ageMinutes % 5 == 0) {
    int8_t f = weatherFeel();
    if (f > 0 && weather == PW_SUN) energy = clamp100(energy + 1);
    else if (f > 0) joy = clamp100(joy + 1);
    else if (f < 0 && feelsCold()) energy = clamp100(energy - 1);
    else if (f < 0) joy = clamp100(joy - 1);
  }

  // Care mistake: leaving a stat at rock bottom counts as a care
  // error (with a cooldown so the same mistake isn't counted every minute)
  if (mistakeCooldown > 0) mistakeCooldown--;
  if (lowestStat() <= 10 && mistakeCooldown == 0) {
    if (careMistakes < 255) careMistakes++;
    mistakeCooldown = 60;
    if (bond > 1) bond--;  // neglect cools the bond, but without wiping it out:
                           // at -3 every 30 min far more was lost than could
                           // be gained in a whole day and the bond got stuck
  }

  checkMedals();  // evolution is triggered by the user (canEvolveNow + tap), not by the tick

  // total neglect: with EVERYTHING at zero for an hour it's ready to run away;
  // it does NOT leave by itself, the user triggers it with the button (sad ending, they witness it)
  if (fullness == 0 && joy == 0 && energy == 0 && hygiene == 0) {
    if (neglectTicks < RUNAWAY_TICKS) neglectTicks++;
  } else {
    neglectTicks = 0;  // a single bit of care saves it
  }

  // full cycle (final form + 7 days): the farewell does NOT trigger by itself; it stays
  // ready (canFarewellNow) and the user triggers it with the button, so they see it

  // periodic autosave: do NOT write to flash here (runs inside the loop,
  // while animating); just mark it and let the loop write it when dimmed
  if (++ticksSinceSave >= 5) pendingSave = true;
}

// writes the pending periodic save (the loop calls it at a moment without
// animation so the flash-write stall isn't seen)
void Pet::flushSave() {
  if (pendingSave) save();
}

// are there unregistered members left in this base's evolution line?
// (walks every branch: Wurmple -> Silcoon/Cascoon -> Beautifly/Dustox)
static bool lineHasUnreg(const Pet &p, int16_t dex, int depth) {
  if (dex < 1 || dex > DEX_COUNT || depth > 6) return false;
  if (!p.isRegistered(dex)) return true;
  int16_t next[MAX_EVO_TARGETS];
  int n = evoTargets(dex, next, MAX_EVO_TARGETS);
  for (int i = 0; i < n; i++)
    if (lineHasUnreg(p, next[i], depth + 1)) return true;
  return false;
}

bool Pet::lineHasUnregistered(int16_t base) const {
  return lineHasUnreg(*this, base, 0);
}

uint8_t Pet::eggRarity() const {
  return (eggTarget >= 1 && eggTarget <= DEX_COUNT) ? DEX_TBL[eggTarget].rarity : R_COMUN;
}

// a base from the open regions (up to maxDex) of the tier or, if there's none, of those below
// down to common. First those with an incomplete line; if none, any. water: water only;
// farm: those already on the farm count too. 0 = none
static int16_t eggCand(const Pet &p, int tier, int16_t maxDex, bool water, bool farm) {
  static int16_t cand[DEX_COUNT];  // static: 2 KB off the stack
  for (int pass = 0; pass < 2; pass++) {
    for (int t = tier; t >= R_COMUN; t--) {
      int n = 0;
      for (int16_t d = 1; d <= maxDex; d++) {
        if (DEX_TBL[d].rarity != t) continue;
        if (water && typeOf(d) != TY_WATER) continue;  // the fishing one: water type
        if (!farm && p.inFarm(d)) continue;  // there's already one on the farm (applies to the shiny too)
        if (pass == 0 && !p.lineHasUnregistered(d)) continue;
        cand[n++] = d;
      }
      if (n > 0) return cand[random(n)];
    }
  }
  return 0;
}

// one not on the farm for an egg of the tier: water if it was, otherwise another type.
// If those of its rarity and below are all already there, a rare one (issue #20: the common egg almost
// never rolls rare and only repeats were left among the common ones, which don't fit on the farm and had to be
// released; the rare ones are what open the next region). 0 = none
static int16_t eggNew(const Pet &p, int tier, int16_t maxDex, bool water) {
  int16_t d = 0;
  for (int t = tier; !d && t <= (tier > R_RARO ? tier : R_RARO); t++) {
    d = eggCand(p, t, maxDex, water, false);
    if (!d && water) d = eggCand(p, t, maxDex, false, false);
  }
  return d;
}

// picks the egg's species: rarity roll (improved by a complete
// farewell, penalised by a run-away) and a bias towards incomplete lines
int16_t Pet::pickEggSpecies(uint8_t kind) {
  // first game: classic starter
  if (registeredCount() == 0) {
    return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];
  }
  if (kind >= EGG_KINDS) kind = EGG_COMMON;
  int16_t maxDex = REGIONS[unlockedRegions() - 1].last;
  if (kind == EGG_FOSSIL) {  // a fossil from the open regions (preferably an unregistered one)
    static const int16_t FOSIL[] = { 138, 140, 142, 345, 347, 408, 410, 564, 566, 696, 698, 880, 881, 882, 883 };
    for (int pass = 0; pass < 2; pass++) {
      int16_t cand[sizeof(FOSIL) / sizeof(FOSIL[0])];
      int n = 0;
      for (int16_t d : FOSIL)
        if (d <= maxDex && !inFarm(d) && (pass == 1 || lineHasUnregistered(d))) cand[n++] = d;
      if (n > 0) return cand[random(n)];
    }
    return 138;
  }

  // the base is set by the egg type; care (streak + bond) and a
  // farewell improve it. A run-away removes those improvements (it used to force
  // common, but a bought egg keeps its base). In the common egg the
  // legendary only appears with 25+ registered.
  bool blessed = (lastEnd == CER_FAREWELL);
  int bonus = (lastEnd == CER_RUNAWAY) ? 0 : careBonus();
  int rare = EGG_RARE_PCT[kind] + bonus + (blessed ? 10 : 0);
  int leg = (kind == EGG_COMMON && registeredCount() < 25)
                ? 0 : EGG_LEG_PCT[kind] + bonus / 3 + (blessed ? 3 : 0);
  uint8_t tier = R_COMUN;
  int r = random(100);
  if (r < leg) tier = R_LEGENDARIO;
  else if (r < leg + rare) tier = R_RARO;
  // only from the open regions (they're contiguous pokedex ranges)

  // candidates of the tier with an incomplete line; if none, drop a tier; if the tier's pokedex
  // is complete, any of the tier will do; if they're all on the farm, go up to rare
  int16_t d = eggNew(*this, tier, maxDex, kind == EGG_WATER);
  // nothing off the farm (issue #20: the farm from another, more advanced save). It used to give a
  // classic starter: a repeat or from a closed region (Pichu). A repeat, one of those that complete
  // the pokedex
  if (!d) d = eggCand(*this, tier, maxDex, false, true);
  return d ? d : 1;  // unreachable: Kanto is always open and has common ones
}

// issue #20: the farm lives on the SD card and the backup doesn't carry it. Restoring a backup older than the
// farm leaves a Pokedex without what came later (regions don't open and eggs only
// bring repeats) and, if it was an egg, the species it had already chosen, which may have hatched later and gone
// to the farm. A freshly started save (a new board before RESTORE) isn't touched: with the
// Pokedex full, the daily backup would overwrite the only good backup
void Pet::farmLoaded(const uint8_t *farmShiny) {
  if (starterPick || registeredCount() < 2) return;
  bool cambio = false;
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    if (!inFarm(d)) continue;
    bool sh = farmShiny[(d - 1) >> 3] & (1 << ((d - 1) & 7));
    cambio |= !isRegistered(d) || (sh && !isShinyRegistered(d));
    registerSpecies(d, sh);
  }
  if (isEgg() && !vacant && inFarm(eggTarget)) {  // a new one as when the egg was laid (eggNew)
    uint8_t tier = DEX_TBL[eggTarget].rarity;
    if (tier < R_COMUN || tier > R_LEGENDARIO) tier = R_COMUN;
    int16_t maxDex = REGIONS[unlockedRegions() - 1].last;
    int16_t d = eggNew(*this, tier, maxDex, typeOf(eggTarget) == TY_WATER);
    if (d) {
      eggTarget = d;
      cambio = true;
    }
  }
  if (cambio) save();
}

bool Pet::keepOnRestore(int16_t backupSpecies, uint32_t backupBorn) const {
  // el de la copia es el mismo si es de su especie y nacio a la vez: otro de la especie (uno shiny que nacio
  // despues de soltar al de la copia) se perdia al restaurar. Sin fecha en un lado, se toma por el mismo
  bool mismo = speciesId == backupSpecies && (!backupBorn || !bornEpoch || bornEpoch == backupBorn);
  return !isEgg() && !vacant && !starterPick && ceremony == CER_NONE && speciesId >= 1 && !mismo &&
         !inFarm(speciesId);
}

bool Pet::regionHatchDone(int r) const {
  if (r < 0 || r >= REGION_COUNT) return false;
  if (easyRegions) {  // easy regions: a few are enough, of any rarity
    int n = 0;
    for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++)
      if (isRegistered(d) && ++n >= EASY_REGION_REG) return true;
    return false;
  }
  for (int d = REGIONS[r].first; d <= REGIONS[r].last; d++) {
    uint8_t ra = DEX_TBL[d].rarity;
    if ((ra == R_COMUN || ra == R_RARO) && !isRegistered(d)) return false;
  }
  return true;
}

uint8_t Pet::unlockedRegions() const {
  uint8_t n = regionsOpen;  // 1, unless easy regions were turned off: from the last one opened
  while (n < REGION_COUNT && regionHatchDone(n - 1)) n++;
  return n;
}

void Pet::setEasyRegions(bool on) {
  if (on == easyRegions) return;
  uint8_t n = unlockedRegions();  // those open so far don't close when turned off
  if (n > regionsOpen) regionsOpen = n;
  easyRegions = on;
  save();
}

void Pet::registerSpecies(int16_t dex) { registerSpecies(dex, shiny); }

void Pet::registerSpecies(int16_t dex, bool sh) {
  if (dex < 1 || dex > DEX_COUNT) return;
  bool nueva = !isRegistered(dex);
  dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (sh) dexShinyReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (nueva) checkRegionOf(dex);
}

// complete region (all its species registered): only once per region
void Pet::checkRegionOf(int16_t dex) {
  for (int r = 0; r < REGION_COUNT; r++) {
    const Region &rg = REGIONS[r];
    if (dex < rg.first || dex > rg.last) continue;
    if (regionDone & (1 << r)) return;
    for (int d = rg.first; d <= rg.last; d++)  // those without a sprite (R_NONE) can't be obtained
      if (!isRegistered(d) && DEX_TBL[d].rarity != R_NONE) return;
    regionDone |= (1 << r);
    regionEggs |= (1 << r);
    earn(REGION_REWARD_PTS, PT_OTHER);
    regionJustDone = r + 1;
    regionUntil = millis() + 6000;
    sfxPlay(SFX_MEDAL);
    save();
    return;
  }
}

// legendary of region r for its egg: one not on the farm (the
// farm wins); if none is left, any legendary off the farm
static int16_t regionLegend(const Pet &p, int r) {
  int16_t opts[64];
  int n = 0;
  for (int pass = 0; pass < 3 && n == 0; pass++) {
    int lo = pass == 0 ? REGIONS[r].first : 1, hi = pass == 0 ? REGIONS[r].last : DEX_COUNT;
    for (int d = lo; d <= hi && n < 64; d++) {
      if (p.inFarm(d)) continue;
      if (pass < 2 && DEX_TBL[d].rarity != R_LEGENDARIO) continue;
      if (pass == 2 && (d < REGIONS[r].first || d > REGIONS[r].last)) continue;  // last resort: from the region
      opts[n++] = d;
    }
  }
  return n ? opts[random(n)] : REGIONS[r].first;
}

bool Pet::hatchRegionEgg() {
  if (!vacant || !regionEggs) return false;
  int r = 0;
  while (!(regionEggs & (1 << r))) r++;
  regionEggs &= ~(1 << r);
  uint16_t charm = bag[ITEM_SHINY_CHARM];
  newEgg(EGG_LEGEND);
  bag[ITEM_SHINY_CHARM] = charm;  // it's already shiny: the charm isn't used up
  eggTarget = regionLegend(*this, r);
  eggShiny = true;
  save();
  return true;
}

// the streak and the bond improve the egg roll (0..~14)
int Pet::careBonus() const {
  int s = streak > 30 ? 30 : streak;
  return s / 3 + bond / 25;
}

// first care of the day: moves the streak forward and strengthens the bond
void Pet::registerCare() {
  if (isEgg() || ceremony != CER_NONE) return;
  uint32_t d = today();
  // no clock, or it already counted today. One day before too: the time went back (NTP corrected a clock that was
  // ahead near midnight) and "today" was already counted; without this the streak went back to 1
  if (d == 0 || d == lastCareDay || d + 1 == lastCareDay) return;
  if (lastCareDay == 0 || d == lastCareDay + 1) {
    streak++;
  } else {
    streak = 1;        // there was a gap of days
    lastMilestone = 0;
  }
  lastCareDay = d;
  bondToday = 0;
  if (streak > bestStreak) bestStreak = streak;
  bond = clamp100(bond + 4);
  uint16_t ms = (streak >= 100) ? 100 : (streak >= 30) ? 30
              : (streak >= 7)   ? 7   : (streak >= 3)  ? 3 : 0;
  if (ms > lastMilestone) {
    lastMilestone = ms;
    milestoneUntil = millis() + 4500;
  }
  checkMedals();
  save();
}

void Pet::addBond(uint8_t amt) {
  if (bondToday >= 20) return;  // daily cap: the bond can't be farmed
  bond = clamp100(bond + amt);
  bondToday += amt;
}

void Pet::checkMedals(uint16_t earned) {
  if (isEgg()) return;
  uint16_t before = medals;
  medals |= earned;
  if (level() >= 10) medals |= MED_LV10;
  if (level() >= 20) medals |= MED_LV20;
  if (level() >= 30) medals |= MED_LV30;
  if (streak >= 7) medals |= MED_STREAK7;
  if (streak >= 30) medals |= MED_STREAK30;
  if (bond >= 100) medals |= MED_BOND;
  if (DEX_TBL[speciesId].evolvesTo == 0) medals |= MED_FINAL;
  if (weight == 0 && level() >= 5 && careMistakes == 0) medals |= MED_FIT;
  if (shiny) medals |= MED_SHINY;
  if (DEX_TBL[speciesId].rarity == R_LEGENDARIO) medals |= MED_LEGEND;
  if (trAtk >= MED_TRAIN_MIN) medals |= MED_STRONG;
  if (trSpe >= MED_TRAIN_MIN) medals |= MED_SWIFT;
  uint16_t gained = medals & ~before;
  if (gained) {
    for (uint16_t m = gained; m; m &= (m - 1)) totalMedals++;
    newMedal = gained;
    medalUntil = millis() + 4000;
    if (!sleeping) sfxPlay(SFX_MEDAL);
    save();
  }
}

void Pet::rename(const char *name) {
  strncpy(nick, name, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;
  save();
}

// ---------- level ----------
// a species' previous form (0 if it's the first): through evolvesTo or a branch
static int16_t prevForm(int16_t dex) {
  for (int16_t p = 1; p <= DEX_COUNT; p++)
    if (DEX_TBL[p].evolvesTo == dex) return p;
  for (int i = 0; i < NUM_DEX_BRANCHES; i++)
    if (DEX_BRANCHES[i].to == dex) return (int16_t)DEX_BRANCHES[i].from;
  return 0;
}

// evolution level of the previous form of the last species asked for (finding it walks the
// pokedex). In a single word (species | level << 11) because the level is read by the network
// task and the loop.
static volatile uint32_t gAnterior = 0;

uint16_t levelOf(int16_t dex, uint8_t evoCount, uint32_t age) {
  if (dex < 1 || dex > DEX_COUNT) return 1;
  uint32_t c = gAnterior;
  if ((int16_t)(c & 0x7FF) != dex) {
    int16_t p = prevForm(dex);
    c = (uint32_t)dex | (uint32_t)(p ? DEX_TBL[p].evolveLevel : 0) << 11;
    gAnterior = c;
  }
  // the individual's stage and the level it starts at: 1 if it's the first (it hatched like that),
  // otherwise the previous form's evolution level
  uint32_t etapa = evoCount > 2 ? 2 : evoCount, desde = etapa ? (c >> 11) & 0x7F : 1;
  if (desde < 1) desde = 1;
  static const uint32_t T[4] = { 0, EVO1_AGE_MIN, EVO2_AGE_MIN, EVO3_AGE_MIN };
  uint32_t t0 = T[etapa], t1 = T[etapa + 1];
  uint32_t hasta = DEX_TBL[dex].evolvesTo ? DEX_TBL[dex].evolveLevel : 0;  // its evolution level
  uint32_t lv;
  if (age <= t0) lv = desde;  // evolved ahead of time (potion): starts at its level
  else if (hasta > desde && age < t1) lv = desde + (uint32_t)((uint64_t)(age - t0) * (hasta - desde) / (t1 - t0));
  else if (hasta > desde) lv = hasta + (age - t1) / LEVEL_SLOW_MIN;  // it was already due to evolve
  else lv = desde + (age - t0) / LEVEL_SLOW_MIN;                      // final form
  return lv > LEVEL_MAX ? LEVEL_MAX : (uint16_t)lv;
}

uint32_t ageForLevel(int16_t dex, uint8_t evoCount, uint16_t level) {
  uint32_t lo = 0, hi = 60u * 24 * 60;
  if (levelOf(dex, evoCount, hi) < level) return UINT32_MAX;
  while (lo < hi) {  // the level never drops with age: binary search
    uint32_t mid = lo + (hi - lo) / 2;
    if (levelOf(dex, evoCount, mid) >= level) hi = mid;
    else lo = mid + 1;
  }
  return lo;
}

void Pet::levelSpan(uint32_t &into, uint32_t &span) const {
  into = span = 0;
  uint16_t lv = level();
  if (isEgg() || lv >= LEVEL_MAX) return;
  uint32_t a0 = ageForLevel(speciesId, evoCount, lv), a1 = ageForLevel(speciesId, evoCount, lv + 1);
  if (a1 == UINT32_MAX || a1 <= ageMinutes) return;
  if (a0 > ageMinutes) a0 = ageMinutes;  // held by lvFloor: the bar starts now
  into = ageMinutes - a0;
  span = a1 - a0;
}

static uint16_t calcStat(uint8_t base, uint8_t gene, uint16_t lvl, uint8_t tr) {
  return (uint16_t)base * gene / 100 + lvl + tr;
}

uint16_t Pet::atkStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bAtk, geneAtk, level(), trAtk);
}
uint16_t Pet::defStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bDef, geneDef, level(), trDef);
}
uint16_t Pet::speStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bSpe, geneSpe, level(), trSpe);
}

uint16_t Pet::registeredCount() const {
  uint16_t n = 0;
  for (int i = 1; i <= DEX_COUNT; i++)
    if (isRegistered(i)) n++;
  return n;
}

// final form that has completed its cycle (7 days): ready to say goodbye. The
// farewell is triggered by the user with the button (it doesn't trigger by itself, so they see it)
bool Pet::canFarewellNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE &&
         DEX_TBL[speciesId].evolvesTo == 0 && ageMinutes >= FAREWELL_AGE_MIN;
}

// total neglect for 1h: ready to run away. The user triggers it with the
// button (sad ending); caring for it for a single tick saves it (neglectTicks resets)
bool Pet::canRunawayNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && neglectTicks >= RUNAWAY_TICKS;
}

int8_t Pet::weatherFeel() const {
  if (isEgg() || weather == PW_NONE) return 0;
  uint8_t b = DEX_TBL[speciesId].biome;  // 1 beach (water), 2 forest, 3 volcano, 5 snow
  if (weather == PW_RAIN) return b == 1 ? 1 : b == 3 ? -1 : 0;
  if (weather == PW_SNOW) return b == 5 ? 1 : -1;
  if (weather == PW_SUN) return b == 2 ? 1 : 0;
  return 0;
}

void Pet::addSteps(uint32_t n) {
  uint32_t d = today();
  if (d && d != stepsDay) {  // new day: starts from zero
    stepsDay = d;
    stepsToday = 0;
    stepPts = 0;
    stepJoy = false;
    pendingSave = true;
  }
  if (!n) return;
  stepsToday += n;
  stepsTotal += n;
  // stepPts = what was given today: up to STEP_PTS_MAX for the thousands and STEP_BONUS_PTS more at ten thousand
  uint32_t ganados = stepsToday / STEP_PTS_EVERY;
  if (ganados > STEP_PTS_MAX) ganados = STEP_PTS_MAX;
  if (stepsToday >= STEP_BONUS_AT) ganados += STEP_BONUS_PTS;
  if (ganados > stepPts) {
    if (stepPts <= STEP_PTS_MAX && ganados > STEP_PTS_MAX) stepBonus = true;
    earn(ganados - stepPts, PT_STEPS);
    stepPts = (uint8_t)ganados;
  }
  if (!stepJoy && stepsToday >= STEP_JOY_AT && !isEgg() && ceremony == CER_NONE) {
    stepJoy = true;  // it's been out for a walk: happy
    joy = clamp100(joy + 15);
    addBond(2);
    heartUntil = millis() + HEART_MS;
  }
  pendingSave = true;
}

void Pet::phoneSteps(uint32_t n) {
  addSteps(0);  // in case the day has changed
  if (n > stepsToday) addSteps(n - stepsToday);
}

uint8_t Pet::useMegaStone() {
  if (!megaFor(speciesId)) return MEGA_NO_FORM;
  if (isMega()) return MEGA_ALREADY;
  if (bag[ITEM_MEGA_STONE] == 0) return MEGA_NO_STONE;
  if (isEgg() || vacant || sleeping || ceremony != CER_NONE || !lastSeenEpoch) return MEGA_BUSY;
  bag[ITEM_MEGA_STONE]--;
  megaUntil = lastSeenEpoch + MEGA_SECONDS;
  megaEvent = 1;
  joy = clamp100(joy + 10);
  sfxPlay(SFX_EVOLVE);
  pendingSave = true;
  return MEGA_OK;
}

bool Pet::canMega() const { return !isEgg() && !vacant && megaFor(speciesId); }

bool Pet::takeMegaChange(bool &on) {
  if (!megaEvent) return false;
  on = megaEvent == 1;
  megaEvent = 0;
  return true;
}

bool Pet::grantSportsStone() {
  uint32_t d = today();
  if (!d || d == stoneDay) return false;
  stoneDay = d;
  if (bag[ITEM_MEGA_STONE] < 999) bag[ITEM_MEGA_STONE]++;
  pendingSave = true;
  return true;
}

// week (Monday to Sunday) and month of a day counted from 1970 (1/1/1970 was a Thursday)
static uint32_t weekOf(uint32_t day) { return (day + 3) / 7 + 1; }
static uint32_t monthOf(uint32_t day) {
  time_t t = (time_t)day * 86400;
  struct tm tm;
  gmtime_r(&t, &tm);
  return (uint32_t)(tm.tm_year + 1900) * 12 + tm.tm_mon + 1;
}

uint8_t Pet::grassReady() const {
  uint32_t d = today();
  if (!d) return GRASS_NONE;  // without the time we don't know what day it is
  if (grassMonth != monthOf(d)) return GRASS_MONTH;
  if (grassWeek != weekOf(d)) return GRASS_WEEK;
  if (grassDay != d) return GRASS_DAY;
  return GRASS_NONE;
}

uint8_t Pet::collectGrass(GrassPrize &g) {
  uint8_t tier = grassReady();
  if (!tier) return GRASS_NONE;
  uint32_t d = today();
  g.qty = 1;
  g.item2 = 0xFF;
  if (tier == GRASS_MONTH) {  // good: legendary egg, mega evolution stone or evolution potion
    static const uint8_t alto[3] = { ITEM_EGG_LEGEND, ITEM_MEGA_STONE, ITEM_POTION_EVO };
    g.item = alto[random(3)];
    grassMonth = monthOf(d);
  } else if (tier == GRASS_WEEK) {  // medium: rare egg, shiny charm or two potions (the
    uint8_t r = random(3);           // stamina one, which isn't sold, and one of the others)
    g.item = r == 0 ? ITEM_EGG_RARE : r == 1 ? ITEM_SHINY_CHARM : ITEM_POTION_END;
    if (r == 2) g.item2 = random(2) ? ITEM_POTION_STR : ITEM_POTION_SPD;
    grassWeek = weekOf(d);
  } else {  // small: two candies, a medicine, a potion or a normal egg
    static const uint8_t bajo[6] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_POTION_END,
                                     ITEM_EGG_COMMON };
    g.item = bajo[random(6)];
    if (g.item == ITEM_CANDY) g.qty = 2;
    grassDay = d;
  }
  bag[g.item] = bag[g.item] + g.qty > 999 ? 999 : bag[g.item] + g.qty;
  if (g.item2 != 0xFF && bag[g.item2] < 999) bag[g.item2]++;
  pendingSave = true;
  return tier;
}

uint8_t Pet::leagueTitles() const {
  uint8_t n = 0;
  for (uint8_t r = 0; r < 9; r++) n += leagueChampion(r);
  return n;
}

uint16_t Pet::totalBadges() const {
  uint16_t n = 0;
  for (int r = 0; r < 9; r++) n += badgeCount(r);
  return n;
}

bool Pet::gymOpen(uint8_t region, uint8_t gym) const {
  if (region >= unlockedRegions() || gym >= 8) return false;
  return gym == 0 || hasBadge(region, gym - 1);
}

bool Pet::startGym(uint8_t region, uint8_t gym) {
  uint16_t d = (uint16_t)today();
  if (!d || !gymOpen(region, gym) || gymTry[region * 8 + gym] == d) return false;
  gymTry[region * 8 + gym] = d;
  pendingSave = true;
  return true;
}

bool Pet::winGym(uint8_t region, uint8_t gym, uint8_t &item) {
  item = 0xFF;
  if (region >= 9 || gym >= 8 || hasBadge(region, gym)) return false;
  badges[region] |= 1 << gym;
  uint8_t n = badgeCount(region);  // gifts for the region's badges: 2, 4, 6 and 8
  if (n == 8) item = ITEM_EGG_LEGEND;
  else if (n % 2 == 0) item = ITEM_EGG_RARE;
  if (item != 0xFF && bag[item] < 999) bag[item]++;
  pendingSave = true;
  return true;
}

bool Pet::startLeague(uint8_t region) {
  uint16_t d = (uint16_t)today();
  if (!d || !leagueOpen(region) || leagueTry[region] == d) return false;
  leagueTry[region] = d;
  pendingSave = true;
  return true;
}

bool Pet::winLeague(uint8_t region) {
  if (region >= 9 || leagueChampion(region)) return false;
  leagueWon |= 1 << region;
  if (bag[ITEM_EGG_LEGEND] < 999) bag[ITEM_EGG_LEGEND]++;
  if (bag[ITEM_SHINY_CHARM] < 999) bag[ITEM_SHINY_CHARM]++;
  pendingSave = true;
  return true;
}

bool Pet::takeStepBonus() {
  if (!stepBonus) return false;
  stepBonus = false;
  return true;
}

void Pet::noteEnding(uint8_t how) {
  memset(&memo, 0, sizeof(memo));
  memo.ver = MEM_REC_VER;
  memo.endType = how;
  memo.shiny = shiny;
  memo.bond = bond;
  memo.speciesId = speciesId;
  memo.level = level();
  memo.medals = medals;
  memo.bornEpoch = bornEpoch;
  memo.endEpoch = lastSeenEpoch;
  strncpy(memo.nick, nick, sizeof(memo.nick) - 1);
  memoPending = true;
}

bool Pet::takeMemoir(MemRec &r) {
  if (!memoPending) return false;
  r = memo;
  memoPending = false;
  return true;
}

void Pet::startFarewell() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_FAREWELL;
  noteEnding(CER_FAREWELL);
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;  // hearts throughout the whole farewell
  sfxPlay(SFX_BYE);
  save();
}

void Pet::startRunaway() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_RUNAWAY;
  noteEnding(CER_RUNAWAY);
  ceremony = CER_RUNAWAY;
  ceremonyUntil = millis() + CEREMONY_MS;
  sfxPlay(SFX_BYE);
  save();
}

// goes to the farm: neutral ending (neither blesses nor curses the egg). The sketch
// already wrote its PetRec to the SD card before calling here.
void Pet::startCollect() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_COLLECT;
  noteEnding(CER_COLLECT);
  ceremony = CER_COLLECT;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

bool recIsMega(const PetRec &r, uint32_t now) {
  return r.ver >= 5 && r.megaUntil && now < r.megaUntil && megaFor(r.speciesId);
}

void Pet::exportRec(PetRec &r) const {
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = speciesId;
  r.shiny = shiny;
  r.fullness = fullness; r.joy = joy; r.energy = energy; r.hygiene = hygiene;
  r.poops = poops; r.weight = weight;
  r.geneAtk = geneAtk; r.geneDef = geneDef; r.geneSpe = geneSpe;
  r.trAtk = trAtk; r.trDef = trDef; r.trSpe = trSpe;
  r.careMistakes = careMistakes; r.bond = bond;
  r.sick = sick; r.sickMinutes = sickMinutes;
  r.medals = medals; r.evoDeclinedLv = evoDeclinedLv;
  r.ageMinutes = ageMinutes; r.farDeclinedAge = farDeclinedAge;
  strncpy(r.nick, nick, sizeof(r.nick) - 1);
  r.bornEpoch = bornEpoch;
  r.nature = nature;
  r.farmEpoch = lastSeenEpoch;  // exported to be saved on the farm: from now on it grows there
  r.evoCount = evoCount;
  r.evoBoost = evoBoost;
  r.megaUntil = isMega() ? megaUntil : 0;
}

// comes back as you left it, but grown (slowly) and healthy: see farmAge
void Pet::importRec(const PetRec &r) {
  speciesId = r.speciesId;
  megaUntil = recIsMega(r, lastSeenEpoch) ? r.megaUntil : 0;
  prevSpeciesId = -1;
  shiny = r.shiny;
  fullness = r.fullness; joy = r.joy; energy = r.energy; hygiene = r.hygiene;
  poops = r.poops; weight = r.weight;
  geneAtk = r.geneAtk; geneDef = r.geneDef; geneSpe = r.geneSpe;
  trAtk = r.trAtk; trDef = r.trDef; trSpe = r.trSpe;
  careMistakes = r.careMistakes; bond = r.bond;
  sick = r.sick; sickMinutes = r.sickMinutes;
  medals = r.medals & ~MED_RETIRED; evoDeclinedLv = r.evoDeclinedLv;
  ageMinutes = r.ageMinutes; farDeclinedAge = r.farDeclinedAge;
  memcpy(nick, r.nick, sizeof(nick));
  nick[sizeof(nick) - 1] = 0;
  bornEpoch = r.ver >= 2 ? r.bornEpoch : 0;
  nature = (r.ver >= 2 && r.nature < NAT_COUNT) ? r.nature : NAT_EASY;
  evoCount = r.ver >= 4 ? r.evoCount : 0;
  evoBoost = r.ver >= 4 && r.evoBoost;
  // what it grew on the farm (at 1/FARM_GROWTH_DIV) and, if it was there at least one
  // hour, it comes back healthy: they look after it there
  uint32_t desde = r.ver >= 3 ? r.farmEpoch : 0;
  ageMinutes = farmAge(r.ageMinutes, desde, lastSeenEpoch);
  if (desde && lastSeenEpoch >= desde + 3600) {
    sick = false;
    sickMinutes = 0;
    poops = 0;
    hygiene = 100;
    if (fullness < 80) fullness = 80;
    if (joy < 80) joy = 80;
    if (energy < 80) energy = 80;
  }
  fromFarm = true;
  vacant = false;
  sleeping = false;
  ceremony = CER_NONE;
  neglectTicks = 0;
  mistakeCooldown = 0;
  goodTicks = 0;
  lvFloor = 0;  // the floor belonged to the previous companion
  newMedal = 0;
  eatUntil = heartUntil = evolveUntil = 0;
  lastTick = millis();
  save();
}

void Pet::setFav(int16_t dex, bool on) {
  if (dex < 1 || dex > PET_DEX_MAX) return;
  uint8_t &b = favReg[(dex - 1) >> 3];
  uint8_t m = (uint8_t)(1 << ((dex - 1) & 7));
  b = on ? (b | m) : (b & ~m);
  pendingSave = true;
}

int favFirst(const Pet &p, const int16_t *dex, int n, int *order) {
  int k = 0;
  for (int pasada = 0; pasada < 2; pasada++)  // favourites first, then the rest
    for (int i = 0; i < n; i++)
      if (p.isFav(dex[i]) == (pasada == 0)) order[k++] = i;
  return k;
}

void Pet::release() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_RELEASE;
  noteEnding(CER_RELEASE);
  ceremony = CER_RELEASE;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::hatch() {
  speciesId = eggTarget;
  megaUntil = 0;
  bornEpoch = lastSeenEpoch;
  raisedCount++;
  nature = (uint8_t)random(NAT_COUNT);
  evoCount = 0;
  evoBoost = false;
  shiny = eggShiny;
  // the individual's genes: 90-110% per stat (each raising is unique)
  geneAtk = 90 + random(21);
  geneDef = 90 + random(21);
  geneSpe = 90 + random(21);
  trAtk = trDef = trSpe = 0;
  bond = 0;          // bond, medals and name belong to the individual
  bondToday = 0;
  medals = 0;
  newMedal = 0;
  nick[0] = 0;
  registerSpecies(speciesId);  // raised = registered in the pokedex
  checkMedals();     // in case it hatches already in final form (legendary)
  sfxPlay(SFX_HATCH);
  save();
}

// are the conditions for evolving met yet? Each care mistake delays
// evolution 1 level, and it also has to be well cared for at that moment
// (no stat below 40). It does NOT evolve by itself: the user triggers it
// by touching the pet (evolve()), so they see the transformation.
bool Pet::canEvolveNow() const { return evoBlock() == EVO_OK; }

// the same check, saying what's missing (in the order the card would say it)
uint8_t Pet::evoBlock() const {
  if (isEgg() || ceremony != CER_NONE) return EVO_BUSY;
  if (DEX_TBL[speciesId].evolvesTo == 0) return EVO_FINAL;
  if (!evoBoost && ageMinutes < evoAgeNeeded()) return EVO_WAIT;
  if (lowestStat() < 40) return EVO_NEEDS;
  int16_t libres[MAX_EVO_TARGETS];
  if (freeTargets(*this, speciesId, libres) == 0) return EVO_FARM;  // they're already on the farm
  if (sleeping) return EVO_ASLEEP;
  return EVO_OK;
}

uint32_t Pet::evoAgeNeeded() const {
  uint32_t base = evoCount == 0 ? EVO1_AGE_MIN : evoCount == 1 ? EVO2_AGE_MIN : EVO3_AGE_MIN;
  return base + (uint32_t)careMistakes * EVO_MISTAKE_MIN;
}

bool Pet::useEvoPotion() {
  if (bag[ITEM_POTION_EVO] == 0 || isEgg() || ceremony != CER_NONE || evoBoost) return false;
  if (DEX_TBL[speciesId].evolvesTo == 0 || ageMinutes >= evoAgeNeeded()) return false;
  int16_t libres[MAX_EVO_TARGETS];
  if (freeTargets(*this, speciesId, libres) == 0) return false;
  bag[ITEM_POTION_EVO]--;
  evoBoost = true;
  evoDeclinedLv = 0;  // let the button show now
  save();
  return true;
}

void Pet::evolve() {
  if (!canEvolveNow()) return;
  prevSpeciesId = speciesId;
  // targets not on the farm (canEvolveNow guarantees at least one).
  // With branches (Eevee, Gloom...) it prefers the one missing from the pokedex.
  int16_t all[MAX_EVO_TARGETS];
  int nAll = freeTargets(*this, speciesId, all);
  int16_t opts[MAX_EVO_TARGETS];
  int n = 0;
  for (int i = 0; i < nAll; i++)
    if (!isRegistered(all[i])) opts[n++] = all[i];
  lvFloor = level();  // the new form doesn't drop a level (if it evolved late into a slow stage)
  speciesId = n > 0 ? opts[random(n)] : all[random(nAll)];
  megaUntil = 0;  // the new form isn't mega
  evoCount++;
  evoBoost = false;
  registerSpecies(speciesId);
  sfxPlay(SFX_EVOLVE);
  evolveUntil = millis() + EVOLVE_ANIM_MS;
  save();
}

void Pet::feed() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  fullness = clamp100(fullness + (nature == NAT_GLUTTON ? 30 : 25));  // fills the glutton more
  lastFood = FOOD_BERRY;
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::feedCandy() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping || bag[ITEM_CANDY] == 0) return;
  bag[ITEM_CANDY]--;
  lastFood = FOOD_CANDY;
  fullness = clamp100(fullness + 10);
  joy = clamp100(joy + 12);
  weight = clamp100(weight + 12);  // candy takes its toll
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

// medicine: a bitter gulp (-5 mood) and it's cured. Healthy it does nothing.
void Pet::giveMedicine() {
  if (ceremony != CER_NONE || isEgg() || sleeping || !sick || bag[ITEM_MEDICINE] == 0) return;
  bag[ITEM_MEDICINE]--;
  sick = false;
  sickMinutes = 0;
  joy = clamp100(joy - 5);
  registerCare();
  checkMedals(MED_CURED);
  save();
}

void Pet::chessMedals(uint16_t wins, bool record) {
  // leisure luck: called after each sync, with the points already added
  if (chessPtsTotal != chessSeen) {
    chessSeen = chessPtsTotal;
    chessDay = dayNow();
  }
  if (wins) chessWinDay = dayNow();
  ptRoll();
  ptAdd(ptNow.wins, wins);
  pendingSave = true;
  if (ceremony != CER_NONE) return;
  checkMedals((wins ? MED_CHESS : 0) | (record ? MED_RECORD : 0));
}

// ---------- leisure ----------

uint8_t Pet::chessLuck() const {
  uint16_t hoy = dayNow();
  if (!hoy) return LUCK_NONE;  // no clock: 0 is also "never played", and it came out as "won today"
  return chessWinDay == hoy ? LUCK_WON : chessDay == hoy ? LUCK_PLAYED : LUCK_NONE;
}

bool Pet::spend(uint16_t pts) {
  if (points < pts) return false;
  points -= pts;
  ptLog(*this, PT_FUN, pts);
  pendingSave = true;
  return true;
}

void Pet::give(uint8_t item, uint16_t n) {
  if (item >= ITEM_COUNT) return;
  bag[item] = bag[item] + n > 999 ? 999 : bag[item] + n;
  while (bag[ITEM_MEGA_SHARD] >= SHARDS_PER_STONE && bag[ITEM_MEGA_STONE] < 999) {  // they combine by themselves
    bag[ITEM_MEGA_SHARD] -= SHARDS_PER_STONE;
    bag[ITEM_MEGA_STONE]++;
  }
  pendingSave = true;
}

uint8_t Pet::eatFruit(uint8_t item) {
  if (!isFruit(item) || bag[item] == 0 || ceremony != CER_NONE || isEgg() || sleeping) return FRUIT_NO;
  uint16_t hoy = dayNow();
  if (fruitDay != hoy) { fruitDay = hoy; fruitCnt = 0; }
  uint8_t r = FRUIT_FULL;
  if (fruitCnt < FRUITS_PER_DAY) {
    uint8_t s = trAtk, d = trDef, v = trSpe;
    if (!fruitRaise(item, s, d, v)) return FRUIT_MAXED;  // already maxed: not used up
    trAtk = s; trDef = d; trSpe = v;
    fruitCnt++;
    r = FRUIT_UP;
  }
  bag[item]--;
  lastFood = FOOD_BERRY;
  fullness = clamp100(fullness + 10);
  if (item == ITEM_FRUIT_GOLD) joy = 100;
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
  return r;
}

bool Pet::eatFish() {
  if (bag[ITEM_FISH] == 0 || ceremony != CER_NONE || isEgg() || sleeping) return false;
  bag[ITEM_FISH]--;
  lastFood = FOOD_BERRY;
  fullness = clamp100(fullness + 30);
  joy = clamp100(joy + 5);
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
  return true;
}

bool Pet::usePearl() {
  if (bag[ITEM_PEARL] == 0 || ceremony != CER_NONE || isEgg()) return false;
  bag[ITEM_PEARL]--;
  joy = 100;
  heartUntil = millis() + HEART_MS;
  addBond(2);
  save();
  return true;
}

void Pet::funDone() {
  if (ceremony != CER_NONE || isEgg() || vacant) return;
  energy = clamp100(energy - 5);
  joy = clamp100(joy + 6);
  addBond(1);
  registerCare();
  pendingSave = true;
}

bool Pet::buy(uint8_t item) {
  if (item >= ITEM_COUNT || !ITEM_PRICE[item] || points < ITEM_PRICE[item] || bag[item] >= 999) return false;
  points -= ITEM_PRICE[item];
  ptLog(*this, PT_SHOP, ITEM_PRICE[item]);
  bag[item]++;
  save();
  return true;
}

bool Pet::usePotion(uint8_t item) {
  if (item != ITEM_POTION_STR && item != ITEM_POTION_SPD && item != ITEM_POTION_END) return false;
  if (ceremony != CER_NONE || isEgg() || bag[item] == 0) return false;
  uint8_t &tr = (item == ITEM_POTION_STR) ? trAtk : (item == ITEM_POTION_SPD) ? trSpe : trDef;
  if (tr >= 100) return false;  // already maxed: not used up
  bag[item]--;
  tr = (tr + POTION_GAIN > 100) ? 100 : tr + POTION_GAIN;
  save();
  return true;
}

bool Pet::useMint() {
  if (bag[ITEM_MINT] == 0 || isEgg() || vacant || ceremony != CER_NONE) return false;
  bag[ITEM_MINT]--;
  uint8_t n = (uint8_t)random(NAT_COUNT - 1);  // one of the others: skips the current one
  if (n >= nature) n++;  // with an out-of-range one n stays below: that works too
  nature = n;
  save();
  return true;
}

bool Pet::useShinyCandy() {
  if (bag[ITEM_SHINY_CANDY] == 0 || isEgg() || vacant || ceremony != CER_NONE || shiny) return false;
  bag[ITEM_SHINY_CANDY]--;
  shiny = true;
  registerSpecies(speciesId);  // already registered: now also in the shiny pokedex
  save();
  return true;
}

bool Pet::hatchEgg(uint8_t kind) {
  if (!vacant || kind >= EGG_KINDS || bag[eggItem(kind)] == 0) return false;
  bag[eggItem(kind)]--;
  newEgg(kind);
  return true;
}

// ---------- points book ----------

void Pet::ptRoll() {
  uint16_t w = ptWeekOf(today());
  // the same week, or the previous one: the time went back a little on changing week (NTP); without this
  // the current week's book was emptied. With no clock (w 0: boot without a valid time until NTP),
  // neither: we don't know which week we're in
  if (w == 0 || ptNow.week == w || w + 1 == ptNow.week) return;
  bool hubo = false;
  for (int k = 0; k < PT_KINDS; k++) hubo |= ptNow.cat[k] != 0;
  if (ptNow.week && ptNow.week + 1 == w && hubo) {  // last week: for the summary
    ptLast = ptNow;
    ptReport = true;
  } else {
    ptLast = PtsWeek{};
    ptLast.week = w - 1;
  }
  ptNow = PtsWeek{};
  ptNow.week = w;
  pendingSave = true;
}

// the saved book: the current one, the one from before Pokemon GO Plus (7 entries, without PT_PGO) or the
// one from before the home reward (6, without PT_REWARD), with each number in its place. The size is
// checked: read as is, things got shifted
template <int N>
struct PtsOld { uint16_t week, dayIn[7], dayOut[7], cat[N], wins; };
template <int N>
static void ptFromOld(const uint8_t *raw, const uint8_t (&map)[N], PtsWeek &w) {
  PtsOld<N> v;
  memcpy(&v, raw, sizeof(v));
  w = PtsWeek{};
  w.week = v.week;
  memcpy(w.dayIn, v.dayIn, sizeof(w.dayIn));
  memcpy(w.dayOut, v.dayOut, sizeof(w.dayOut));
  for (int i = 0; i < N; i++) w.cat[map[i]] = v.cat[i];
  w.wins = v.wins;
}
static void ptLoad(Preferences &prefs, const char *key, PtsWeek &w) {
  static const uint8_t V1_CAT[6] = { PT_CHESS, PT_STEPS, PT_HOCKEY, PT_OTHER, PT_SHOP, PT_FUN };
  static const uint8_t V2_CAT[7] = { PT_CHESS, PT_STEPS, PT_HOCKEY, PT_REWARD, PT_OTHER, PT_SHOP, PT_FUN };
  static_assert(sizeof(PtsWeek) > sizeof(PtsOld<7>) && sizeof(PtsOld<7>) > sizeof(PtsOld<6>),
                "each saved book has to have a different size");
  uint8_t raw[sizeof(PtsWeek)];
  size_t n = prefs.getBytes(key, raw, sizeof(raw));
  if (n == sizeof(PtsWeek)) memcpy(&w, raw, sizeof(w));
  else if (n == sizeof(PtsOld<7>)) ptFromOld(raw, V2_CAT, w);
  else if (n == sizeof(PtsOld<6>)) ptFromOld(raw, V1_CAT, w);
}

static void ptAdd(uint16_t &v, int32_t n) { v = v + n > 65535 ? 65535 : v + n; }

// records n points from a source (PT_CHESS..PT_OTHER) or destination (PT_SHOP, PT_FUN)
static void ptLog(Pet &p, uint8_t src, int32_t n) {
  if (n <= 0 || src >= PT_KINDS) return;
  p.ptRoll();
  uint8_t wd = ptWeekday(p.dayNow());
  ptAdd(src < PT_SHOP ? p.ptNow.dayIn[wd] : p.ptNow.dayOut[wd], n);
  ptAdd(p.ptNow.cat[src], n);
}

void Pet::earn(int32_t n, uint8_t src) {
  points += n;
  if (points < 0) points = 0;
  ptLog(*this, src, n);
  pendingSave = true;
}

uint8_t Pet::hockey(uint16_t min) {
  if (!min) return 0;
  uint16_t hoy = dayNow();
  if (hockeyDay != hoy) { hockeyDay = hoy; hockeyMin = 0; hockeyPts = 0; }
  hockeyMin = hockeyMin + min > 999 ? 999 : hockeyMin + min;
  uint16_t total = hockeyMin / HOCKEY_MIN_PER_PT;
  if (total > HOCKEY_PTS_MAX) total = HOCKEY_PTS_MAX;
  uint8_t nuevo = total > hockeyPts ? total - hockeyPts : 0;
  hockeyPts = (uint8_t)total;
  if (nuevo) earn(nuevo, PT_HOCKEY);
  if (!isEgg() && !vacant && ceremony == CER_NONE) joy = clamp100(joy + 5);  // it's happy you do sport
  pendingSave = true;
  return nuevo;
}

uint8_t Pet::reward(uint8_t pts) {
  uint16_t hoy = dayNow();
  if (rewardDay != hoy) { rewardDay = hoy; rewardPts = 0; }
  uint8_t dar = pts;
  if (!dar) return 0;
  rewardPts = rewardPts + dar > 255 ? 255 : rewardPts + dar;
  earn(dar, PT_REWARD);
  if (!isEgg() && !vacant && ceremony == CER_NONE) joy = clamp100(joy + 5);  // it's happy to be congratulated
  pendingSave = true;
  return dar;
}

void Pet::pgoRollDay() {
  uint16_t hoy = dayNow();
  if (pgoDay == hoy) return;
  pgoDay = hoy;
  pgoCatch = pgoSpin = pgoFled = pgoActs = 0;
  pgoPts = pgoItems = 0;
}

void Pet::pgoResetCounts() {
  if (!pgoCatch && !pgoSpin && !pgoFled) return;
  pgoCatch = pgoSpin = pgoFled = 0;  // the points and items given today stay: the cap still holds
  pendingSave = true;
}

static void satInc(uint16_t &v) {
  if (v < 65535) v++;
}

uint8_t Pet::pgoEvent(uint8_t ev, uint8_t &item) {
  item = 0xFF;
  if (ev != PGP_EV_CAUGHT && ev != PGP_EV_FLED && ev != PGP_EV_SPUN) return 0;
  pgoRollDay();
  bool here = !isEgg() && !vacant && ceremony == CER_NONE;  // a companion that experiences it
  pendingSave = true;
  if (ev == PGP_EV_FLED) {
    satInc(pgoFled);
    if (here) joy = clamp100(joy - 1);  // a little sad, nothing more
    return 0;
  }
  if (ev == PGP_EV_CAUGHT) {
    satInc(pgoCatch);
    satInc(pgoActs);
    if (here) {
      joy = clamp100(joy + 2);
      addBond(1);  // already with its daily cap
    }
  } else {
    satInc(pgoSpin);
    satInc(pgoActs);
    if (pgoItems < PGO_ITEMS_MAX && random(PGO_ITEM_ONE_IN) == 0) {
      int r = random(100);  // candy, medicine or, sometimes, a potion
      item = r < 50 ? ITEM_CANDY : r < 80 ? ITEM_MEDICINE : r < 90 ? ITEM_POTION_STR : ITEM_POTION_SPD;
      give(item, 1);
      pgoItems++;
    }
  }
  uint32_t total = (uint32_t)pgoActs / PGO_ACT_PER_PT;
  if (total > PGO_PTS_MAX) total = PGO_PTS_MAX;
  uint8_t nuevo = total > pgoPts ? (uint8_t)(total - pgoPts) : 0;
  pgoPts = (uint8_t)total;
  if (nuevo) earn(nuevo, PT_PGO);
  return nuevo;
}

void Pet::addPoints(int32_t n) {
  ptLog(*this, PT_OTHER, n);
  points += n;
  if (points < 0) points = 0;
  save();
}

// after an ending: no companion (neither pet nor egg) until an egg is opened
void Pet::becomeVacant() {
  ceremony = CER_NONE;
  neglectTicks = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  megaUntil = 0;
  vacant = true;
  fromFarm = false;
  sick = false;
  sickMinutes = 0;
  sleeping = false;
  poops = 0;
  eggTaps = 0;
  save();
}

void Pet::addFriendDex(const uint8_t *bits, size_t n) {
  if (n > sizeof(dexFriend)) n = sizeof(dexFriend);
  bool nuevo = false;
  for (size_t i = 0; i < n; i++) {
    uint8_t b = bits[i];
    if (i == PET_DEX_BYTES - 1 && PET_DEX_MAX % 8) b &= (uint8_t)((1 << (PET_DEX_MAX % 8)) - 1);  // nothing beyond 1025
    if (b & ~dexFriend[i]) nuevo = true;
    dexFriend[i] |= b;
  }
  if (nuevo) pendingSave = true;
}

void Pet::friendPlay() {
  if (ceremony != CER_NONE || isEgg() || vacant) return;
  joy = clamp100(joy + 15);
  heartUntil = millis() + HEART_MS;
  addBond(3);
  registerCare();
  pendingSave = true;
}

void Pet::sportsDone(bool won) {
  if (ceremony != CER_NONE || isEgg() || vacant) return;
  energy = clamp100(energy - 6);
  joy = clamp100(joy + (won ? 12 : 5));
  if (won) heartUntil = millis() + HEART_MS;
  addBond(won ? 2 : 1);
  registerCare();
  pendingSave = true;
}

void Pet::play() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + (nature == NAT_PLAYFUL ? 30 : 25));  // makes the playful one happier
  playSeq++;
  energy = clamp100(energy - 10);
  fullness = clamp100(fullness - 5);
  heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
  save();
}

void Pet::screenNap(bool screenOff) {
  if (screenOff) {
    if (sleeping || isEgg() || ceremony != CER_NONE) return;
    sleeping = true;
    napping = true;
    save();  // with the screen off the write isn't noticed
  } else if (napping) {
    napping = false;
    if (sleeping && lastSeenEpoch && isNightMinute((int)((lastSeenEpoch / 60) % 1440))) {
      autoSlept = true;  // at night it isn't woken on power-up: it gets up in the morning
      pendingSave = true;
    } else if (sleeping) {
      sleeping = false;
      pendingSave = true;  // written when dimmed: saving now would freeze the touch for ~1 s
    }
  }
}

// discipline forges stamina: 3 h in a row of good care = +1
void Pet::forgeEndurance() {
  if (lowestStat() >= 40) {
    if (++goodTicks >= RES_GROW_MIN) {
      goodTicks = 0;
      if (trDef < 100) trDef++;
    }
  } else {
    goodTicks = 0;
  }
}

void Pet::toggleLight() {
  if (ceremony != CER_NONE) return;
  if (isEgg()) return;
  sleeping = !sleeping;
  autoSlept = false;  // the player decided it
  napping = false;
  save();
}

void Pet::nightCheck(int m, bool idle) {
  bool noche = isNightMinute(m);
  if (noche && !sleeping && idle && !isEgg() && ceremony == CER_NONE) {
    sleeping = true;  // nobody turned off its light: it goes to sleep by itself
    autoSlept = true;
    save();
  } else if (!noche && autoSlept) {
    autoSlept = false;  // in the morning it gets up by itself
    if (sleeping) sleeping = false;
    save();
  }
}

bool Pet::buyAccessory(uint8_t a) {
  if (a >= ACC_COUNT || (accOwned & (1 << a)) || points < ACC_PRICE[a]) return false;
  points -= ACC_PRICE[a];
  ptLog(*this, PT_SHOP, ACC_PRICE[a]);
  accOwned |= (1 << a);
  accWorn = a + 1;  // just bought: put on
  save();
  return true;
}

void Pet::wearAccessory(uint8_t a) {
  if (a >= ACC_COUNT || !(accOwned & (1 << a))) return;
  accWorn = (accWorn == a + 1) ? 0 : a + 1;
  save();
}

void Pet::clean() {
  if (ceremony != CER_NONE) return;
  poops = 0;
  hygiene = 100;
  if (nature == NAT_TIDY && !isEgg()) joy = clamp100(joy + 8);  // the tidy one loves a bath
  addBond(1);
  registerCare();
  save();
}

void Pet::caress() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 5);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
}

void Pet::stroke() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 8);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
}

// looks after itself up to half, one at a time: first eating, then washing
// (also if there are 2 poops: that's what makes it sick), resting and playing. It doesn't count
// as the player's care (neither streak nor bond). Silently: no animation or
// notice, which turned on the screen (with USB it's on the standby clock) and the speaker.
void Pet::autoCare() {
  if (ceremony != CER_NONE || isEgg() || sleeping) return;
  if (fullness < AUTO_CARE_FROM) {
    fullness = AUTO_CARE_LEVEL;
  } else if (hygiene < AUTO_CARE_FROM || poops >= 2) {
    if (hygiene < AUTO_CARE_LEVEL) hygiene = AUTO_CARE_LEVEL;
    poops = 0;
  } else if (energy < AUTO_CARE_FROM) {
    energy = AUTO_CARE_LEVEL;
  } else if (joy < AUTO_CARE_FROM) {
    joy = AUTO_CARE_LEVEL;
  } else {
    return;
  }
  pendingSave = true;
}

void Pet::selfRest() {
  if (ceremony != CER_NONE || isEgg() || sleeping) return;
  energy = clamp100(energy + 4);
}

void Pet::selfPlay() {
  if (ceremony != CER_NONE || isEgg() || sleeping || sick) return;
  joy = clamp100(joy + 4);
  energy = clamp100(energy - 1);
}

bool Pet::takeSelfMed() {
  if (!selfMed) return false;
  selfMed = false;
  return true;
}

void Pet::pester() {
  if (ceremony != CER_NONE || isEgg() || sleeping) return;
  joy = clamp100(joy - 6);
}

bool Pet::farmHarvest(int farmCount, uint8_t &pts, uint8_t &item) {
  pts = 0;
  item = 0xFF;
  uint32_t d = today();
  if (!d || d == harvestDay || (int)((lastSeenEpoch / 60) % 1440) < HARVEST_FROM_MIN) return false;
  harvestDay = d;
  if (farmCount <= 0) {
    pendingSave = true;
    return false;
  }
  pts = (uint8_t)(farmCount / HARVEST_PER > HARVEST_MAX ? HARVEST_MAX : farmCount / HARVEST_PER);
  if (farmCount >= 3) {  // with some company, they sometimes find something
    int r = random(100);
    if (r < 15) item = ITEM_CANDY;
    else if (r < 20) item = ITEM_MEDICINE;
  }
  earn(pts, PT_OTHER);
  if (item != 0xFF && bag[item] < 999) bag[item]++;
  save();
  return pts || item != 0xFF;
}

void Pet::eggTap() {
  if (!isEgg() || vacant) return;
  if (++eggTaps >= 3) hatch();
  else save();
}

PetMood Pet::mood() const {
  if (sleeping) return MOOD_SLEEPING;
  if (eating()) return MOOD_EATING;
  if (sick || lowestStat() < 25) return MOOD_SAD;
  return MOOD_HAPPY;
}

void Pet::save() {
  ticksSinceSave = 0;
  pendingSave = false;
  // the save already exists: without this, a restore that failed halfway (nvs_erase_all already deleted "init")
  // and then saved the one in RAM left NVS without "init", and the next boot started with an egg
  prefs.putBool("init", true);
  prefs.putUChar("full", fullness);
  prefs.putUChar("joy", joy);
  prefs.putUChar("ene", energy);
  prefs.putUChar("hyg", hygiene);
  prefs.putUChar("poop", poops);
  prefs.putBool("sick", sick);
  prefs.putBool("memb", fromFarm);
  prefs.putBool("vac", vacant);
  prefs.putInt("pts", points);
  prefs.putBytes("bag", bag, sizeof(bag));
  prefs.putUShort("rgdone", regionDone);
  prefs.putBool("ezreg", easyRegions);
  prefs.putUChar("rgopen", regionsOpen);
  prefs.putUShort("rgegg", regionEggs);
  prefs.putUInt("born", bornEpoch);
  prefs.putUInt("stp", stepsToday);
  prefs.putUInt("stpd", stepsDay);
  prefs.putUChar("stpp", stepPts);
  prefs.putUInt("mega", megaUntil);
  prefs.putUInt("stoned", stoneDay);
  prefs.putUInt("grd", grassDay);
  prefs.putUInt("grw", grassWeek);
  prefs.putUInt("grm", grassMonth);
  prefs.putBytes("gymb", badges, sizeof(badges));
  prefs.putUShort("gyml", leagueWon);
  prefs.putBytes("gymt", gymTry, sizeof(gymTry));
  prefs.putBytes("leagt", leagueTry, sizeof(leagueTry));
  prefs.putBool("stpj", stepJoy);
  prefs.putUChar("nat", nature);
  prefs.putUChar("acco", accOwned);
  prefs.putUChar("accw", accWorn);
  prefs.putBool("asl", autoSlept);
  prefs.putBool("nap", napping);  // otherwise after a reboot it wouldn't wake on power-up
  prefs.putUShort("gtk", goodTicks);  // the stamina streak: a reboot doesn't throw it away
  prefs.putUShort("lvf", lvFloor);
  prefs.putUInt("hday", harvestDay);
  prefs.putUChar("evoc", evoCount);
  prefs.putBool("evob", evoBoost);
  prefs.putUShort("raised", raisedCount);
  prefs.putUInt("stpt", stepsTotal);
  prefs.putUInt("chst", chessPtsTotal);
  prefs.putBytes("plot", plotAt, sizeof(plotAt));
  prefs.putUChar("plotw", plotWet);
  prefs.putUInt("qend", questEnd);
  prefs.putShort("qdex", questDex);
  prefs.putUShort("frday", fruitDay);
  prefs.putUChar("frcnt", fruitCnt);
  prefs.putUShort("chday", chessDay);
  prefs.putUShort("chwin", chessWinDay);
  prefs.putUInt("chseen", chessSeen);
  prefs.putUInt("funf", funFinds);
  prefs.putBytes("ptwk", &ptNow, sizeof(ptNow));  // (ptnow/ptlast: the old one, without hockey)
  prefs.putBytes("ptwl", &ptLast, sizeof(ptLast));
  prefs.putUShort("hkday", hockeyDay);
  prefs.putUShort("hkmin", hockeyMin);
  prefs.putUChar("hkpts", hockeyPts);
  prefs.putUShort("rwday", rewardDay);
  prefs.putUChar("rwpts", rewardPts);
  prefs.putUShort("pgday", pgoDay);
  prefs.putUShort("pgcat", pgoCatch);
  prefs.putUShort("pgspn", pgoSpin);
  prefs.putUShort("pgfle", pgoFled);
  prefs.putUShort("pgact", pgoActs);
  prefs.putUChar("pgpts", pgoPts);
  prefs.putUChar("pgitm", pgoItems);
  prefs.putBool("ptrep", ptReport);
  prefs.putUShort("sickm", sickMinutes);
  prefs.putUChar("wgt", weight);
  prefs.putUChar("gatk", geneAtk);
  prefs.putUChar("gdef", geneDef);
  prefs.putUChar("gspe", geneSpe);
  prefs.putUChar("tatk", trAtk);
  prefs.putUChar("tdef", trDef);
  prefs.putUChar("tspe", trSpe);
  prefs.putBool("shy", shiny);
  prefs.putBool("eshy", eggShiny);
  prefs.putBool("stpk", starterPick);
  prefs.putBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.putBytes("dexfr", dexFriend, sizeof(dexFriend));
  prefs.putBytes("fav", favReg, sizeof(favReg));
  prefs.putUInt("age", ageMinutes);
  prefs.putShort("dexn", speciesId);
  prefs.putShort("eggT2", eggTarget);
  prefs.putUChar("crack", eggTaps);
  prefs.putUChar("mist", careMistakes);
  prefs.putBool("sleep", sleeping);
  prefs.putUChar("lend", lastEnd);
  if (lastSeenEpoch) prefs.putUInt("seen", lastSeenEpoch);
  prefs.putBytes("dexreg", dexReg, sizeof(dexReg));
  prefs.putUShort("strk", streak);
  prefs.putUShort("bstrk", bestStreak);
  prefs.putUInt("cday", lastCareDay);
  prefs.putUChar("bond", bond);
  prefs.putUShort("medal", medals);
  prefs.putUShort("tmedal", totalMedals);
  prefs.putUShort("mstone", lastMilestone);
  prefs.putString("nick", nick);
}

void Pet::load() {
  fullness = prefs.getUChar("full", 80);
  joy = prefs.getUChar("joy", 80);
  energy = prefs.getUChar("ene", 80);
  hygiene = prefs.getUChar("hyg", 100);
  poops = prefs.getUChar("poop", 0);
  sick = prefs.getBool("sick", false);
  fromFarm = prefs.getBool("memb", false);
  vacant = prefs.getBool("vac", false);
  points = prefs.getInt("pts", START_POINTS);  // save from before the shop: START_POINTS
  prefs.getBytes("bag", bag, sizeof(bag));
  regionDone = prefs.getUShort("rgdone", 0);
  easyRegions = prefs.getBool("ezreg", false);
  regionsOpen = prefs.getUChar("rgopen", 1);
  if (regionsOpen < 1 || regionsOpen > REGION_COUNT) regionsOpen = 1;
  regionEggs = prefs.getUShort("rgegg", 0);
  bornEpoch = prefs.getUInt("born", 0);
  stepsToday = prefs.getUInt("stp", 0);
  stepsDay = prefs.getUInt("stpd", 0);
  stepPts = prefs.getUChar("stpp", 0);
  megaUntil = prefs.getUInt("mega", 0);
  stoneDay = prefs.getUInt("stoned", 0);
  grassDay = prefs.getUInt("grd", 0);
  grassWeek = prefs.getUInt("grw", 0);
  grassMonth = prefs.getUInt("grm", 0);
  prefs.getBytes("gymb", badges, sizeof(badges));
  leagueWon = prefs.getUShort("gyml", 0);
  prefs.getBytes("gymt", gymTry, sizeof(gymTry));
  prefs.getBytes("leagt", leagueTry, sizeof(leagueTry));
  stepJoy = prefs.getBool("stpj", false);
  nature = prefs.getUChar("nat", NAT_EASY);
  if (nature >= NAT_COUNT) nature = NAT_EASY;
  accOwned = prefs.getUChar("acco", 0);
  accWorn = prefs.getUChar("accw", 0);
  autoSlept = prefs.getBool("asl", false);
  napping = prefs.getBool("nap", false);
  goodTicks = prefs.getUShort("gtk", 0);
  lvFloor = prefs.getUShort("lvf", 0);
  harvestDay = prefs.getUInt("hday", 0);
  evoCount = prefs.getUChar("evoc", 0);
  evoBoost = prefs.getBool("evob", false);
  raisedCount = prefs.getUShort("raised", 0);
  stepsTotal = prefs.getUInt("stpt", stepsToday);
  chessPtsTotal = prefs.getUInt("chst", 0);
  prefs.getBytes("plot", plotAt, sizeof(plotAt));
  plotWet = prefs.getUChar("plotw", 0);
  questEnd = prefs.getUInt("qend", 0);
  questDex = prefs.getShort("qdex", 0);
  fruitDay = prefs.getUShort("frday", 0);
  fruitCnt = prefs.getUChar("frcnt", 0);
  chessDay = prefs.getUShort("chday", 0);
  chessWinDay = prefs.getUShort("chwin", 0);
  chessSeen = prefs.getUInt("chseen", chessPtsTotal);  // what came before doesn't count as today's
  funFinds = prefs.getUInt("funf", 0);
  ptLoad(prefs, "ptwk", ptNow);
  ptLoad(prefs, "ptwl", ptLast);
  hockeyDay = prefs.getUShort("hkday", 0);
  hockeyMin = prefs.getUShort("hkmin", 0);
  hockeyPts = prefs.getUChar("hkpts", 0);
  rewardDay = prefs.getUShort("rwday", 0);
  rewardPts = prefs.getUChar("rwpts", 0);
  pgoDay = prefs.getUShort("pgday", 0);
  pgoCatch = prefs.getUShort("pgcat", 0);
  pgoSpin = prefs.getUShort("pgspn", 0);
  pgoFled = prefs.getUShort("pgfle", 0);
  // saved before "pgact" existed: the counts were the whole day's
  uint32_t acts = (uint32_t)pgoCatch + pgoSpin;
  pgoActs = prefs.getUShort("pgact", acts > 65535 ? 65535 : (uint16_t)acts);
  pgoPts = prefs.getUChar("pgpts", 0);
  pgoItems = prefs.getUChar("pgitm", 0);
  ptReport = prefs.getBool("ptrep", false);
  sickMinutes = prefs.getUShort("sickm", 0);
  weight = prefs.getUChar("wgt", 0);
  geneAtk = prefs.getUChar("gatk", 0);
  geneDef = prefs.getUChar("gdef", 0);
  geneSpe = prefs.getUChar("gspe", 0);
  if (geneAtk == 0) {  // pet from before genes: a one-off roll now
    geneAtk = 90 + random(21);
    geneDef = 90 + random(21);
    geneSpe = 90 + random(21);
  }
  trAtk = prefs.getUChar("tatk", 0);
  trDef = prefs.getUChar("tdef", 0);
  trSpe = prefs.getUChar("tspe", 0);
  shiny = prefs.getBool("shy", false);
  eggShiny = prefs.getBool("eshy", false);
  starterPick = prefs.getBool("stpk", false);
  prefs.getBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.getBytes("dexfr", dexFriend, sizeof(dexFriend));
  prefs.getBytes("fav", favReg, sizeof(favReg));
  ageMinutes = prefs.getUInt("age", 0);
  if (prefs.isKey("dexn")) {
    speciesId = prefs.getShort("dexn", -1);
    eggTarget = prefs.getShort("eggT2", 4);
  } else {
    // migration from the version with flash indices (0-8)
    static const uint8_t OLD2DEX[9] = { 4, 5, 6, 1, 2, 3, 7, 8, 9 };
    int8_t old = prefs.getChar("spec", -1);
    speciesId = (old >= 0 && old < 9) ? OLD2DEX[old] : -1;
    int8_t oldT = prefs.getChar("eggT", 0);
    eggTarget = (oldT >= 0 && oldT < 9) ? OLD2DEX[oldT] : 4;
  }
  // saves from before it was counted: at least the current one
  if (raisedCount == 0 && speciesId >= 1) raisedCount = 1;
  eggTaps = prefs.getUChar("crack", 0);
  careMistakes = prefs.getUChar("mist", 0);
  sleeping = prefs.getBool("sleep", false);
  lastEnd = prefs.getUChar("lend", CER_NONE);
  prefs.getBytes("dexreg", dexReg, sizeof(dexReg));
  streak = prefs.getUShort("strk", 0);
  bestStreak = prefs.getUShort("bstrk", 0);
  lastCareDay = prefs.getUInt("cday", 0);
  bond = prefs.getUChar("bond", 0);
  medals = prefs.getUShort("medal", 0) & ~MED_RETIRED;
  totalMedals = prefs.getUShort("tmedal", 0);
  lastMilestone = prefs.getUShort("mstone", 0);
  prefs.getString("nick", nick, sizeof(nick));
  // seeding: the current pet counts as raised (old saves)
  if (speciesId >= 1) registerSpecies(speciesId);
}
