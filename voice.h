#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "mail.h"  // MT_*, MAIL_PHRASES

// A friend's voice in the mail: when you open what they sent, their recording plays (if there is one). Each
// friend's recordings go on the SD card of whoever receives them, one per message:
//   /voice/<friend>/NN.wav   <friend> = the first 8 hex digits of their player number (as in MAIL INFO)
//   NN = 00-11 the postcard phrase (MAIL_PHRASES, in its order), 12 a visit, 13 a gift
// PCM WAV at 16 kHz, 16 bits, mono (tools/voice.py converts them and send_sd.py --dir uploads them).
// Pure logic, with tests in test/test_voice.cpp.

#define VOICE_CLIPS 14
#define VOICE_VISIT 12
#define VOICE_GIFT 13
#define VOICE_RATE 16000
#define VOICE_MAX_BYTES (12UL * VOICE_RATE * 2)  // 12 s: in PSRAM while playing

// which recording goes with a message: -1 none
inline int voiceClip(uint8_t type, uint8_t phrase) {
  if (type == MT_CARD) return phrase < MAIL_PHRASES ? phrase : -1;
  if (type == MT_VISIT) return VOICE_VISIT;
  if (type == MT_GIFT) return VOICE_GIFT;
  return -1;
}

inline void voicePath(char *out, size_t cap, uint64_t friendPid, int clip) {
  snprintf(out, cap, "/voice/%08lx/%02d.wav", (unsigned long)(friendPid >> 32), clip);
}

static inline uint32_t voiceLe32(const uint8_t *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static inline uint16_t voiceLe16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

// In the header (the first n bytes of a file of fileSize bytes), where the samples start
// and how many bytes they are. Only 16 kHz, 16-bit, mono PCM: anything else, false. The length is trimmed to what
// fits in the file and to VOICE_MAX_BYTES, in whole samples.
inline bool voiceWav(const uint8_t *h, size_t n, uint32_t fileSize, uint32_t &off, uint32_t &len) {
  if (n < 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return false;
  bool fmtOk = false;
  size_t p = 12;
  while (p + 8 <= n) {
    uint32_t sz = voiceLe32(h + p + 4);
    if (!memcmp(h + p, "fmt ", 4)) {
      if (sz < 16 || p + 8 + 16 > n) return false;
      const uint8_t *f = h + p + 8;
      fmtOk = voiceLe16(f) == 1 && voiceLe16(f + 2) == 1 && voiceLe32(f + 4) == VOICE_RATE && voiceLe16(f + 14) == 16;
      if (!fmtOk) return false;
    } else if (!memcmp(h + p, "data", 4)) {
      if (!fmtOk) return false;
      off = (uint32_t)(p + 8);
      if (off >= fileSize) return false;
      uint32_t hay = fileSize - off;
      len = sz < hay ? sz : hay;
      if (len > VOICE_MAX_BYTES) len = VOICE_MAX_BYTES;
      len &= ~1u;
      return len > 0;
    }
    if (sz > n) return false;  // a chunk longer than the header read: not what's expected
    p += 8 + sz + (sz & 1);    // chunks are padded to an even number
  }
  return false;
}
