#pragma once
#include <stdint.h>
#include <math.h>

// Steps from the accelerometer (|a| in g), without depending on the hardware: the
// sketch passes it each sample from the QMI8658's FIFO with its instant.
//
// The QMI8658's own pedometer isn't used: on this board it enables fine but
// never counts (tried with five configurations, among them those of the
// SensorLib examples; ShadowEnemyx/TamaPoke reached the same conclusion). The detection
// is the one from its imu.cpp (MIT): a slow baseline of |a|; a step is a positive
// impulse of more than STEP_PEAK_G that then comes back below STEP_RESET_G
// (the rebound of the same step doesn't count again), with STEP_MIN_GAP_MS to
// STEP_MAX_GAP_MS between steps. Until two in a row at that rhythm are seen nothing
// counts (a single knock isn't walking); then both count.
// Here the baseline goes by time and not by sample, so it doesn't matter whether it reads at
// 25 Hz or 62.5 Hz (there it was read every ~40 ms).
#define STEP_PEAK_G 0.085f
#define STEP_RESET_G 0.025f
#define STEP_CALM_G 0.08f          // below this, the baseline follows |a| quickly
#define STEP_TAU_CALM_MS 310.0f    // baseline time constants
#define STEP_TAU_MOVE_MS 1580.0f
#define STEP_MIN_GAP_MS 280
#define STEP_MAX_GAP_MS 1400
#define STEP_SETTLE_MS 400         // at the start, only the baseline is adjusted

struct StepDetector {
  float base = 0;
  bool inPeak = false;
  bool started = false;
  uint32_t first = 0, lastT = 0, lastPeak = 0;
  uint8_t cadence = 0;     // consecutive steps with rhythm (1 = only the first)
  uint32_t total = 0;      // steps counted since boot (diagnostics)
  uint16_t pending = 0;    // counted and not yet collected with take()

  // a sample (|a| in g) at instant ms; returns the new steps (0, 1 or 2)
  uint16_t feed(float mag, uint32_t ms) {
    if (!started) {
      started = true;
      base = mag;
      first = lastT = ms;
      return 0;
    }
    int32_t dt = (int32_t)(ms - lastT);
    if (dt < 0) dt = 0;  // reconstructed instants that overlap: no advance
    lastT = ms;
    float signal = mag - base;
    float tau = fabsf(signal) < STEP_CALM_G ? STEP_TAU_CALM_MS : STEP_TAU_MOVE_MS;
    base += (mag - base) * (1.0f - expf(-(float)dt / tau));
    if (ms - first < STEP_SETTLE_MS) return 0;

    if (inPeak) {  // the impulse has to die down before the next one
      if (signal <= STEP_RESET_G) inPeak = false;
      return 0;
    }
    if (signal < STEP_PEAK_G) return 0;  // only the positive knock, not the rebound
    inPeak = true;

    uint32_t gap = lastPeak ? ms - lastPeak : 0;
    if (lastPeak && gap < STEP_MIN_GAP_MS) return 0;
    lastPeak = ms;
    if (!gap || gap > STEP_MAX_GAP_MS) {  // first of a run: not walking yet
      cadence = 1;
      return 0;
    }
    uint16_t n = cadence == 1 ? 2 : 1;  // once confirmed, the first counts too
    if (cadence < 255) cadence++;
    total += n;
    pending = pending + n > 60000 ? 60000 : (uint16_t)(pending + n);
    return n;
  }

  // the steps counted since last time
  uint16_t take() {
    uint16_t n = pending;
    pending = 0;
    return n;
  }
};
