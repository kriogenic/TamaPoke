#pragma once
#include <stdint.h>

// Power policy. Everything that decides how hard the board works lives here as
// pure functions (no hardware), so they can be tested on the PC (test/test_power.cpp).
//
// Where the battery goes: the AMOLED display (brightness and content), the CPU while
// it draws and pushes the canvas over QSPI (~70 ms of every 100 at 10 fps), the speaker
// amplifier if it's on without playing, and the main loop's wake-ups.

// Inactivity steps (ms since the last touch or visible event)
#define POWER_CALM_MS 60000UL   // after this time, a bit less is drawn
#define POWER_DIM1_MS 90000UL   // display dimmed
#define POWER_DIM2_MS 300000UL  // display nearly off

enum DimStage : uint8_t { DIM_AWAKE = 0, DIM_LOW = 1, DIM_OFF = 2 };

struct PowerCtx {
  uint32_t idleMs;    // ms without interaction
  bool screenOff;     // turned off with the PWR button
  bool sleeping;      // the pet is asleep
  bool usb;           // external power
  bool charging;
  int batPct;         // 0-100, -1 if there's no battery
  uint8_t userDim;    // brightness level chosen in settings: 0 = high (the usual one), 1 = medium, 2 = low
  bool radioHold;     // a connection that can't be dropped (Pokemon GO Plus, pgp.h)
};

// settings brightness levels (ported from socquique#34): the percentage is
// applied to all the brightness values below, including the standby clock
#define BRIGHT_LEVELS 3
inline uint8_t userBrightPct(uint8_t userDim) { return userDim == 1 ? 60 : userDim >= 2 ? 30 : 100; }

// ms desde `last`, sin desbordar si `last` es posterior a `now` (un toque atendido despues de
// leer el reloj al principio del bucle): se tomaba como 49 dias de inactividad y el panel
// pasaba un instante a brillo 8 en cada toque. Hasta 1 min de adelanto: una vuelta del bucle que se
// para >= 1 s (guardar en NVS, el I2C del tactil que espera 1000 ms) y luego atiende el toque daba
// "49 dias sin tocar": con bateria se apagaba la pantalla justo al tocarla
inline uint32_t idleSince(uint32_t now, uint32_t last) {
  int32_t d = (int32_t)(now - last);
  return d < 0 && d > -60000 ? 0 : now - last;  // un adelanto cuenta como "ahora"; 25 dias sin tocar siguen siendo 25 dias
}

inline uint8_t dimStageFor(uint32_t idleMs) {
  return idleMs > POWER_DIM2_MS ? DIM_OFF : idleMs > POWER_DIM1_MS ? DIM_LOW : DIM_AWAKE;
}

// low battery: save more (only if it really runs on the battery)
inline bool batteryLow(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 20 && !c.charging && !c.usb; }
inline bool batteryCritical(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 10 && !c.charging && !c.usb; }

// standby clock: plugged in and untouched (90 s), the screen switches to a big
// clock instead of dimming until nearly off
inline bool standbyClock(const PowerCtx &c) {
  return c.usb && !c.screenOff && dimStageFor(c.idleMs) >= DIM_LOW;
}

// panel brightness (0-255): the usual, capped when the battery is low
// and scaled by the level chosen in settings
inline uint8_t brightnessFor(const PowerCtx &c) {
  if (c.screenOff) return 0;
  uint8_t t;
  if (standbyClock(c)) {
    t = c.sleeping ? 12 : 45;  // clock: readable, and very soft at night
  } else {
    uint8_t stage = dimStageFor(c.idleMs);
    t = c.sleeping ? 25 : (c.usb ? 180 : 145);
    if (stage == DIM_LOW) t = c.sleeping ? 10 : 60;
    else if (stage == DIM_OFF) t = 8;
    if (batteryCritical(c) && t > 60) t = 60;
    else if (batteryLow(c) && t > 100) t = 100;
  }
  if (c.userDim) {  // the chosen level scales everything, never below 2 (0 would be screen off)
    t = (uint8_t)((uint16_t)t * userBrightPct(c.userDim) / 100);
    if (t < 2) t = 2;
  }
  return t;
}

// ms between frames; 0 = nothing is drawn (screen off). Each frame costs a full render
// and pushing the canvas over QSPI, and the panel only changes if redrawn.
inline uint32_t frameIntervalMs(const PowerCtx &c) {
  if (c.screenOff) return 0;
  uint32_t ms;
  uint8_t stage = dimStageFor(c.idleMs);
  if (stage == DIM_OFF) ms = 1000;
  else if (c.sleeping && c.idleMs > POWER_CALM_MS) ms = 500;  // asleep and untouched: almost nothing moves
  else if (stage == DIM_LOW) ms = 250;
  else ms = c.idleMs > POWER_CALM_MS ? 150 : 100;
  if (batteryLow(c)) ms *= 2;
  return ms;
}

// the speaker amplifier draws power when idle: it's only kept on while
// someone might be playing
inline bool amplifierWanted(const PowerCtx &c) {
  return !c.screenOff && !c.sleeping && dimStageFor(c.idleMs) == DIM_AWAKE;
}

// main loop pause on a pass that doesn't draw
inline uint32_t idleDelayMs(const PowerCtx &c) { return c.screenOff ? 20 : 1; }

// with the screen off, or nearly off (5 min untouched), and without USB the CPU sleeps (light
// sleep) between frames and polls; with USB it doesn't: the SD card's serial port would be lost
inline bool lightSleepAllowed(const PowerCtx &c) {
  return !c.usb && (c.screenOff || dimStageFor(c.idleMs) == DIM_OFF);
}
#define POWER_SLEEP_MS 200  // length of each sleep; a touch wakes it earlier

// the CPU really sleeps if it can and nothing prevents it: with the Pokemon GO Plus on, a light
// sleep would cut the Bluetooth link to the phone. Only that: the screen still turns off and Wi-Fi follows
// the netStayOnline rule (on battery with the screen off, off), which costs much more
inline bool cpuSleepAllowed(const PowerCtx &c) { return lightSleepAllowed(c) && !c.radioHold; }

// the network stays connected (the phone gives points and steps, Stack-chan talks to it): always with USB;
// on battery while the board is awake, that is, exactly when it can't light sleep.
// As soon as it can sleep (nearly off or off with PWR) the radio turns off: never both at once
inline bool netStayOnline(const PowerCtx &c) { return !lightSleepAllowed(c); }

// touch wakes the CPU and turns on the screen, unless it was turned off with the PWR button (or face
// down): in a pocket it turned itself on and wasted battery. Then only the button turns it on
inline bool touchWakes(const PowerCtx &c) { return !c.screenOff; }

// on battery and 5 min untouched (already nearly off) the screen turns itself off, just like with the
// PWR button: the pet goes to sleep (asleep it barely loses stats) and only the button turns it back
// on. Plugged in it doesn't: the standby clock stays. `noUsbMs` = how long it has been without USB continuously:
// a single "no USB" may be a failed PMU reading
#define POWER_AUTO_OFF_BAT_MS 30000UL
inline bool autoScreenOff(const PowerCtx &c, uint32_t noUsbMs) {
  return !c.usb && !c.screenOff && noUsbMs >= POWER_AUTO_OFF_BAT_MS && dimStageFor(c.idleMs) == DIM_OFF;
}

// PWR button: `reg` is the PMU alert register holding the short press (-1 if the I2C read
// failed) and `mask` its bit. A failed read isn't a press: the library stored it
// as 0xFF, every alert at once, and the screen turned itself on (or off)
inline bool pwrShortFromIrq(int reg, uint8_t mask) { return reg >= 0 && (reg & mask); }

// how often the battery is read over I2C
inline uint32_t powerCacheMs(const PowerCtx &c) {
  return (c.screenOff || dimStageFor(c.idleMs) == DIM_OFF) ? 10000 : 2000;
}
