#pragma once
#include <Arduino.h>
#include "pet.h"

// Farm: the companions stored on the SD card (there they keep growing, healthy and at
// 1/FARM_GROWTH_DIV speed, without evolving). One file per
// individual, /farm/fNNNN.bin with its PetRec, named by species: since there can't
// be two of the same species, the name already guarantees no repeats.
// No SD card, no farm (farmReady() false).

struct FarmEntry {
  int16_t speciesId;
  bool shiny;
  uint32_t ageMinutes, farmEpoch;  // age on entering and when it entered (grows there, see farmAge)
  char nick[12];
  uint8_t evoCount;  // times it has evolved (for its level)
};
// today's level (at local time `now`): on the farm it rises too, more slowly
static inline uint16_t farmLevel(const FarmEntry &e, uint32_t now) {
  return levelOf(e.speciesId, e.evoCount, farmAge(e.ageMinutes, e.farmEpoch, now));
}

bool farmLoad(Pet &p);                 // reads the index from the SD card and fills p.farmReg
bool farmReady();                      // there is an SD card (and so a farm)
int farmCount();
const FarmEntry &farmAt(int i);        // sorted by species
bool farmPut(Pet &p, const PetRec &r); // stores (or replaces) and marks it in p.farmReg
bool farmTake(Pet &p, int16_t dex, PetRec &out);  // reads it, deletes it and unmarks it
bool farmWipe(Pet &p);                 // deletes every stored companion (new game); false if one couldn't be
bool farmPeek(int16_t dex, PetRec &out);          // only reads it (gyms: genes and training)
