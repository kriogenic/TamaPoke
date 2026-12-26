#pragma once
#include <stdint.h>
#include "linkproto.h"  // LINK_NAME

// Photos with friends (Meet): one per friend per day, the first time they meet (friend_play.ino).
// On the SD card (/friends.bin, one after another), like the memory album. Without an SD card there are no photos.
#define PHOTO_VER 1
struct FriendPhoto {
  uint8_t ver, myShiny, frShiny, pad;
  int16_t mySpecies, frSpecies;  // 0 = egg or none
  uint32_t epoch;                // local time; 0 = unknown
  char name[LINK_NAME + 1];      // the owner of the other board
};

bool photoAdd(const FriendPhoto &p);
int photoCount();
bool photoGet(int i, FriendPhoto &p);  // 0 = the most recent
bool photoWipe();                      // new game: deletes them all
