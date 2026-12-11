// Consistency of the translations (i18n.cpp).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"  // MED_COUNT
#include <ctype.h>
#include <string.h>
#include <vector>

static const char *LANG_NAME[LANG_COUNT] = { "EN", "ZH", "ES", "FR", "DE", "IT", "PT", "JA", "KO" };

// extracts the printf specifier signature of a string: "%lud" -> "lu"
static std::vector<std::string> specs(const char *s) {
  std::vector<std::string> out;
  const char *p = s;
  while (*p) {
    if (*p != '%') { p++; continue; }
    p++;
    if (*p == '%') { p++; continue; }   // %% is a literal
    std::string sig;
    while (*p && strchr("-+ #0", *p)) p++;             // flags
    while (*p && isdigit((unsigned char)*p)) p++;      // width
    if (*p == '.') { p++; while (*p && isdigit((unsigned char)*p)) p++; }
    while (*p && strchr("lhzjt", *p)) { sig += *p; p++; }  // modifier
    if (!*p) { out.push_back(sig + "<incomplete>"); break; }
    sig += *p++;
    out.push_back(sig);
  }
  return out;
}

static std::string joinSpecs(const std::vector<std::string> &v) {
  std::string s;
  for (size_t i = 0; i < v.size(); i++) { if (i) s += ","; s += "%" + v[i]; }
  return s.empty() ? "(no format)" : s;
}

// expected signature of each format string, taken from the sketch's calls
struct ExpectedFmt { StrId id; const char *sig; };
static const ExpectedFmt EXPECTED[] = {
  { S_POKEDEX_FMT,     "%u" },
  { S_NAME_FMT,        "%s,%s,%u" },
  { S_RELEASE_FMT,     "%s" },
  { S_STREAK_DAYS_FMT, "%u" },
  { S_STREAK_FMT,      "%u,%u" },
  { S_INFO_FMT,        "%lu" },
  { S_MEDALS_FMT,      "%d,%d" },
  { S_LVL_FMT,         "%u" },
  { S_NEXT_LVL_FMT,    "%u,%u" },
  { S_NEXT_LVL_H_FMT,  "%u,%u,%u" },
  { S_EVO_IN_FMT,      "%u,%u" },
  { S_MISTAKES_FMT,    "%u" },
  { S_FAREWELL_BTN,    "%s" },
  { S_RUNAWAY_BTN,     "%s" },
  { S_FARM_FMT,        "%u" },
  { S_SHOP_FMT,        "%ld" },
  { S_REGION_DONE_FMT, "%s" },
  { S_REGION_REWARD_FMT, "%d" },
  { S_STEPS_FMT,       "%lu" },
  { S_ALBUM_FMT,       "%d" },
  { S_SAY_CHESS_WIN_FMT, "%u" },
  { S_VISIT_FMT,       "%s" },
  { S_HOL_BIRTHDAY,    "%s" },  // OWNER_NAME (config.h)
  { S_SAY_LOVE,        "%s" },  // OWNER_NAME (config.h)
  { S_HARVEST_PTS_FMT, "%u" },
  { S_FX_STA_FMT,      "%u" },
  { S_FX_VIT_FMT,      "%u" },
  { S_FX_RES_FMT,      "%u" },
  { S_DATE_FMT,        "%u,%u" },
  { S_REPORT_FMT,      "%u,%u" },
  { S_REPORT_PTS_FMT,  "%ld" },
  { S_MEGA_NAME_FMT,   "%s,%s" },  // name, " X" / " Y" / ""
  { S_SECS_FMT,        "%u,%u" },  // seconds and tenths
  { S_METERS_FMT,      "%u,%u" },   // metres and centimetres (%02u)
  { S_VS_FMT,          "%s,%s" },  // the two rivals
  { S_BONUS_UP_FMT,    "%u" },
  { S_BONUS_DOWN_FMT,  "%u" },  { S_KG_FMT,          "%u" },
  { S_PTS_FMT,         "%u,%u" },
  { S_MINSEC_FMT,      "%u,%u" },
  { S_GYMS_TITLE_FMT,  "%s" },
  { S_BADGES_FMT,      "%u" },
  { S_ROUND_FMT,       "%s,%u" },
  { S_GOT_BADGE_FMT,   "%s" },
  { S_BADGES_TOTAL_FMT, "%u" },
  { S_HOURS_FMT,       "%u" },
  { S_BUY_FOR_FMT,     "%u" },
  { S_BOOK_FMT,        "%ld" },
  { S_BOOK_CHESS_FMT,  "%u,%u" },
  { S_BOOK_IN_FMT,     "%u,%u" },
  { S_BOOK_EXTRA_FMT,  "%u,%u" },
  { S_REWARD_FMT,      "%u,%u" },
  { S_HOCKEY_FMT,      "%u,%u" },
  { S_HOCKEY_MAX_FMT,  "%u" },
  { S_LINK_ASK_FMT,    "%s" },
  { S_LINK_DONE_FMT,   "%s" },
  { S_FR_PHOTO_SUB_FMT, "%u" },
  { S_FR_GIFT_IN_FMT,  "%s" },
  { S_FR_GIFT_IN2_FMT, "%s" },
  { S_FR_GIFT_GOT_FMT, "%s" },
  { S_FR_RACE_IN_FMT,  "%s" },
  { S_FR_GYM_IN_FMT,   "%s" },
  { S_FR_GO_Q_FMT,     "%s" },
  { S_FR_TRADE_IN_FMT, "%s" },
  { S_FR_TRADE_GOT_FMT, "%s" },
  { S_FR_TRADE_HAS_FMT, "%s" },
  { S_SHINY_NOW_FMT,   "%s" },
  { S_PGO_TODAY_FMT,   "%u,%u,%u" },
  { S_PGO_PTS_FMT,     "%u,%u,%u,%u" },
  { S_PGO_IDLE_FMT,    "%u,%u" },
  { S_PGO_ITEM_FMT,    "%s" },
  { S_SAY_PGO_AWAY_FMT, "%u,%u" },
  { S_BOOK_IN_PGO_FMT, "%u,%u,%u" },
  { S_ML_ONWAY_FMT,    "%u" },
  { S_ML_CARRIES_FMT,  "%s" },
  { S_ML_VISIT_Q_FMT,  "%s" },
  { S_ML_FROM_CARD_FMT, "%s" },
  { S_ML_FROM_GIFT_FMT, "%s" },
  { S_ML_VISITED_FMT,  "%s,%s" },
  { S_BOOK_OUT_FMT,    "%u,%u" },
  { S_BOOK_LAST_FMT,   "%u,%u" },
  { S_WEEK_SUM_FMT,    "%u,%u" },
  { S_SPEND_Q_FMT,     "%u" },
  { S_MINS_FMT,        "%u" },
  { S_FARM_SUB_FMT,    "%u" },
  { S_OWN_FMT,         "%u" },
  { S_GOOD_AT_FMT,     "%s,%s" },
  { S_BASE_FMT,        "%u,%u,%u,%u" },
  { S_TRAIN_FMT,       "%u,%u,%u" },
  { S_FUN_TITLE_FMT,   "%ld" },
  { S_FUN_WHO_FMT,     "%u" },
  { S_PTS_COST_FMT,    "%u" },
  { S_MIN_LEFT_FMT,    "%u" },
  { S_HOURS_LEFT_FMT,  "%u" },
  { S_RIPE_FMT,        "%u" },
  { S_ALSO_GOT_FMT,    "%s" },
  // estancias en casa de un amigo (mail_ui.ino, guest_ui.ino, guest_scene.ino)
  { S_G_WAIT_FMT,      "%s,%u" },
  { S_G_LATE_FMT,      "%s" },
  { S_G_STAYING_FMT,   "%s" },
  { S_G_DECLINED_FMT,  "%s" },
  { S_G_AGAIN_FMT,     "%u" },
  { S_G_TRAVEL_FMT,    "%s" },
  { S_G_AT_FMT,        "%s,%u" },
  { S_G_AWAY_FMT,      "%s,%s" },
  { S_G_TODAY_FMT,     "%u" },
  { S_G_TOMORROW_FMT,  "%u" },
  { S_G_LATER_FMT,     "%u" },
  { S_G_FROM_FMT,      "%u" },
  { S_G_ASK_FMT,       "%s" },
  { S_G_INVITED_FMT,   "%s" },
  { S_G_GO_FMT,        "%s,%s" },
  { S_GS_WELCOME,      "%s,%s" },
  { S_GS_GOALS,        "%u" },
  { S_GS_BRICKS,       "%u" },
};
static const int NUM_EXPECTED = (int)(sizeof(EXPECTED) / sizeof(EXPECTED[0]));

static const char *expectedSig(int id) {
  for (int i = 0; i < NUM_EXPECTED; i++)
    if ((int)EXPECTED[i].id == id) return EXPECTED[i].sig;
  return "(no format)";
}

// LANG_NAME with fewer entries than LANG_COUNT leaves nulls (it happened, CHANGELOG)
TEST(i18n, cada_idioma_tiene_su_nombre_en_los_tests) {
  for (int lang = 0; lang < LANG_COUNT; lang++) CHECK_MSG(LANG_NAME[lang] != NULL, std::to_string(lang));
  CHECK_EQ((int)LANG_COUNT, 9);
}

// what's saved in "lang2" (0 English, 1 Chinese) is still valid with the new languages
TEST(i18n, ingles_y_chino_no_cambian_de_numero) {
  CHECK_EQ((int)LANG_EN, 0);
  CHECK_EQ((int)LANG_ZH, 1);
  int cjk = 0;
  for (int lang = 0; lang < LANG_COUNT; lang++) cjk += LANG_IS_CJK(lang) ? 1 : 0;
  CHECK_EQ(cjk, 3);
  CHECK(LANG_IS_CJK(LANG_ZH) && LANG_IS_CJK(LANG_JA) && LANG_IS_CJK(LANG_KO));
}

TEST(i18n, ningun_idioma_tiene_huecos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      char where[64];
      snprintf(where, sizeof(where), "[%s][id %d]", LANG_NAME[lang], id);
      CHECK_MSG(s != NULL, where);
      if (s) CHECK_MSG(s[0] != 0, std::string("empty string ") + where);
    }
  }
  gLang = LANG_DEFAULT;
}

// The firmware font (Arduino_GFX's glcdfont.h) is a CP437 table of 256
// glyphs, so it DOES accept accents, but each one has to take ONE byte: the
// UI centres with strlen(t)*6, and a two-byte UTF-8 character would throw off the
// label. This test doesn't forbid high bytes, it forbids UTF-8.
TEST(i18n, los_acentos_van_en_un_solo_byte_no_en_utf8) {
  // multibyte UTF-8 lead bytes: 0xC2-0xDF, 0xE0-0xEF, 0xF0-0xF4
  auto arranqueUtf8 = [](unsigned char c) {
    return (c >= 0xC2 && c <= 0xDF) || (c >= 0xE0 && c <= 0xEF) || (c >= 0xF0 && c <= 0xF4);
  };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // CJK goes in UTF-8 on purpose, with the U8g2 font
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      if (!s) continue;
      for (const char *c = s; *c; c++) {
        unsigned char u = (unsigned char)*c;
        if (u < 128) continue;                 // ASCII: always fine
        if (!arranqueUtf8(u)) continue;        // stray high byte: it's CP437, fine
        // a UTF-8 lead byte is only suspicious if it's followed by a
        // continuation byte (0x80-0xBF): then it's two glyphs where one should go
        unsigned char sig = (unsigned char)*(c + 1);
        char msg[200];
        snprintf(msg, sizeof(msg),
                 "looks like UTF-8 (0x%02X 0x%02X) in [%s][id %d]: accents go in octal, "
                 "one byte per character, or the centring breaks", u, sig, LANG_NAME[lang], id);
        CHECK_MSG(!(sig >= 0x80 && sig <= 0xBF), msg);
      }
    }
  }
  gLang = LANG_DEFAULT;
}

// one %u too many or too few in a translation is a read of stack garbage
TEST(i18n, los_formatos_coinciden_en_todos_los_idiomas) {
  for (int id = 0; id < STR_COUNT; id++) {
    gLang = LANG_EN;
    std::vector<std::string> ref = specs(T((StrId)id));
    for (int lang = 0; lang < LANG_COUNT; lang++) {
      gLang = (Lang)lang;
      std::vector<std::string> got = specs(T((StrId)id));
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s instead of %s (EN)", LANG_NAME[lang], id,
               T((StrId)id), joinSpecs(got).c_str(), joinSpecs(ref).c_str());
      CHECK_MSG(got == ref, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

// ...and they also have to match what the sketch passes in each call
TEST(i18n, los_formatos_cuadran_con_las_llamadas_del_sketch) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      std::string got = joinSpecs(specs(T((StrId)id)));
      const char *want = expectedSig(id);
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s, expected %s", LANG_NAME[lang], id,
               T((StrId)id), got.c_str(), want);
      CHECK_MSG(got == want, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_estan_en_todos_los_idiomas) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    // the length caps are in BYTES, which only equal characters with the
    // CP437 font. In CJK each kana takes 3 bytes and the real limit is the on-screen
    // width, which can't be measured here: that's checked on the board.
    const bool cjk = LANG_IS_CJK(lang);
    for (int m = 0; m < MED_COUNT; m++) {
      const char *n = medalName(m), *l = medalLabel(m), *d = medalDesc(m);
      char where[64];
      snprintf(where, sizeof(where), "[%s][medal %d]", LANG_NAME[lang], m);
      CHECK_MSG(n && n[0], std::string("empty medalName ") + where);
      CHECK_MSG(l && l[0], std::string("empty medalLabel ") + where);
      CHECK_MSG(d && d[0], std::string("empty medalDesc ") + where);
      // the short label goes in a cell of the medals grid
      if (!cjk && l) CHECK_MSG(strlen(l) <= 6, std::string("label too long ") + where + ": " + l);
      if (!cjk && n) CHECK_MSG(strlen(n) <= 12, std::string("name too long ") + where + ": " + n);
      if (!cjk && d) CHECK_MSG(strlen(d) <= 16, std::string("description too long ") + where + ": " + d);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_no_llevan_acentos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // CJK goes in UTF-8 with the U8g2 font
    gLang = (Lang)lang;
    for (int m = 0; m < MED_COUNT; m++) {
      const char *tab[3] = { medalName(m), medalLabel(m), medalDesc(m) };
      for (int t = 0; t < 3; t++)
        for (const char *c = tab[t]; c && *c; c++)
          CHECK_MSG((unsigned char)*c < 128, std::string("non-ASCII: ") + tab[t]);
    }
  }
  gLang = LANG_DEFAULT;
}

// the box before each event (sports.ino, 400 px) fits 32 letters of 12 px
TEST(i18n, los_textos_de_las_pruebas_caben_en_su_caja) {
  const StrId ids[] = { S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
                        S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL,
                        S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP, S_BONUS_HIGHJUMP,
                        S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE, S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // in CJK the width isn't by bytes: it's checked on the board
    gLang = (Lang)lang;
    for (StrId id : ids)
      CHECK_MSG(strlen(T(id)) <= 32, std::string("doesn't fit in the box [") + LANG_NAME[lang] + "]: " + T(id));
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, el_idioma_se_guarda_y_se_recupera) {
  mockNvsReset();
  setLang(LANG_EN);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  gLang = LANG_ZH;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_EN);
  setLang(LANG_KO);  // the last one in the table
  gLang = LANG_EN;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_KO);
  gLang = LANG_DEFAULT;
}

// the language that isn't the default: the "back to default" tests start from it
static const Lang OTRO_IDIOMA = LANG_DEFAULT == LANG_EN ? LANG_ZH : LANG_EN;

TEST(i18n, sin_ajuste_guardado_arranca_en_el_idioma_por_defecto) {
  mockNvsReset();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  CHECK_EQ((int)LANG_DEFAULT, (int)LANG_EN);  // the web installer starts in English
  gLang = LANG_DEFAULT;
}

// the old "lang" key stored an index into the 9-language table (8 = Chinese):
// it isn't read, so a board coming from that version starts on the default
TEST(i18n, la_clave_vieja_de_9_idiomas_se_ignora) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang", 1);  // it was English; today 1 would be Chinese
  p.end();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, un_idioma_invalido_en_la_nvs_no_rompe_nada) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang2", 200);  // corrupt value
  p.end();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, setLang_rechaza_valores_fuera_de_rango) {
  mockNvsReset();
  setLang(LANG_EN);
  setLang((Lang)LANG_COUNT);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  setLang((Lang)250);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  gLang = LANG_DEFAULT;
}
