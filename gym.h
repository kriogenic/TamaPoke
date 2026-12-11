#pragma once
#include "sport.h"

// Gyms (gyms.ino): team tournaments, no fighting. Each region has 8, in
// order, and at the end its league (elite four + champion). Each gym has a type and picks
// the 3 events that suit it best; it's played 3 against 3: each event, one on one, and
// whoever takes 2 wins. The data (leaders, badges, teams) is in gyms.h.

#define GYMS_PER_REGION 8
#define LEAGUE_SIZE 5  // elite four (4) + champion

// a gym's 3 events: the ones that favour its type most (and, on ties, one of
// the gym events before a tournament one, so they aren't always the same)
static inline void gymEvents(uint8_t type, uint8_t out[3]) {
  uint8_t ord[EV_COUNT];
  for (int i = 0; i < EV_COUNT; i++) ord[i] = (uint8_t)((EV_COUNT - 1 - i + type) % EV_COUNT);
  for (int a = 0; a < EV_COUNT; a++)  // by type advantage (stable)
    for (int b = a + 1; b < EV_COUNT; b++)
      if (typeBonus(ord[b], type) > typeBonus(ord[a], type)) {
        uint8_t t = ord[a];
        ord[a] = ord[b];
        ord[b] = t;
      }
  for (int i = 0; i < 3; i++) out[i] = ord[i];
}

// difficulty 0..: gym k of region r = r*8+k; the league ones, above the 8th
static inline uint8_t gymDifficulty(uint8_t region, uint8_t gym) { return region * GYMS_PER_REGION + gym; }
static inline uint8_t leagueDifficulty(uint8_t region, uint8_t member) {
  return region * GYMS_PER_REGION + GYMS_PER_REGION + member;
}

// cuanto se afloja a cada rival: genes de menos para sus tres pokemon. Hay equipos que van tan
// bien en sus pruebas que casi nadie les ganaba (Leon, Olivia...). Calibrado con
// tools/difficulty_sim.cpp: una granja normal gana cada gimnasio al menos el 80% de los intentos
// y a cada uno de la liga el 85%, en Kanto (1.5 puntos menos por region). A los que ya lo
// cumplian, 0. Por region: los 8 gimnasios y luego los 5 de la liga
static const uint8_t LEADER_EASE[9][GYMS_PER_REGION + LEAGUE_SIZE] = {
  {  0,  0,  0,  0,  0,  0,  0, 10,  0,  6,  0,  8,  0 },  // Kanto
  {  0,  0,  0,  0,  2,  0,  0,  0,  0,  0, 14,  0,  2 },  // Johto
  {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 },  // Hoenn
  {  0,  0,  0, 12,  4,  0,  0, 12,  0, 16, 12,  0,  0 },  // Sinnoh
  {  0,  0,  0,  0,  0,  4,  0,  8,  0, 12,  0, 12,  0 },  // Unova
  {  0,  0, 14,  2,  0,  0,  0,  0, 20,  0,  0,  0,  0 },  // Kalos
  {  0, 12,  0,  0,  0,  0,  0, 12,  0, 22,  0,  0, 12 },  // Alola
  {  0,  0,  4, 12,  0,  0, 14,  0,  4,  4,  2,  2, 40 },  // Galar
  {  0,  0,  0,  6,  0,  2,  0,  0,  0, 12, 20,  0,  0 },  // Paldea
};
static inline uint8_t gymEase(uint8_t region, uint8_t gym) {
  return region < 9 && gym < GYMS_PER_REGION ? LEADER_EASE[region][gym] : 0;
}
static inline uint8_t leagueEase(uint8_t region, uint8_t member) {
  return region < 9 && member < LEAGUE_SIZE ? LEADER_EASE[region][GYMS_PER_REGION + member] : 0;
}

// un pokemon del lider: mejores genes y mas entrenamiento cuanto mas avanzado el gimnasio, y
// ease genes de menos (LEADER_EASE)
static inline Athlete leaderAthlete(int16_t dex, uint8_t difficulty, uint8_t ease = 0) {
  Athlete a = athleteOf(dex);
  int g = 100 + (difficulty / 7 > 10 ? 10 : difficulty / 7) - ease;
  a.geneAtk = a.geneDef = a.geneSpe = (uint8_t)(g < 1 ? 1 : g);
  uint16_t tr = 8 + difficulty * 13 / 10;
  a.trAtk = a.trDef = a.trSpe = (uint8_t)(tr > 100 ? 100 : tr);
  return a;
}

// who does each event: the permutation (of 6) that gives the highest total stat. perm[i] =
// the team member doing event i
static inline void bestAssign(const Athlete team[3], const uint8_t ev[3], uint8_t perm[3]) {
  static const uint8_t P[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
  float mejor = -1;
  for (int p = 0; p < 6; p++) {
    float s = 0;
    for (int i = 0; i < 3; i++) s += athleteRating(team[P[p][i]], ev[i]);
    if (s > mejor) {
      mejor = s;
      for (int i = 0; i < 3; i++) perm[i] = P[p][i];
    }
  }
}

// the series goes to whoever takes at least 2 of the 3 (tied marks go to the player)
static inline bool wonRound(uint8_t ev, float mine, float theirs) {
  return eventLowerWins(ev) ? mine <= theirs : mine >= theirs;
}
