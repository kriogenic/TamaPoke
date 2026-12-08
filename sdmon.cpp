#include "sdmon.h"
#include "pin_config.h"
#include "voice.h"
#include <FS.h>
#include <SD_MMC.h>

bool sdReady = false;
bool sdDirty = false;
SdThumbs thumbs;
SdBg bg;

bool PmdMon::load(uint16_t dexNum, bool shiny, bool mega) {
  unload();
  if (!sdReady) return false;

  char path[28];
  const char *pre = mega ? "m" : "p";
  snprintf(path, sizeof(path), "/mons/%s%s%03u.bin", pre, shiny ? "s" : "", dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // no shiny PMD: use the normal one
    snprintf(path, sizeof(path), "/mons/%s%03u.bin", pre, dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) return false;

  uint32_t size = f.size();
  if (size < 7 || size > 3UL * 1024 * 1024) { f.close(); return false; }
  blob = (uint8_t *)ps_malloc(size);
  if (!blob || f.read(blob, size) != size || memcmp(blob, "TPK2", 4) != 0) {
    if (blob) { free(blob); blob = nullptr; }
    f.close();
    return false;
  }
  f.close();

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  for (uint8_t i = 0; i < nActs && p + 4 <= end; i++) {
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    if (id >= PMD_NACTS || nf > 24) { unload(); return false; }
    // checks that ms[] and the frame data fit in the blob (truncated file)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || p + bytes > end) { unload(); return false; }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      if (a.ms[k] == 0) a.ms[k] = 100;  // never 0: pmdFrameAt() would spin without advancing
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // lowest row with content in any frame: anchor by the feet
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  // real height of the pet standing still (first Idle frame), without the canvas margin
  idleH = 0;
  const PmdAct &q = acts[PMD_IDLE];
  int r0 = -1, r1 = -1;
  for (int r = 0; q.frames && r < q.h; r++)
    for (int c = 0; c < q.w; c++)
      if (q.data[r * q.w + c] != 0xFF) { if (r0 < 0) r0 = r; r1 = r; break; }
  if (r0 >= 0) idleH = r1 - r0 + 1;
  loaded = true;
  Serial.printf("loaded %s (%u KB)\n", path, size / 1024);
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

void SdThumbs::unload() {
  if (data) { free(data); data = nullptr; }
  loaded = false;
  count = 0;
  size = 0;
}

bool SdThumbs::load() {
  unload();  // reload without leaking the previous blob
  if (!sdReady) return false;
  File f = SD_MMC.open("/mons/thumbs.bin", FILE_READ);
  if (!f) {
    Serial.println("no thumbs.bin (gallery without thumbnails)");
    return false;
  }
  uint32_t sz = f.size();
  // bounds the size: avoids an absurd ps_malloc with a corrupted file
  if (sz < 10 || sz > 2UL * 1024 * 1024) {
    Serial.println("thumbs.bin invalid (size)");
    f.close();
    return false;
  }
  data = (uint8_t *)ps_malloc(sz);
  if (!data || f.read(data, sz) != sz || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs.bin invalid");
    if (data) { free(data); data = nullptr; }
    f.close();
    return false;
  }
  f.close();
  memcpy(&count, data + 4, 2);
  // the offset table (one per species) must fit entirely in what was read
  if ((uint32_t)6 + 4UL * count > sz) {
    Serial.println("thumbs.bin invalid (offset table)");
    unload();
    return false;
  }
  size = sz;
  loaded = true;
  Serial.printf("thumbnails loaded: %u (%u KB)\n", count, sz / 1024);
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  // 0 (or any offset inside the header) = species without a thumbnail
  if (off < 6 + 4UL * count) return nullptr;
  // the offset comes from the file unchecked: without this, a truncated or corrupted
  // thumbs.bin made it read outside the PSRAM allocation
  if (off > size - 3) return nullptr;  // the w,h,palCount header must fit (size >= 10 always)
  uint32_t need = 3 + (uint32_t)data[off + 2] * 2 + (uint32_t)data[off] * data[off + 1];
  if (need > size || off > size - need) return nullptr;  // and the whole blob too
  return data + off;
}

bool sdBegin() {
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
  // never formatted: a passing failure while mounting (a bad contact) wiped the backup, the farm and the album.
  // If it doesn't mount, carry on without a card and format it to FAT32 on the computer
  sdReady = SD_MMC.begin("/sdcard", true /* 1-bit mode */, false /* don't format if it doesn't mount */);
  if (sdReady) {
    Serial.printf("SD mounted: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
    SD_MMC.mkdir("/mons");
  } else {
    Serial.println("SD not detected (the game uses the flash sprites)");
  }
  return sdReady;
}

bool SdMon::load(uint16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // no shiny variant: use the normal one
    snprintf(path, sizeof(path), "/mons/%03u.bin", dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("%s does not exist\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read((uint8_t *)magic, 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read((uint8_t *)header, 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // bounds the dimensions: avoids an overflowing or absurd size with a corrupted file
  if (f.read((uint8_t *)&palCount, 2) != 2 || palCount > 256 ||
      w == 0 || w > 256 || h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read((uint8_t *)pal, palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("no PSRAM for the sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s truncated (%u of %u)\n", path, got, size);
    unload();
    return false;
  }

  // integer zoom so the pet is ~200 px tall on screen
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("loaded %s: %ux%u x%u frames @%ums, scale %u\n",
                path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// USB upload protocol (to fill the SD card without taking it out of the board):
//   PUT <path> <bytes>\n  + raw data   -> "OK" ... "DONE"   (into /mons/ or /voice/)
//   LS\n                                   -> listing of /mons   (LS /voice/<friend>: their recordings)
// Use with tools/send_sd.py
// ---------------------------------------------------------------------------

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    int sp = line.lastIndexOf(' ');
    String path = line.substring(4, sp);
    uint32_t size = line.substring(sp + 1).toInt();
    if (!sdReady || size == 0 || size > 4 * 1024 * 1024) {
      Serial.println("ERR");
      return true;
    }
    if (!path.startsWith("/")) path = "/" + path;
    // restricts the write to /mons/: the path arrives as is from the serial line, without
    // sanitising, so a crafted PUT could write anywhere on the
    // card. The two real clients (tools/send_sd.py and web/index.html) already
    // send names with the mons/ prefix.
    // and to /voice/ (friends' recordings, voice.h), whose folders are created when the first one is uploaded
    bool voz = path.startsWith("/voice/");
    if (!(path.startsWith("/mons/") || voz) || path.indexOf("..") >= 0) {
      Serial.println("ERR");
      return true;
    }
    for (int i = path.indexOf('/', 1); voz && i > 0; i = path.indexOf('/', i + 1)) SD_MMC.mkdir(path.substring(0, i));
    // FILE_WRITE APPENDS at the end if the file already exists, so retrying one
    // left half-written grew it instead of replacing it: it left a corrupted
    // sprite bigger than the original. It matters more since the installer
    // resumes interrupted transfers, because it retries exactly the ones that failed.
    if (SD_MMC.exists(path)) SD_MMC.remove(path);
    File f = SD_MMC.open(path, FILE_WRITE);
    if (!f) {
      Serial.println("ERR");
      return true;
    }
    Serial.println("OK");
    static uint8_t buf[2048];
    uint32_t remaining = size;
    Serial.setTimeout(5000);
    while (remaining > 0) {
      size_t want = remaining > sizeof(buf) ? sizeof(buf) : remaining;
      size_t n = Serial.readBytes(buf, want);
      if (n == 0) break;  // timeout
      // without checking the return value, a full card or a write failure still gave
      // DONE and left the file truncated on the SD card: exactly the corrupted
      // entry we then have to guard against when loading the sprite
      if (f.write(buf, n) != n) break;
      remaining -= n;
      Serial.println("#");  // ack: ready for the next block
    }
    f.close();
    Serial.setTimeout(1000);
    // half-done is no good: a cut sprite or voice would still load (a voice would play in pieces)
    if (remaining != 0) SD_MMC.remove(path);
    sdDirty = (remaining == 0);
    Serial.println(remaining == 0 ? "DONE" : "ERR");
    return true;
  } else if (line == "SDINFO") {  // remote diagnosis of "my SD card isn't recognised"
    Serial.printf("total=%llu used=%llu\n", SD_MMC.totalBytes(), SD_MMC.usedBytes());
    Serial.println("DONE");
    return true;
  } else if (line == "LS" || (line.startsWith("LS /voice") && line.indexOf("..") < 0)) {
    String d = line == "LS" ? String("/mons") : line.substring(3);
    File dir = SD_MMC.open(d);
    if (dir) {
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s %u\n", e.name(), (uint32_t)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    return true;
  }
  return false;
}

int16_t *sdLoadVoice(uint64_t friendPid, int clip, uint32_t &samples) {
  samples = 0;
  if (!sdReady || clip < 0) return nullptr;
  char path[32];
  voicePath(path, sizeof(path), friendPid, clip);
  if (!SD_MMC.exists(path)) return nullptr;  // the normal case: that friend didn't record anything for this
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return nullptr;
  uint8_t h[256];
  size_t hn = f.read(h, sizeof(h));
  uint32_t off, len;
  int16_t *pcm = nullptr;
  if (voiceWav(h, hn, (uint32_t)f.size(), off, len) && f.seek(off)) {
    pcm = (int16_t *)ps_malloc(len);
    if (pcm && f.read((uint8_t *)pcm, len) != len) {
      free(pcm);
      pcm = nullptr;
    }
  } else {
    Serial.printf("voice: %s is not a 16 kHz mono 16-bit PCM WAV\n", path);
  }
  f.close();
  if (pcm) samples = len / 2;
  return pcm;
}

bool SdBg::load(int r, uint8_t luz) {
  if (px && region == r && tint == luz) return true;
  region = -1;
  if (!sdReady || r < 0) return false;
  char path[24];
  snprintf(path, sizeof(path), "/mons/bg%d.bin", r + 1);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  uint8_t head[8];
  uint16_t fw = 0, fh = 0;
  if (f.read(head, 8) == 8 && memcmp(head, "TPBG", 4) == 0) {
    memcpy(&fw, head + 4, 2);
    memcpy(&fh, head + 6, 2);
  }
  uint32_t n = (uint32_t)fw * fh;
  // the size has to be the file's and fit in the scene (466 wide)
  if (fw == 0 || fh == 0 || fw > 466 || fh > 466 || f.size() != 8 + n * 2) {
    f.close();
    return false;
  }
  // the allocation is compared with what fits, not with w*h: if a read failed, w and h kept
  // the old size while the allocation was already the new one, and the next background of that old size
  // was read into a smaller buffer (outside the allocation)
  if (!px || cap != n) {
    if (px) free(px);
    px = (uint16_t *)ps_malloc(n * 2);
    cap = px ? n : 0;
    if (!px) { f.close(); w = h = 0; return false; }
  }
  w = h = 0;  // half-read is no good (bgIsSky looks at w and h)
  bool ok = f.read((uint8_t *)px, n * 2) == n * 2;
  f.close();
  if (!ok) return false;
  w = fw;
  h = fh;
  if (luz == BG_NIGHT) {  // at night: at ~40-60 % and with a blue tint
    for (uint32_t i = 0; i < n; i++) {
      uint16_t v = px[i];
      uint16_t rr = ((v >> 11) & 31) * 2 / 5, gg = ((v >> 5) & 63) * 9 / 20, bb = (v & 31) * 3 / 5;
      px[i] = (rr << 11) | (gg << 5) | bb;
    }
  } else if (luz == BG_TWILIGHT) {  // dawn/dusk: warm, a little darker
    for (uint32_t i = 0; i < n; i++) {
      uint16_t v = px[i];
      uint16_t rr = ((v >> 11) & 31) * 19 / 20, gg = ((v >> 5) & 63) * 7 / 10, bb = (v & 31) * 1 / 2;
      px[i] = (rr << 11) | (gg << 5) | bb;
    }
  }
  region = r;
  tint = luz;
  return true;
}

bool pmdHasShiny(uint16_t dexNum) {
  if (!sdReady) return false;
  char path[24];
  snprintf(path, sizeof(path), "/mons/ps%03u.bin", dexNum);
  return SD_MMC.exists(path);
}
