#pragma once
#include <stdint.h>
#include <math.h>

// Shakes from the accelerometer (QMI8658), in g. Without depending on the
// hardware: the sketch passes it each reading and it decides here.
//
// A "peak" is going beyond 1 g (gravity, at rest) by more than SHAKE_PEAK_G and
// coming back below SHAKE_RESET_G (hysteresis: a single shake doesn't count
// as several). Moving the board from side to side gives a peak at each end.
//   SHAKE_SOFT: SHAKE_PEAKS peaks within SHAKE_WIN_MS (shaking the egg)
//   SHAKE_HARD: SHAKE_HARD_PEAKS strong peaks (>= SHAKE_HARD_G) within
//               SHAKE_HARD_WIN_MS (shaking it hard: it gets dizzy)
#define SHAKE_PEAK_G 0.8f
#define SHAKE_RESET_G 0.35f
#define SHAKE_HARD_G 1.8f
#define SHAKE_PEAKS 3
#define SHAKE_WIN_MS 1000
#define SHAKE_HARD_PEAKS 4
#define SHAKE_HARD_WIN_MS 1500

enum : uint8_t { SHAKE_NONE = 0, SHAKE_SOFT = 1, SHAKE_HARD = 2 };  // bits

struct ShakeDetector {
  bool inPeak = false;
  float peakMax = 0;
  uint32_t soft[SHAKE_PEAKS] = { 0 };       // times of the latest peaks
  uint32_t hard[SHAKE_HARD_PEAKS] = { 0 };  // and of the latest strong peaks
  uint8_t nSoft = 0, nHard = 0;

  // a reading (in g) at instant ms; returns SHAKE_* (bits)
  uint8_t feed(float ax, float ay, float az, uint32_t ms) {
    float dev = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);
    if (!inPeak) {
      if (dev >= SHAKE_PEAK_G) {
        inPeak = true;
        peakMax = dev;
      }
      return SHAKE_NONE;
    }
    if (dev > peakMax) peakMax = dev;
    if (dev >= SHAKE_RESET_G) return SHAKE_NONE;
    inPeak = false;  // end of the peak: it counts
    uint8_t ev = SHAKE_NONE;
    if (push(soft, nSoft, SHAKE_PEAKS, ms, SHAKE_WIN_MS)) {
      ev |= SHAKE_SOFT;
      nSoft = 0;
    }
    if (peakMax >= SHAKE_HARD_G && push(hard, nHard, SHAKE_HARD_PEAKS, ms, SHAKE_HARD_WIN_MS)) {
      ev |= SHAKE_HARD;
      nHard = 0;
    }
    return ev;
  }

private:
  // records a peak; true if there are already n inside the window
  static bool push(uint32_t *t, uint8_t &cnt, uint8_t n, uint32_t ms, uint32_t win) {
    if (cnt == n) {  // full: the oldest is dropped
      for (uint8_t i = 1; i < n; i++) t[i - 1] = t[i];
      cnt--;
    }
    t[cnt++] = ms;
    return cnt == n && ms - t[0] <= win;
  }
};
