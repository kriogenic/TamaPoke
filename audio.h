#pragma once
#include <stdint.h>

// Game sound effects (queued, non-blocking). The order matches the
// SFX table in audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // tap / button
  SFX_EAT,      // eat
  SFX_PLAY,     // minigame point / hit
  SFX_HEART,    // likes it / petting
  SFX_HATCH,    // hatching
  SFX_EVOLVE,   // evolution
  SFX_MEDAL,    // medal / milestone
  SFX_DENY,     // action not allowed
  SFX_BYE,      // farewell
  SFX_LEVEL,    // level up
  SFX_COUNT
};

void audioBegin();          // init ES8311 + I2S + amplifier + audio task
void sfxPlay(uint8_t id);   // queues an effect (does not block the loop)
void audioSetEnabled(bool on);
bool audioEnabled();
// volume levels in settings (issue #9, like #21 upstream): 0 = high (the usual one),
// 1 = medium, 2 = low
#define VOL_LEVELS 3
void audioSetVolume(uint8_t level);  // saves the level to NVS
uint8_t audioVolume();
// square-wave amplitude for each level: about -8 dB and -17 dB below high
inline int16_t sfxAmp(uint8_t level) { return level == 1 ? 2000 : level >= 2 ? 700 : 5000; }
// the sound button cycles high, medium, low and off: the next one (VOL_LEVELS = off)
inline uint8_t volCycle(uint8_t cur) { return cur >= VOL_LEVELS ? 0 : cur + 1; }
void audioSetSleeping(bool sleeping);  // asleep: amplifier off
bool audioBusy();                      // an effect requested while idle (or a voice) may still be playing: don't sleep the CPU
void audioSetIdle(bool idle);          // no recent use: amplifier off (an effect turns it on for 4 s)
// a friend's voice (voice.h): n mono PCM samples at 16 kHz in PSRAM (ps_malloc). Plays after the
// pending effects, at the settings volume, also while the pet sleeps (whoever opens the mail asks
// for it), and the audio task frees it when done. false if it can't play now (sound off,
// queue full): then the caller frees it
bool voicePlay(int16_t *pcm, uint32_t n);
