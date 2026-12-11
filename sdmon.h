#pragma once
#include <Arduino.h>

// TPK1 animated sprite (legacy format, fallback path). The project uses
// PMD/TPK2 (PmdMon) for everything; this path stays inactive if there's no NNN.bin on the SD card.
// The indexed data lives in PSRAM; the palette is RGB565.
struct SdMon {
  bool loaded = false;
  uint16_t w = 0, h = 0, frames = 0, frameMs = 100;
  uint8_t scale = 2;       // integer zoom factor when drawing
  uint16_t palCount = 0;
  uint16_t pal[256];
  uint8_t *data = nullptr;  // frames * w * h indices (0xFF = transparent)

  bool load(uint16_t dexNum, bool shiny = false);
  void unload();
};

// PMD sprite actions (TPK2 format)
enum : uint8_t {
  PMD_IDLE = 0, PMD_WALKL, PMD_WALKR, PMD_SLEEP, PMD_EAT, PMD_HURT,
  PMD_ATTACK, PMD_POSE, PMD_HOP, PMD_NOD, PMD_BREATH, PMD_SIT,
  PMD_NACTS
};

struct PmdAct {
  uint8_t w = 0, h = 0, frames = 0;
  uint8_t base = 0;  // row+1 of the lowest pixel (anchor by the feet, not the canvas)
  uint16_t ms[24];
  const uint8_t *data = nullptr;  // frames * w * h in the blob
};

// multi-action PMD sprite loaded from the SD card into PSRAM
struct PmdMon {
  bool loaded = false;
  uint8_t idleH = 0;  // height with pixels of the first Idle frame (see drawPmdActM)
  uint16_t palCount = 0;
  uint16_t pal[256];
  uint8_t *blob = nullptr;
  PmdAct acts[PMD_NACTS];

  bool load(uint16_t dexNum, bool shiny = false, bool mega = false);  // mega: /mons/m(s)NNN.bin
  void unload();
  bool has(uint8_t a) const { return loaded && a < PMD_NACTS && acts[a].frames > 0; }
};

// there's a shiny sprite of that species on the SD card (/mons/psNNN.bin; 10 species don't have one)
bool pmdHasShiny(uint16_t dexNum);

// gallery thumbnails (the whole thumbs.bin in PSRAM)
struct SdThumbs {
  bool loaded = false;
  uint8_t *data = nullptr;
  uint16_t count = 0;
  uint32_t size = 0;  // bytes read: bounds the file's offsets
  bool load();
  void unload();  // frees the blob: reload after receiving a new thumbs.bin
  const uint8_t *get(int16_t dex) const;  // blob: w,h,palCount,pal[],idx[]
};
extern SdThumbs thumbs;

// main screen background by the companion's region (/mons/bgN.bin,
// TPBG: "TPBG", u16 w, u16 h, RGB565). Whole in PSRAM; stored already tinted
// for the light (BG_DAY, warm BG_TWILIGHT, dark and blue BG_NIGHT). Only
// reread from the SD card when the region or light changes.
enum : uint8_t { BG_DAY = 0, BG_TWILIGHT, BG_NIGHT };
struct SdBg {
  uint16_t *px = nullptr;
  uint32_t cap = 0;  // pixels that fit in px (the allocation; w*h is what's there now)
  uint16_t w = 0, h = 0;
  int8_t region = -1;  // loaded region (0-8), -1 = none
  uint8_t tint = BG_DAY;
  bool load(int r, uint8_t tint);  // true if it ends up ready to draw
};
extern SdBg bg;

bool sdBegin();                 // mounts the SD card (SDMMC 1-bit), true if there's a card
bool sdSerialCommand(const String &line);  // PUT/LS over USB; true if it handles it
// a friend's recording for a message (voice.h), in PSRAM (ps_malloc; voicePlay frees it).
// nullptr if there's none (clip < 0, no SD card, no file or another format)
int16_t *sdLoadVoice(uint64_t friendPid, int clip, uint32_t &samples);
extern bool sdReady;
extern bool sdDirty;  // true after receiving files: reload the sprite
