#include "backup.h"
#include "sdmon.h"
#include "pet.h"
#include "mailbox.h"  // mailLock: the network task writes "mail" while copying
#include <Arduino.h>
#include <FS.h>
#include <SD_MMC.h>
#include <nvs.h>
#include <nvs_flash.h>

// format: "TPBK", u8 version, u32 time, u16 n entries; and per entry:
// u8 namespace, u8 type (nvs_type_t), u8 key length, key, u16 length, data
#define BK_PATH "/backup.bin"
#define BK_TMP "/backup.tmp"
#define BK_VER 1
// "link": player number and friends from Meet (at the end: old backups still work)
// "pgp": only Pokemon GO Plus settings (on, catch, spin, device, LED); its secrets live only on the SD card
static const char *const NS[] = { "tamapoke", "chess", "fest", "link", "mail", "pgp" };  // mail: long-distance mail
#define NS_COUNT 6

static bool put(File &f, const void *d, size_t n) { return f.write((const uint8_t *)d, n) == n; }
static bool get(File &f, void *d, size_t n) { return f.read((uint8_t *)d, n) == (int)n; }

// reads an entry's value into buf (up to cap): length, 0 on failure
static size_t readValue(nvs_handle_t h, const char *key, nvs_type_t t, uint8_t *buf, size_t cap) {
  size_t n = cap;
  switch (t) {
    case NVS_TYPE_U8: return nvs_get_u8(h, key, (uint8_t *)buf) == ESP_OK ? 1 : 0;
    case NVS_TYPE_I8: return nvs_get_i8(h, key, (int8_t *)buf) == ESP_OK ? 1 : 0;
    case NVS_TYPE_U16: return nvs_get_u16(h, key, (uint16_t *)buf) == ESP_OK ? 2 : 0;
    case NVS_TYPE_I16: return nvs_get_i16(h, key, (int16_t *)buf) == ESP_OK ? 2 : 0;
    case NVS_TYPE_U32: return nvs_get_u32(h, key, (uint32_t *)buf) == ESP_OK ? 4 : 0;
    case NVS_TYPE_I32: return nvs_get_i32(h, key, (int32_t *)buf) == ESP_OK ? 4 : 0;
    case NVS_TYPE_U64: return nvs_get_u64(h, key, (uint64_t *)buf) == ESP_OK ? 8 : 0;
    case NVS_TYPE_I64: return nvs_get_i64(h, key, (int64_t *)buf) == ESP_OK ? 8 : 0;
    case NVS_TYPE_STR: return nvs_get_str(h, key, (char *)buf, &n) == ESP_OK ? n : 0;  // with the trailing 0
    case NVS_TYPE_BLOB: return nvs_get_blob(h, key, buf, &n) == ESP_OK ? n : 0;
    default: return 0;
  }
}

// what was read from the backup matches its type (each number, its size; a string, with its trailing 0): if not,
// the file is broken and nothing is restored
static bool valueOk(uint8_t t, const uint8_t *b, size_t n) {
  switch (t) {
    case NVS_TYPE_U8: case NVS_TYPE_I8: return n == 1;
    case NVS_TYPE_U16: case NVS_TYPE_I16: return n == 2;
    case NVS_TYPE_U32: case NVS_TYPE_I32: return n == 4;
    case NVS_TYPE_U64: case NVS_TYPE_I64: return n == 8;
    case NVS_TYPE_STR: return n >= 1 && b[n - 1] == 0;
    case NVS_TYPE_BLOB: return true;
    default: return false;
  }
}

static esp_err_t writeValue(nvs_handle_t h, const char *key, nvs_type_t t, const uint8_t *b, size_t n) {
  switch (t) {
    case NVS_TYPE_U8: return nvs_set_u8(h, key, *(const uint8_t *)b);
    case NVS_TYPE_I8: return nvs_set_i8(h, key, *(const int8_t *)b);
    case NVS_TYPE_U16: return nvs_set_u16(h, key, *(const uint16_t *)b);
    case NVS_TYPE_I16: return nvs_set_i16(h, key, *(const int16_t *)b);
    case NVS_TYPE_U32: return nvs_set_u32(h, key, *(const uint32_t *)b);
    case NVS_TYPE_I32: return nvs_set_i32(h, key, *(const int32_t *)b);
    case NVS_TYPE_U64: return nvs_set_u64(h, key, *(const uint64_t *)b);
    case NVS_TYPE_I64: return nvs_set_i64(h, key, *(const int64_t *)b);
    case NVS_TYPE_STR: return nvs_set_str(h, key, (const char *)b);
    case NVS_TYPE_BLOB: return nvs_set_blob(h, key, b, n);
    default: return ESP_ERR_INVALID_ARG;
  }
}

static bool openHeader(const char *path, File &f, uint32_t &epoch, uint16_t &count) {
  if (!sdReady) return false;
  f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  char mag[4];
  uint8_t ver;
  if (!get(f, mag, 4) || memcmp(mag, "TPBK", 4) || !get(f, &ver, 1) || ver != BK_VER || !get(f, &epoch, 4) ||
      !get(f, &count, 2)) {
    f.close();
    return false;
  }
  return true;
}

// a backup left half-swapped: the old one was deleted and the new one never got renamed (a
// power cut between the two steps, or the rename failed). The new one was already whole: the entry count is
// written last, so with count > 0 it is complete. It becomes the backup; without this the menu didn't
// see it and the next automatic backup deleted it
static void recuperarTmp() {
  if (!sdReady || SD_MMC.exists(BK_PATH) || !SD_MMC.exists(BK_TMP)) return;
  File f;
  uint32_t epoch;
  uint16_t count;
  if (!openHeader(BK_TMP, f, epoch, count)) return;
  f.close();
  if (count > 0 && SD_MMC.rename(BK_TMP, BK_PATH)) Serial.println("backup: recovered the one left half-saved");
}

static bool openBackup(File &f, uint32_t &epoch, uint16_t &count) {
  recuperarTmp();
  return openHeader(BK_PATH, f, epoch, count);
}

bool backupSave(uint32_t wallEpoch) {
  if (!sdReady) return false;
  recuperarTmp();  // before deleting backup.tmp: it might be the only good backup
  static uint8_t buf[1024];  // the biggest blob is the pokedex (129 bytes) and the bag
  SD_MMC.remove(BK_TMP);
  File f = SD_MMC.open(BK_TMP, FILE_WRITE);
  if (!f) return false;
  uint8_t ver = BK_VER;
  uint16_t count = 0;
  bool ok = put(f, "TPBK", 4) && put(f, &ver, 1) && put(f, &wallEpoch, 4) && put(f, &count, 2);
  for (uint8_t ns = 0; ns < NS_COUNT && ok; ns++) {
    // mail is written by the network task (in, inN and seen go together): under its lock, a consistent copy
    bool correo = !strcmp(NS[ns], "mail");
    if (correo) mailLock();
    nvs_handle_t h;
    if (nvs_open(NS[ns], NVS_READONLY, &h) != ESP_OK) {  // namespace not created yet
      if (correo) mailUnlock();
      continue;
    }
    nvs_iterator_t it = nullptr;
    esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, NS[ns], NVS_TYPE_ANY, &it);
    while (e == ESP_OK && ok) {
      nvs_entry_info_t info;
      nvs_entry_info(it, &info);
      size_t n = readValue(h, info.key, info.type, buf, sizeof(buf));
      if (n) {
        uint8_t t = (uint8_t)info.type, kl = (uint8_t)strlen(info.key);
        uint16_t len = (uint16_t)n;
        ok = put(f, &ns, 1) && put(f, &t, 1) && put(f, &kl, 1) && put(f, info.key, kl) && put(f, &len, 2) &&
             put(f, buf, n);
        count++;
      }
      e = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);
    nvs_close(h);
    if (correo) mailUnlock();
  }
  if (ok) ok = f.seek(9) && put(f, &count, 2);  // the entry count, now known
  f.close();
  if (!ok || count == 0) {
    SD_MMC.remove(BK_TMP);
    return false;
  }
  SD_MMC.remove(BK_PATH);  // only one backup: the new one replaces the old
  ok = SD_MMC.rename(BK_TMP, BK_PATH);
  Serial.printf("backup: %u entries %s\n", count, ok ? "saved" : "FAILED");
  return ok;
}

bool backupInfo(uint32_t &wallEpoch) {
  File f;
  uint16_t count;
  if (!openBackup(f, wallEpoch, count)) return false;
  f.close();
  return count > 0;
}

bool backupPetRec(PetRec &r, uint32_t now) {
  File f;
  uint32_t epoch;
  uint16_t count;
  if (!openBackup(f, epoch, count) || count == 0) return false;
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = -1;
  static uint8_t buf[1024];
  bool ok = true;
  for (uint16_t i = 0; i < count && ok; i++) {
    uint8_t ns, type, kl;
    char key[16];
    uint16_t len;
    ok = get(f, &ns, 1) && get(f, &type, 1) && get(f, &kl, 1) && kl < sizeof(key) && get(f, key, kl) &&
         get(f, &len, 2) && len <= sizeof(buf) && get(f, buf, len);
    if (!ok || ns != 0) continue;  // only "tamapoke"
    key[kl] = 0;
    uint8_t u8 = buf[0];
    uint16_t u16 = len >= 2 ? (uint16_t)(buf[0] | buf[1] << 8) : 0;
    uint32_t u32 = len >= 4 ? (uint32_t)(buf[0] | buf[1] << 8 | buf[2] << 16 | (uint32_t)buf[3] << 24) : 0;
    struct { const char *k; uint8_t *p; } U8[] = {
      { "shy", &r.shiny }, { "full", &r.fullness }, { "joy", &r.joy }, { "ene", &r.energy }, { "hyg", &r.hygiene },
      { "poop", &r.poops }, { "wgt", &r.weight }, { "gatk", &r.geneAtk }, { "gdef", &r.geneDef },
      { "gspe", &r.geneSpe }, { "tatk", &r.trAtk }, { "tdef", &r.trDef }, { "tspe", &r.trSpe },
      { "mist", &r.careMistakes }, { "bond", &r.bond }, { "sick", &r.sick }, { "nat", &r.nature },
      { "evoc", &r.evoCount }, { "evob", &r.evoBoost } };
    for (auto &m : U8)
      if (!strcmp(key, m.k)) *m.p = u8;
    if (!strcmp(key, "dexn")) r.speciesId = (int16_t)u16;
    else if (!strcmp(key, "sickm")) r.sickMinutes = u16;
    else if (!strcmp(key, "medal")) r.medals = u16 & ~MED_RETIRED;
    else if (!strcmp(key, "age")) r.ageMinutes = u32;
    else if (!strcmp(key, "born")) r.bornEpoch = u32;
    else if (!strcmp(key, "mega")) r.megaUntil = u32;
    else if (!strcmp(key, "nick")) strncpy(r.nick, (const char *)buf, sizeof(r.nick) - 1);
  }
  f.close();
  r.farmEpoch = now;                       // grows on the farm from now on
  r.farDeclinedAge = r.ageMinutes + 1440;  // as if it said "stay": won't ask again for a day
  return ok && r.speciesId >= 1;
}

// Volver a una copia de ESTA placa (el mismo buzon): lo que va y viene por la red se queda como esta
// ahora. Con el cursor, lo ya visto y las colas de antes, volvian cartas ya leidas y se reenviaban las ya
// entregadas (regalos repetidos); con las estancias de antes, el amigo y esta placa dejaban de cuadrar
// (un invitado que ya se fue, o el nuestro "de visita" sin que el amigo lo sepa)
static const char *const MAIL_KEEP[] = { "cur", "seen", "in", "inN", "out", "gk", "gst" };

static bool mailKeepKey(const char *k) {
  for (const char *m : MAIL_KEEP)
    if (!strcmp(k, m)) return true;
  return false;
}

bool backupRestore() {
  File f;
  uint32_t epoch;
  uint16_t count;
  if (!openBackup(f, epoch, count) || count == 0) return false;
  static uint8_t buf[1024];
  // read whole before touching anything: if the file is broken, the current save stays intact
  struct Ent { uint8_t ns, type; char key[16]; uint16_t len; uint32_t off; };
  // in PSRAM and only while restoring (14 KB of internal RAM that TLS needs)
  const uint16_t ENT_CAP = 256;
  const uint32_t DATA_CAP = 8192;
  Ent *ents = (Ent *)ps_malloc(ENT_CAP * sizeof(Ent));
  uint8_t *data = (uint8_t *)ps_malloc(DATA_CAP);
  uint32_t used = 0;
  bool ok = ents && data && count <= ENT_CAP;
  for (uint16_t i = 0; i < count && ok; i++) {
    Ent &e = ents[i];
    uint8_t kl;
    ok = get(f, &e.ns, 1) && get(f, &e.type, 1) && get(f, &kl, 1) && kl < sizeof(e.key) && e.ns < NS_COUNT &&
         get(f, e.key, kl) && get(f, &e.len, 2) && e.len <= sizeof(buf) && used + e.len <= DATA_CAP &&
         get(f, data + used, e.len) && valueOk(e.type, data + used, e.len);
    if (!ok) break;  // kl may be invalid (unread, or >= 16): e.key[kl] would write out of bounds
    e.key[kl] = 0;
    e.off = used;
    used += e.len;
  }
  f.close();
  // lo de ahora que se queda (MAIL_KEEP), si la copia es de este mismo buzon
  const uint8_t KEEP_CAP = 8;
  const uint32_t KEEP_DATA = 2048;
  Ent *keep = (Ent *)ps_malloc(KEEP_CAP * sizeof(Ent));
  uint8_t *keepData = (uint8_t *)ps_malloc(KEEP_DATA);
  uint8_t keepN = 0;
  ok = ok && keep && keepData;
  for (uint8_t ns = 0; ok && ns < NS_COUNT; ns++) {
    bool correo = !strcmp(NS[ns], "mail");
    if (correo) mailLock();  // la tarea de red escribe aqui: que no lo haga a medias
    nvs_handle_t h;
    if (nvs_open(NS[ns], NVS_READWRITE, &h) != ESP_OK) {
      if (correo) mailUnlock();
      ok = false;
      break;
    }
    bool mismo = false;
    if (correo) {
      char ahora[MAIL_BOX_MAX] = "";
      size_t n = sizeof(ahora);
      if (nvs_get_str(h, "box", ahora, &n) != ESP_OK) ahora[0] = 0;
      for (uint16_t i = 0; i < count; i++)
        if (ents[i].ns == ns && ents[i].type == NVS_TYPE_STR && !strcmp(ents[i].key, "box"))
          mismo = ahora[0] && !strcmp(ahora, (const char *)(data + ents[i].off));
      if (mismo) {
        uint32_t usado = 0;
        for (const char *k : MAIL_KEEP) {
          nvs_type_t t = NVS_TYPE_ANY;
          static const nvs_type_t TIPOS[] = { NVS_TYPE_U32, NVS_TYPE_BLOB, NVS_TYPE_U8 };
          size_t n = 0;
          for (nvs_type_t tt : TIPOS) {  // cada clave tiene su tipo fijo: el que la lea
            n = readValue(h, k, tt, buf, sizeof(buf));
            if (n) { t = tt; break; }
          }
          if (!n || keepN >= KEEP_CAP || usado + n > KEEP_DATA) continue;  // no estaba: tampoco la de la copia
          Ent &e = keep[keepN++];
          e.ns = ns;
          e.type = (uint8_t)t;
          strncpy(e.key, k, sizeof(e.key) - 1);
          e.key[sizeof(e.key) - 1] = 0;
          e.len = (uint16_t)n;
          e.off = usado;
          memcpy(keepData + usado, buf, n);
          usado += n;
        }
      }
    }
    // cada paso se comprueba: si la NVS no deja escribir, no se da por restaurada (la pantalla no
    // reinicia y la partida de la RAM se vuelve a guardar). Se para ahi: lo que falta queda como estaba
    esp_err_t r = nvs_erase_all(h);
    for (uint16_t i = 0; r == ESP_OK && i < count; i++)
      if (ents[i].ns == ns && !(mismo && mailKeepKey(ents[i].key)))
        r = writeValue(h, ents[i].key, (nvs_type_t)ents[i].type, data + ents[i].off, ents[i].len);
    for (uint8_t i = 0; mismo && r == ESP_OK && i < keepN; i++)
      r = writeValue(h, keep[i].key, (nvs_type_t)keep[i].type, keepData + keep[i].off, keep[i].len);
    if (r == ESP_OK) r = nvs_commit(h);
    nvs_close(h);
    if (correo) mailUnlock();
    if (mismo) Serial.printf("copia: mismo buzon, el correo de ahora se queda (%u claves)\n", keepN);
    if (r != ESP_OK) {
      Serial.printf("backup: could not restore \"%s\": %s\n", NS[ns], esp_err_to_name(r));
      ok = false;
    }
  }
  free(keep);
  free(keepData);
  free(ents);
  free(data);
  if (ok) Serial.printf("backup restored: %u entries\n", count);
  return ok;
}
