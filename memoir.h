#pragma once
#include "pet.h"

// Memory album: one page (MemRec) for each companion whose story ended
// (farewell, ran away, released or sent to the farm), on the SD card (/memoir.bin, one
// after another). Without an SD card nothing is saved.
bool memoirAdd(const MemRec &r);
int memoirCount();
bool memoirGet(int i, MemRec &r);  // 0 = the most recent
bool memoirWipe();                 // new game: deletes them all
