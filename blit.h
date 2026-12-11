#pragma once
#include <stdint.h>

// Joins adjacent pixels of the same colour in a sprite row: one fillRect
// per run instead of one per pixel (the result on screen is identical).
// key(c) gives the colour key of pixel c, or -1 if transparent;
// emit(c0, len, key) receives each opaque run.
template <class Key, class Emit>
inline void forRuns(int w, Key key, Emit emit) {
  int c = 0, k = w > 0 ? key(0) : -1;
  while (c < w) {
    int c0 = c, kn = k;
    while (++c < w && (kn = key(c)) == k) {}
    if (k >= 0) emit(c0, c - c0, k);
    k = kn;  // the key that ended the run opens the next one: not read again
  }
}

// key of an indexed pixel: -1 = transparent (0xFF); in silhouette all
// opaque pixels share a key (they're painted in the same ink colour)
inline int indexedKey(uint8_t idx, bool sil) { return idx == 0xFF ? -1 : (sil ? 0 : idx); }

// same for the character maps: '.' is transparent and the rest, its character
// (unsigned: spriteColor() gets it back with (char)key)
inline int charKey(char ch, bool sil) { return ch == '.' ? -1 : (sil ? 0 : (unsigned char)ch); }
