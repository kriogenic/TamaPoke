#include "farm.h"
#include "sdmon.h"
#include <FS.h>
#include <SD_MMC.h>

// ~24 KB: in PSRAM (reserved in farmLoad), the internal RAM is needed by TLS and Wi-Fi
static FarmEntry *entries = nullptr;
static int count = 0;

static void farmPath(char *buf, size_t n, int16_t dex) {
  snprintf(buf, n, "/farm/f%04d.bin", dex);
}

static void setBit(Pet &p, int16_t dex, bool on) {
  uint8_t &b = p.farmReg[(dex - 1) >> 3];
  uint8_t m = (uint8_t)(1 << ((dex - 1) & 7));
  b = on ? (b | m) : (b & ~m);
}

// From v1 to v5, the length identifies the version. Whatever is missing stays 0.
static bool readRec(const char *path, PetRec &r) {
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  memset(&r, 0, sizeof(r));
  size_t n = f.size();
  uint8_t ver = n == sizeof(PetRec) ? PET_REC_VER : n == PET_REC_V4_SIZE ? 4 : n == PET_REC_V3_SIZE ? 3
              : n == PET_REC_V2_SIZE ? 2 : n == PET_REC_V1_SIZE ? 1 : 0;
  bool ok = ver && f.read((uint8_t *)&r, n) == n && r.ver == ver && r.speciesId >= 1 && r.speciesId <= PET_DEX_MAX;
  f.close();
  return ok;
}

// first to a separate file (outside /farm: farmLoad doesn't see it) and then swapped for the real one: if
// the write fails (card full, a power cut), the existing one stays whole
#define FARM_TMP "/farm.tmp"

// what an interrupted writeRec left (a power cut, or a failed rename, between deleting the card and renaming the
// new one). If its species was left without a file, the new one, which was already whole, becomes it; if not,
// it's surplus (the old one is still there: the swap never happened) and is deleted, so it can't later revive a
// pokemon that was already taken off the farm
static void farmRecoverTmp() {
  if (!SD_MMC.exists(FARM_TMP)) return;
  PetRec t;
  if (readRec(FARM_TMP, t)) {
    char path[32];
    farmPath(path, sizeof(path), t.speciesId);
    if (!SD_MMC.exists(path) && SD_MMC.rename(FARM_TMP, path)) {
      Serial.println("farm: recovered a half-saved card");
      return;
    }
  }
  SD_MMC.remove(FARM_TMP);
}

static bool writeRec(const char *path, const PetRec &r) {
  farmRecoverTmp();  // before reusing /farm.tmp: it might be someone's only copy
  File f = SD_MMC.open(FARM_TMP, FILE_WRITE);
  if (!f) return false;
  bool ok = f.write((const uint8_t *)&r, sizeof(r)) == sizeof(r);
  f.close();
  if (!ok) {
    SD_MMC.remove(FARM_TMP);
    return false;
  }
  SD_MMC.remove(path);  // FAT doesn't rename over another file
  return SD_MMC.rename(FARM_TMP, path);
}

static FarmEntry entryOf(const PetRec &r) {
  FarmEntry e;
  e.speciesId = r.speciesId;
  e.shiny = r.shiny;
  e.ageMinutes = r.ageMinutes;
  e.farmEpoch = r.farmEpoch;
  e.evoCount = r.ver >= 4 ? r.evoCount : 0;  // like importRec
  memcpy(e.nick, r.nick, sizeof(e.nick));
  e.nick[sizeof(e.nick) - 1] = 0;
  return e;
}

// inserts keeping the species order (replaces it if it was already there)
static void indexPut(const FarmEntry &e) {
  if (!entries) return;
  int i = 0;
  while (i < count && entries[i].speciesId < e.speciesId) i++;
  if (i < count && entries[i].speciesId == e.speciesId) {
    entries[i] = e;
    return;
  }
  if (count >= PET_DEX_MAX) return;
  memmove(&entries[i + 1], &entries[i], (count - i) * sizeof(FarmEntry));
  entries[i] = e;
  count++;
}

static void indexDel(int16_t dex) {
  for (int i = 0; i < count; i++) {
    if (entries[i].speciesId != dex) continue;
    memmove(&entries[i], &entries[i + 1], (count - i - 1) * sizeof(FarmEntry));
    count--;
    return;
  }
}

bool farmReady() { return sdReady; }

bool farmLoad(Pet &p) {
  count = 0;
  memset(p.farmReg, 0, sizeof(p.farmReg));
  if (!sdReady) return false;
  if (!entries) entries = (FarmEntry *)ps_malloc(PET_DEX_MAX * sizeof(FarmEntry));
  if (!entries) return false;
  SD_MMC.mkdir("/farm");
  farmRecoverTmp();  // before reading /farm: a card left half-swapped
  File dir = SD_MMC.open("/farm");
  if (!dir) return false;
  static uint8_t shiny[PET_DEX_BYTES];  // the farm's shinies, for the Pokedex (farmLoaded)
  memset(shiny, 0, sizeof(shiny));
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    char path[32];
    snprintf(path, sizeof(path), "/farm/%s", f.name());
    f.close();
    PetRec r;
    if (!readRec(path, r)) continue;
    if (r.ver < PET_REC_VER) {  // old card: upgraded to the current version
      if (r.ver < 3) r.farmEpoch = p.savedEpoch();  // from before growing on the farm: grows from now on
      r.ver = PET_REC_VER;
      writeRec(path, r);
    }
    indexPut(entryOf(r));
    setBit(p, r.speciesId, true);
    if (r.shiny) shiny[(r.speciesId - 1) >> 3] |= (uint8_t)(1 << ((r.speciesId - 1) & 7));
  }
  dir.close();
  Serial.printf("farm: %d\n", count);
  p.farmLoaded(shiny);  // a restored backup older than the farm (issue #20)
  return true;
}

// everything in /farm, and the half-saved card outside it (at boot it would bring its pokemon back).
// The names are read in batches: deleting while walking a FAT folder can skip files
bool farmWipe(Pet &p) {
  if (!sdReady) return true;  // no card: nothing loaded
  bool ok = !SD_MMC.exists(FARM_TMP) || SD_MMC.remove(FARM_TMP);
  while (ok) {
    String name[16];
    int n = 0;
    File dir = SD_MMC.open("/farm");  // farmLoad created it at boot
    if (!dir) {
      ok = false;
      break;
    }
    while (n < 16) {
      File f = dir.openNextFile();
      if (!f) break;
      if (!f.isDirectory()) name[n++] = String("/farm/") + f.name();
      f.close();
    }
    dir.close();
    if (!n) break;  // empty
    for (int i = 0; i < n && ok; i++) ok = SD_MMC.remove(name[i]);
  }
  if (!ok) {
    farmLoad(p);  // the index matches what is left on the card
    return false;
  }
  count = 0;
  memset(p.farmReg, 0, sizeof(p.farmReg));
  return true;
}

int farmCount() { return count; }

const FarmEntry &farmAt(int i) { return entries[i]; }

bool farmPut(Pet &p, const PetRec &r) {
  if (!sdReady || r.speciesId < 1 || r.speciesId > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), r.speciesId);
  if (!writeRec(path, r)) return false;  // whatever this species had stays as it was
  indexPut(entryOf(r));
  setBit(p, r.speciesId, true);
  return true;
}

bool farmPeek(int16_t dex, PetRec &out) {
  if (!sdReady || dex < 1 || dex > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), dex);
  return readRec(path, out);
}

bool farmTake(Pet &p, int16_t dex, PetRec &out) {
  if (!sdReady || dex < 1 || dex > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), dex);
  if (!readRec(path, out)) return false;
  SD_MMC.remove(path);
  indexDel(dex);
  setBit(p, dex, false);
  return true;
}
