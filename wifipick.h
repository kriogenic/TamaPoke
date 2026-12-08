#pragma once
#include <stdint.h>
#include <string.h>

// Up to three saved Wi-Fi networks (home, school, the phone...). With more than one
// it scans and tries the visible ones, from strongest to weakest signal. If none
// is visible, it tries one blind (the last one it connected to, or the
// first saved): it may be a hidden network, which doesn't show in the scan.
// No hardware, so it can be tested on the PC; scanning and connecting are in
// wifisync.cpp.
#define WIFI_SLOTS 3

// saved: name of each slot ("" or nullptr = empty); seen/rssi: what was scanned.
// Leaves in out the slots to try, in order, and returns how many there are.
inline uint8_t wifiOrder(const char *const saved[WIFI_SLOTS], const char *const *seen, const int16_t *rssi,
                         int nSeen, int8_t lastGood, uint8_t out[WIFI_SLOTS]) {
  int16_t best[WIFI_SLOTS];
  bool visible[WIFI_SLOTS] = { false };
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    best[i] = INT16_MIN;
    if (!saved[i] || !saved[i][0]) continue;
    for (int j = 0; j < nSeen; j++) {  // the same name can appear several times (several access points)
      if (!seen[j] || strcmp(seen[j], saved[i]) != 0) continue;
      visible[i] = true;
      if (rssi[j] > best[i]) best[i] = rssi[j];
    }
  }
  uint8_t n = 0;
  for (;;) {  // the visible ones, strongest signal first (on a tie, the lowest slot)
    int8_t m = -1;
    for (uint8_t i = 0; i < WIFI_SLOTS; i++)
      if (visible[i] && (m < 0 || best[i] > best[m])) m = (int8_t)i;
    if (m < 0) break;
    out[n++] = (uint8_t)m;
    visible[m] = false;
  }
  if (n) return n;
  if (lastGood >= 0 && lastGood < WIFI_SLOTS && saved[lastGood] && saved[lastGood][0]) {
    out[0] = (uint8_t)lastGood;
    return 1;
  }
  for (uint8_t i = 0; i < WIFI_SLOTS; i++) {
    if (saved[i] && saved[i][0]) {
      out[0] = i;
      return 1;
    }
  }
  return 0;
}

// what was scanned, for the portal's list: one index per name (the one with its best signal), without the
// hidden ones (no name), from strongest to weakest signal, at most max. Returns how many
inline uint8_t wifiNearby(const char *const *seen, const int16_t *rssi, int nSeen, uint8_t *out, uint8_t max) {
  if (nSeen > 255) nSeen = 255;
  uint8_t n = 0;
  while (n < max) {
    int m = -1;
    for (int j = 0; j < nSeen; j++) {
      if (!seen[j] || !seen[j][0]) continue;
      bool ya = false;
      for (uint8_t k = 0; k < n && !ya; k++) ya = strcmp(seen[out[k]], seen[j]) == 0;
      if (!ya && (m < 0 || rssi[j] > rssi[m])) m = j;
    }
    if (m < 0) break;
    out[n++] = (uint8_t)m;
  }
  return n;
}
