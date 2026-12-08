#pragma once
#include <stdint.h>
#include <math.h>
#include "dex.h"

// Tournament (sports.ino): the events play themselves, no touching. What counts is what each
// pokemon is: its species' stats, its genes and training, its evolution stage, its
// type (each event favours some: swimming, water) and whether it's mega evolved. The rivals are two random species with random genes and training
// and each event has some luck: the strongest doesn't always win.
// Kept out of the sketch so it can be tested on the host.
enum : uint8_t {
  EV_SPRINT = 0, EV_HURDLES, EV_SWIM, EV_LONGJUMP, EV_HIGHJUMP,  // the tournament ones
  EV_LIFT, EV_CLIMB, EV_DIVE, EV_SKATE, EV_TORCH, EV_TRAIL,       // and the ones added in the gyms
  EV_COUNT
};

#define HU_N 5  // hurdles on the track
static inline float hurdlePos(int i) { return 0.15f + i * 0.16f; }  // 0.15 .. 0.79

struct Athlete {
  int16_t dex;
  uint8_t geneAtk, geneDef, geneSpe;  // 90..110 (% of the species stat)
  uint8_t trAtk, trDef, trSpe;        // 0..100 trained
  bool mega;
};

// 1 = first form, 2 = evolves from another, 3 = from one that already evolved. The
// legendaries count as final form.
static inline uint8_t evoStage(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return 1;
  if (DEX_TBL[dex].rarity == R_LEGENDARIO) return 3;
  uint8_t stage = 1;
  for (int vuelta = 0; vuelta < 3; vuelta++) {  // backwards, from form to form
    int16_t prev = 0;
    for (int16_t p = 1; p <= DEX_COUNT && !prev; p++)
      if (DEX_TBL[p].evolvesTo == dex) prev = p;
    for (int i = 0; i < NUM_DEX_BRANCHES && !prev; i++)
      if (DEX_BRANCHES[i].to == dex) prev = DEX_BRANCHES[i].from;
    if (!prev) break;
    stage++;
    dex = prev;
  }
  return stage > 3 ? 3 : stage;
}

// athlete of a species, with normal genes and untrained
static inline Athlete athleteOf(int16_t dex) {
  Athlete a = { dex, 100, 100, 100, 0, 0, 0, false };
  return a;
}

// rival: given species, random genes and training (u* in [0,1))
static inline Athlete rivalAthlete(int16_t dex, float uAtk, float uDef, float uSpe, float uTr) {
  Athlete a = athleteOf(dex);
  a.geneAtk = (uint8_t)(90 + uAtk * 21);
  a.geneDef = (uint8_t)(90 + uDef * 21);
  a.geneSpe = (uint8_t)(90 + uSpe * 21);
  a.trAtk = a.trDef = a.trSpe = (uint8_t)(uTr * 101);
  return a;
}

// type (the first) of each species: dex.h doesn't store it, but its accent colour is one
// per type (checked against all 1025)
enum : uint8_t {
  TY_NORMAL = 0, TY_FIRE, TY_WATER, TY_GRASS, TY_ELECTRIC, TY_ICE, TY_FIGHTING, TY_POISON, TY_GROUND,
  TY_FLYING, TY_PSYCHIC, TY_BUG, TY_ROCK, TY_GHOST, TY_DRAGON, TY_DARK, TY_STEEL, TY_FAIRY, TY_COUNT
};
static inline uint8_t typeOf(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return TY_NORMAL;
  switch (DEX_TBL[dex].accent) {
    case 0xEA87: return TY_FIRE;
    case 0x4C98: return TY_WATER;
    case 0x3C49: return TY_GRASS;
    case 0xBCA1: return TY_ELECTRIC;
    case 0x4DB8: return TY_ICE;
    case 0xA2A5: return TY_FIGHTING;
    case 0x8A73: return TY_POISON;
    case 0xB447: return TY_GROUND;
    case 0x7C78: return TY_FLYING;
    case 0xD28F: return TY_PSYCHIC;
    case 0x7CC4: return TY_BUG;
    case 0x9407: return TY_ROCK;
    case 0x6AD3: return TY_GHOST;
    case 0x5A98: return TY_DRAGON;
    case 0x5A6E: return TY_DARK;
    case 0x7C73: return TY_STEEL;
    case 0xD435: return TY_FAIRY;
    default: return TY_NORMAL;
  }
}

// colour of each type (dex.h's accent): medals and labels
static const uint16_t TYPE_COL[TY_COUNT] = { 0x8C4D, 0xEA87, 0x4C98, 0x3C49, 0xBCA1, 0x4DB8, 0xA2A5, 0x8A73, 0xB447,
                                             0x7C78, 0xD28F, 0x7CC4, 0x9407, 0x6AD3, 0x5A98, 0x5A6E, 0x7C73, 0xD435 };

// each event favours some types (swimming: water) and is hard for others (swimming: fire, rock).
// With the gym events, every type has at least one event where it has the advantage
struct TypeMod { uint8_t ev, type; float mul; };
static const TypeMod TYPE_MODS[] = {
  { 0, TY_ELECTRIC, 1.15f }, { 0, TY_FIGHTING, 1.10f }, { 0, TY_NORMAL, 1.05f },   // 100 m
  { 0, TY_ROCK, 0.90f }, { 0, TY_STEEL, 0.90f },
  { 1, TY_FIGHTING, 1.15f }, { 1, TY_BUG, 1.10f }, { 1, TY_GRASS, 1.05f },         // hurdles
  { 1, TY_ROCK, 0.90f }, { 1, TY_STEEL, 0.90f },
  { 2, TY_WATER, 1.25f }, { 2, TY_ICE, 1.10f }, { 2, TY_DRAGON, 1.05f },           // swimming
  { 2, TY_FIRE, 0.85f }, { 2, TY_ROCK, 0.85f }, { 2, TY_GROUND, 0.90f }, { 2, TY_STEEL, 0.90f },
  { 3, TY_FIGHTING, 1.15f }, { 3, TY_FLYING, 1.15f }, { 3, TY_BUG, 1.10f },        // long jump
  { 3, TY_NORMAL, 1.05f }, { 3, TY_ROCK, 0.90f }, { 3, TY_STEEL, 0.90f },
  { 4, TY_FLYING, 1.25f }, { 4, TY_PSYCHIC, 1.15f }, { 4, TY_FIGHTING, 1.10f },   // high jump
  { 4, TY_FAIRY, 1.05f }, { 4, TY_ROCK, 0.85f }, { 4, TY_STEEL, 0.85f }, { 4, TY_GROUND, 0.90f },
  { 5, TY_FIGHTING, 1.20f }, { 5, TY_STEEL, 1.15f }, { 5, TY_ROCK, 1.15f }, { 5, TY_GROUND, 1.10f },  // weightlifting
  { 5, TY_FLYING, 0.90f }, { 5, TY_FAIRY, 0.90f }, { 5, TY_BUG, 0.90f },
  { 6, TY_ROCK, 1.20f }, { 6, TY_GROUND, 1.15f }, { 6, TY_BUG, 1.10f }, { 6, TY_GRASS, 1.05f },      // climbing
  { 6, TY_WATER, 0.90f }, { 6, TY_STEEL, 0.90f },
  { 7, TY_WATER, 1.20f }, { 7, TY_PSYCHIC, 1.10f }, { 7, TY_FLYING, 1.10f }, { 7, TY_FAIRY, 1.10f }, // diving
  { 7, TY_FIRE, 0.85f }, { 7, TY_ROCK, 0.85f }, { 7, TY_STEEL, 0.90f },                             // (into the water)
  { 8, TY_ICE, 1.25f }, { 8, TY_FAIRY, 1.10f }, { 8, TY_PSYCHIC, 1.05f },                           // skating
  { 8, TY_FIRE, 0.85f }, { 8, TY_GRASS, 0.90f },
  { 9, TY_FIRE, 1.25f }, { 9, TY_DRAGON, 1.10f }, { 9, TY_NORMAL, 1.05f },                          // torch run
  { 9, TY_WATER, 0.90f }, { 9, TY_ICE, 0.90f },
  { 10, TY_DARK, 1.15f }, { 10, TY_GHOST, 1.15f }, { 10, TY_POISON, 1.10f }, { 10, TY_GRASS, 1.10f }, // cross
  { 10, TY_BUG, 1.05f }, { 10, TY_STEEL, 0.90f }, { 10, TY_ROCK, 0.90f },                             // country
};
static inline float typeBonus(uint8_t ev, uint8_t type) {
  for (unsigned i = 0; i < sizeof(TYPE_MODS) / sizeof(TYPE_MODS[0]); i++)
    if (TYPE_MODS[i].ev == ev && TYPE_MODS[i].type == type) return TYPE_MODS[i].mul;
  return 1.0f;
}

// what each event looks at: weight of HP, attack, defence and speed
static const float EV_W[EV_COUNT][4] = {
  { 0.00f, 0.25f, 0.00f, 0.75f },  // 100 m: mostly speed
  { 0.00f, 0.25f, 0.20f, 0.55f },  // hurdles: speed, drive and composure
  { 0.50f, 0.00f, 0.00f, 0.50f },  // swimming: speed and stamina (HP)
  { 0.00f, 0.50f, 0.00f, 0.50f },  // long jump: strength and speed
  { 0.00f, 0.65f, 0.00f, 0.35f },  // high jump: mostly strength
  { 0.10f, 0.60f, 0.30f, 0.00f },  // weightlifting: strength and composure
  { 0.00f, 0.40f, 0.20f, 0.40f },  // climbing: strength and agility
  { 0.00f, 0.30f, 0.30f, 0.40f },  // diving: technique
  { 0.00f, 0.20f, 0.00f, 0.80f },  // speed skating
  { 0.50f, 0.00f, 0.10f, 0.40f },  // torch run: stamina
  { 0.20f, 0.30f, 0.20f, 0.30f },  // cross country: a bit of everything
};

// ability for an event (a good athlete is around 100)
static inline float athleteRating(const Athlete &a, uint8_t ev) {
  const DexEntry &d = DEX_TBL[(a.dex >= 1 && a.dex <= DEX_COUNT) ? a.dex : 0];
  const float *w = EV_W[ev < EV_COUNT ? ev : 0];
  float base = w[0] * d.bHp + w[1] * d.bAtk * a.geneAtk / 100.0f + w[2] * d.bDef * a.geneDef / 100.0f +
               w[3] * d.bSpe * a.geneSpe / 100.0f;
  static const float ETAPA[4] = { 0.9f, 0.9f, 1.0f, 1.1f };
  // each ability, by its stat's weight (weights add up to 1): strength to attack, speed to
  // speed and endurance to HP and defence. All three at 100: +12% in any event
  float tr = w[0] * a.trDef + w[1] * a.trAtk + w[2] * a.trDef + w[3] * a.trSpe;
  float entreno = 1.0f + 0.12f * tr / 100.0f;
  return base * ETAPA[evoStage(a.dex)] * entreno * (a.mega ? 1.15f : 1.0f) * typeBonus(ev, typeOf(a.dex));
}

// performance on the day: the ability with +-15% luck (u in [0,1))
static inline float performance(float rating, float u) { return rating * (0.85f + 0.30f * u); }

// races and climbing: less time; jumps, lifting and diving: more
static inline bool eventLowerWins(uint8_t ev) {
  return ev <= EV_SWIM || ev == EV_CLIMB || ev == EV_SKATE || ev == EV_TORCH || ev == EV_TRAIL;
}
// what is counted: seconds, metres, kilos, points or minutes and seconds
enum : uint8_t { UNIT_SECS = 0, UNIT_METERS, UNIT_KG, UNIT_POINTS, UNIT_MINSEC };
static inline uint8_t eventUnit(uint8_t ev) {
  if (ev == EV_LONGJUMP || ev == EV_HIGHJUMP) return UNIT_METERS;
  if (ev == EV_LIFT) return UNIT_KG;
  if (ev == EV_DIVE) return UNIT_POINTS;
  if (ev == EV_TORCH || ev == EV_TRAIL) return UNIT_MINSEC;
  return UNIT_SECS;
}

// mark of a performance: seconds (races) or metres (jumps)
static inline float eventMark(uint8_t ev, float perf) {
  if (perf < 20) perf = 20;
  float m;
  switch (ev) {
    case EV_SPRINT: m = 7.0f + 500.0f / perf; return m > 25 ? 25 : m;
    case EV_HURDLES: m = 9.0f + 600.0f / perf; return m > 30 ? 30 : m;
    case EV_SWIM: m = 13.0f + 700.0f / perf; return m > 45 ? 45 : m;
    case EV_LONGJUMP: m = 2.0f + 4.6f * perf / 100.0f; return m < 2.5f ? 2.5f : (m > 9.0f ? 9.0f : m);
    case EV_LIFT:  // in steps of 5 kg
      m = 40.0f + 1.2f * perf;
      m = floorf(m / 5.0f) * 5.0f;
      return m < 30 ? 30 : (m > 300 ? 300 : m);
    case EV_CLIMB: m = 6.0f + 900.0f / perf; return m > 60 ? 60 : m;     // 15 m wall
    case EV_DIVE: m = 20.0f + 0.6f * perf; return m > 100 ? 100 : m;     // judges' points
    case EV_SKATE: m = 30.0f + 1200.0f / perf; return m > 90 ? 90 : m;  // 500 m
    case EV_TORCH: m = 480.0f + 30000.0f / perf; return m > 1800 ? 1800 : m;  // 3000 m
    case EV_TRAIL: m = 120.0f + 9000.0f / perf; return m > 900 ? 900 : m;     // 1 km with obstacles
    default:  // high jump: the bar goes up 5 cm at a time
      m = 0.7f + perf / 100.0f;
      m = floorf(m * 20.0f + 0.001f) / 20.0f;
      return m < 0.8f ? 0.8f : (m > 2.45f ? 2.45f : m);
  }
}

// the player's place (1..3): races, less is better; jumps, more is better. Ties
// go to the player
static inline uint8_t playerPlace(float me, float a, float b, bool lowerWins) {
  uint8_t place = 1;
  if (lowerWins) {
    if (a < me) place++;
    if (b < me) place++;
  } else {
    if (a > me) place++;
    if (b > me) place++;
  }
  return place;
}
