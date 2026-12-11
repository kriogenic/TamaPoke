// Tests of the chess points rules (chess.cpp) with JSON like that of
// chess.com's public API.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../chess.h"
#include <ctype.h>
#include <string.h>
#include <string>

// a miniature monthly archive: just what's needed from each game
// the player is ME (the account of the marks, st.owner): @ME@ is replaced by it and
// @ME_UP@ by the same in capitals (it's compared case-insensitively)
static const char *const YO = "tp-tester_1";
static const char *ARCHIVO_T = R"({"games":[
  {"end_time":1000,"time_control":"600","white":{"username":"@ME_UP@","result":"win"},
   "black":{"username":"rival1","result":"checkmated"}},
  {"end_time":2000,"time_control":"600","white":{"username":"rival2","result":"win"},
   "black":{"username":"@ME@","result":"resigned"}},
  {"end_time":3000,"time_control":"900+10","white":{"username":"rival3","result":"agreed"},
   "black":{"username":"@ME@","result":"agreed"}},
  {"end_time":4000,"time_control":"300","white":{"username":"@ME@","result":"win"},
   "black":{"username":"rival4","result":"timeout"}},
  {"end_time":5000,"time_control":"-","white":{"username":"@ME@","result":"win"},
   "black":{"username":"Coach-BotezSisters","result":"resigned"}},
  {"end_time":6000,"time_control":"1/259200","white":{"username":"@ME@","result":"win"},
   "black":{"username":"rival5","result":"resigned"}}
]})";

static std::string conJugador(const char *t) {
  std::string s(t), yo(YO), yoUp(YO);
  for (char &c : yoUp) c = (char)toupper((unsigned char)c);
  for (size_t i; (i = s.find("@ME_UP@")) != std::string::npos;) s.replace(i, 7, yoUp);
  for (size_t i; (i = s.find("@ME@")) != std::string::npos;) s.replace(i, 4, yo);
  return s;
}
static const std::string ARCHIVO_S = conJugador(ARCHIVO_T);
static const char *ARCHIVO = ARCHIVO_S.c_str();

static ChessState deYo() {
  ChessState st;
  strcpy(st.owner, YO);
  return st;
}

static void cargar(JsonDocument &doc, const char *json) {
  JsonDocument filtro;
  chessArchiveFilter(filtro);
  DeserializationError e = deserializeJson(doc, json, DeserializationOption::Filter(filtro));
  CHECK_MSG(!e, e.c_str());
}

TEST(chess, que_partidas_cuentan) {
  CHECK(chessCountsTimeControl("600"));
  CHECK(chessCountsTimeControl("600+5"));
  CHECK(chessCountsTimeControl("900+10"));
  CHECK(chessCountsTimeControl("1800"));
  CHECK(chessCountsTimeControl("1/259200"));  // daily
  CHECK(!chessCountsTimeControl("300"));
  CHECK(!chessCountsTimeControl("180+2"));
  CHECK(!chessCountsTimeControl("599"));
  CHECK(!chessCountsTimeControl("-"));        // no clock: bots
  CHECK(!chessCountsTimeControl(""));
  CHECK(!chessCountsTimeControl(nullptr));
}

TEST(chess, ganar_10_tablas_7_perder_5) {
  JsonDocument doc;
  cargar(doc, ARCHIVO);
  ChessState st = deYo();
  ChessReport rep;
  chessScoreArchive(doc.as<JsonVariantConst>(), st, rep);
  // they count: 600 win (10), 600 loss (5), 900+10 draw (7), daily win (10)
  // they don't count: the 5 min one nor the bot one
  CHECK_EQ(rep.games, (uint16_t)4);
  CHECK_EQ(rep.wins, (uint16_t)2);
  CHECK_EQ(rep.gamePts, (int32_t)32);
  CHECK_EQ(rep.newestEnd, (uint32_t)6000);
}

TEST(chess, cada_final_de_chess_com) {
  CHECK_EQ(chessGamePoints("win"), (int32_t)PTS_WIN);
  // draws
  CHECK_EQ(chessGamePoints("agreed"), (int32_t)PTS_DRAW);
  CHECK_EQ(chessGamePoints("repetition"), (int32_t)PTS_DRAW);
  CHECK_EQ(chessGamePoints("stalemate"), (int32_t)PTS_DRAW);
  CHECK_EQ(chessGamePoints("insufficient"), (int32_t)PTS_DRAW);
  CHECK_EQ(chessGamePoints("50move"), (int32_t)PTS_DRAW);
  CHECK_EQ(chessGamePoints("timevsinsufficient"), (int32_t)PTS_DRAW);
  // losses, and what isn't known counts as a loss
  CHECK_EQ(chessGamePoints("checkmated"), (int32_t)PTS_LOSS);
  CHECK_EQ(chessGamePoints("resigned"), (int32_t)PTS_LOSS);
  CHECK_EQ(chessGamePoints("timeout"), (int32_t)PTS_LOSS);
  CHECK_EQ(chessGamePoints("abandoned"), (int32_t)PTS_LOSS);
  CHECK_EQ(chessGamePoints(""), (int32_t)PTS_LOSS);
  CHECK_EQ(chessGamePoints(nullptr), (int32_t)PTS_LOSS);
  // losing is never worth more than drawing, nor drawing more than winning
  CHECK(PTS_LOSS < PTS_DRAW && PTS_DRAW < PTS_WIN);
}

TEST(chess, no_cuenta_dos_veces_la_misma_partida) {
  JsonDocument doc;
  cargar(doc, ARCHIVO);
  ChessState st = deYo();
  ChessReport a;
  chessScoreArchive(doc.as<JsonVariantConst>(), st, a);
  chessCommit(st, a);
  CHECK_EQ(st.watermark, (uint32_t)6000);
  ChessReport b;
  chessScoreArchive(doc.as<JsonVariantConst>(), st, b);
  CHECK_EQ(b.games, (uint16_t)0);
  CHECK_EQ(b.total(), (int32_t)0);
  CHECK_EQ(st.watermark, (uint32_t)6000);  // without new games it doesn't go back
}

TEST(chess, un_mes_pasado_ya_bajado_avanza_la_marca_aunque_no_haya_partidas) {
  ChessState st = deYo();
  st.watermark = 1000;  // the last game, long ago: without this the same 3 months were always downloaded
  chessArchiveDone(st, 2026, 7, 2026, 11);
  CHECK_EQ(st.watermark, (uint32_t)1785542399);  // 2026-07-31 23:59:59 UTC
  chessArchiveDone(st, 2026, 12, 2027, 1);       // December: the next month is January of the next year
  CHECK_EQ(st.watermark, (uint32_t)1798761599);  // 2026-12-31 23:59:59 UTC
}

TEST(chess, el_mes_actual_no_mueve_la_marca) {
  ChessState st = deYo();
  st.watermark = 1000;
  chessArchiveDone(st, 2026, 11, 2026, 11);  // it can still bring games
  CHECK_EQ(st.watermark, (uint32_t)1000);
  chessArchiveDone(st, 2027, 1, 2026, 11);  // odd clock: a "future" month
  CHECK_EQ(st.watermark, (uint32_t)1000);
}

TEST(chess, cerrar_un_mes_nunca_retrocede_la_marca) {
  ChessState st = deYo();
  st.watermark = 1798761599;  // already in January 2027
  chessArchiveDone(st, 2024, 2, 2027, 1);  // leap February of 2024, far back
  CHECK_EQ(st.watermark, (uint32_t)1798761599);
  st.watermark = 0;
  chessArchiveDone(st, 2024, 2, 2027, 1);
  CHECK_EQ(st.watermark, (uint32_t)1709251199);  // 2024-02-29 23:59:59 UTC
}

TEST(chess, solo_cuenta_lo_posterior_a_la_marca) {
  JsonDocument doc;
  cargar(doc, ARCHIVO);
  ChessState st = deYo();
  st.watermark = 2500;  // the first two were already counted
  ChessReport rep;
  chessScoreArchive(doc.as<JsonVariantConst>(), st, rep);
  CHECK_EQ(rep.games, (uint16_t)2);  // 900+10 draw and the daily one
  CHECK_EQ(rep.gamePts, (int32_t)17);  // draw 7 + daily win 10
}

static void stats(JsonDocument &doc, int rapid, int daily, int tactics, int rush) {
  char json[256];
  snprintf(json, sizeof(json),
           R"({"chess_rapid":{"best":{"rating":%d}},"chess_daily":{"best":{"rating":%d}},)"
           R"("tactics":{"highest":{"rating":%d}},"puzzle_rush":{"best":{"score":%d}}})",
           rapid, daily, tactics, rush);
  deserializeJson(doc, json);
}

TEST(chess, la_primera_vez_solo_apunta_las_marcas) {
  JsonDocument doc;
  stats(doc, 978, 976, 1582, 27);
  ChessState st;
  ChessReport rep;
  chessScoreStats(doc.as<JsonVariantConst>(), st, rep);
  CHECK(st.baseline);
  CHECK_EQ(rep.bonusPts, (int32_t)0);
  CHECK_EQ(st.bestRapid, (uint16_t)978);
  CHECK_EQ(st.hundredRapid, (uint16_t)900);
}

TEST(chess, records_y_centenas_dan_puntos_una_vez) {
  JsonDocument doc;
  ChessState st;
  ChessReport base;
  stats(doc, 978, 976, 1582, 27);
  chessScoreStats(doc.as<JsonVariantConst>(), st, base);

  JsonDocument doc2;
  stats(doc2, 1012, 976, 1600, 28);  // goes past 1000 in rapid, tactics and rush records
  ChessReport rep;
  chessScoreStats(doc2.as<JsonVariantConst>(), st, rep);
  CHECK(rep.newBestRapid);
  CHECK(!rep.newBestDaily);
  CHECK(rep.newTactics);
  CHECK(rep.newRush);
  CHECK_EQ(rep.hundreds, (uint16_t)1);
  CHECK_EQ(rep.bonusPts, (int32_t)(PTS_BEST_RATING + PTS_HUNDRED + PTS_TACTICS_BEST + PTS_RUSH_BEST));

  ChessReport otra;  // same marks: nothing
  chessScoreStats(doc2.as<JsonVariantConst>(), st, otra);
  CHECK_EQ(otra.bonusPts, (int32_t)0);
}

TEST(chess, saltar_dos_centenas_paga_las_dos) {
  JsonDocument doc;
  ChessState st;
  ChessReport base;
  stats(doc, 950, 0, 0, 0);
  chessScoreStats(doc.as<JsonVariantConst>(), st, base);
  JsonDocument doc2;
  stats(doc2, 1105, 0, 0, 0);
  ChessReport rep;
  chessScoreStats(doc2.as<JsonVariantConst>(), st, rep);
  CHECK_EQ(rep.hundreds, (uint16_t)2);  // 1000 and 1100
  CHECK_EQ(st.hundredRapid, (uint16_t)1100);
}

TEST(chess, sin_partidas_diarias_no_falla) {
  JsonDocument doc;
  deserializeJson(doc, R"({"chess_rapid":{"best":{"rating":900}}})");
  ChessState st;
  ChessReport rep;
  chessScoreStats(doc.as<JsonVariantConst>(), st, rep);
  CHECK_EQ(st.bestDaily, (uint16_t)0);
  CHECK_EQ(st.tacticsHigh, (uint16_t)0);
}

TEST(chess, el_estado_se_guarda) {
  mockNvsReset();
  ChessState st;
  st.watermark = 1793922634u;
  st.baseline = true;
  st.bestRapid = 978;
  st.hundredRapid = 900;
  st.tacticsHigh = 1582;
  st.rushBest = 27;
  chessSave(st);
  ChessState q;
  chessLoad(q);
  CHECK_EQ(q.watermark, st.watermark);
  CHECK(q.baseline);
  CHECK_EQ(q.bestRapid, (uint16_t)978);
  CHECK_EQ(q.hundredRapid, (uint16_t)900);
  CHECK_EQ(q.tacticsHigh, (uint16_t)1582);
  CHECK_EQ(q.rushBest, (uint16_t)27);
}

TEST(chess, el_ultimo_resumen_se_guarda) {
  mockNvsReset();
  ChessReport r;
  uint32_t day = 0;
  CHECK(!chessLoadReport(r, day));
  ChessReport a;
  a.games = 3;
  a.wins = 2;
  a.gamePts = 21;
  a.bonusPts = 20;
  chessSaveReport(a, 20763);
  CHECK(chessLoadReport(r, day));
  CHECK_EQ(day, (uint32_t)20763);
  CHECK_EQ(r.games, (uint16_t)3);
  CHECK_EQ(r.wins, (uint16_t)2);
  CHECK_EQ(r.total(), (int32_t)41);
}

TEST(chess, sin_cuenta_no_cuenta_ninguna_partida) {
  JsonDocument doc;
  cargar(doc, R"({"games":[{"end_time":1000,"time_control":"600","white":{"result":"win"},)"
              R"("black":{"username":"rival1","result":"checkmated"}}]})");
  ChessState st;  // empty owner (and the game without a white user: "" must not match "")
  ChessReport rep;
  chessScoreArchive(doc.as<JsonVariantConst>(), st, rep);
  CHECK_EQ(rep.games, (uint16_t)0);
}

TEST(chess, solo_cuentan_las_partidas_de_la_cuenta_apuntada) {
  JsonDocument doc;
  cargar(doc, ARCHIVO);
  ChessState st;
  strcpy(st.owner, "rival2");  // another account: only its 600 win (the 2nd game)
  ChessReport rep;
  chessScoreArchive(doc.as<JsonVariantConst>(), st, rep);
  CHECK_EQ(rep.games, (uint16_t)1);
  CHECK_EQ(rep.wins, (uint16_t)1);
}

// ---- the chess.com account (Wi-Fi portal or CHESS_USER) ----

TEST(chess, el_usuario_se_pasa_a_minusculas_y_solo_admite_letras_numeros_y_guiones) {
  char u[CHESS_USER_MAX + 1];
  CHECK(chessNormUser("Magnus_Fan-2015", u, sizeof(u)));
  CHECK_STREQ(u, "magnus_fan-2015");
  CHECK(chessNormUser("abc", u, sizeof(u)));
  CHECK_STREQ(u, "abc");
  const char *malos[] = { "", "ab", "with space", "a.b.c", "@someone", "abc/def", "caf\xc3\xa9",
                          "https://www.chess.com/member/abc" };
  for (const char *m : malos) {
    strcpy(u, "junk");
    CHECK_MSG(!chessNormUser(m, u, sizeof(u)), m);
    CHECK_STREQ(u, "");  // never leaves half a user
  }
  CHECK(!chessNormUser(nullptr, u, sizeof(u)));
  std::string largo(CHESS_USER_MAX, 'a');
  CHECK(chessNormUser(largo.c_str(), u, sizeof(u)));
  CHECK_EQ(strlen(u), (size_t)CHESS_USER_MAX);
  largo += 'a';
  CHECK(!chessNormUser(largo.c_str(), u, sizeof(u)));
  char corto[8];
  CHECK(!chessNormUser("abc", corto, sizeof(corto)));  // buffer too small
}

TEST(chess, la_cuenta_del_portal_manda_sobre_la_compilada) {
  mockNvsReset();
  char compilada[CHESS_USER_MAX + 1];
  bool hay = chessNormUser(CHESS_USER, compilada, sizeof(compilada));
  char u[CHESS_USER_MAX + 1];
  CHECK_EQ(chessAccount(u, sizeof(u)), hay);  // no portal: the one from config_private.h (or none)
  CHECK_EQ(chessHasAccount(), hay);
  if (hay) CHECK_STREQ(u, compilada);
  chessSaveUser("other_account");
  CHECK(chessAccount(u, sizeof(u)));
  CHECK_STREQ(u, "other_account");
  CHECK(chessHasAccount());
  chessSaveUser("");  // "-" in the portal: it's deleted and the compiled one applies again
  CHECK_EQ(chessAccount(u, sizeof(u)), hay);
  CHECK_EQ(mockNvsKeyCount("chess"), (size_t)0);
}

TEST(chess, la_cuenta_de_las_marcas_se_guarda) {
  mockNvsReset();
  ChessState st = deYo();
  st.baseline = true;
  chessSave(st);
  ChessState q;
  chessLoad(q);
  CHECK_STREQ(q.owner, YO);
  mockNvsReset();
  ChessState vacio;
  chessLoad(vacio);  // NVS from before this change: no "own"
  CHECK_STREQ(vacio.owner, "");
}

static ChessState conMarcas(const char *owner, uint32_t wm) {
  ChessState st;
  strcpy(st.owner, owner);
  st.watermark = wm;
  st.baseline = true;
  st.bestRapid = 978;
  st.bestDaily = 976;
  st.hundredRapid = 900;
  st.tacticsHigh = 1582;
  st.rushBest = 27;
  return st;
}

TEST(chess, la_primera_vez_cuenta_desde_la_medianoche_de_hoy) {
  ChessState st;
  CHECK(chessPrepare(st, "abc", "", 1790000000u));
  CHECK_STREQ(st.owner, "abc");
  CHECK(!st.baseline);
  CHECK_EQ(st.watermark, 1790000000u);
}

TEST(chess, la_misma_cuenta_no_toca_nada) {
  ChessState st = conMarcas("abc", 1790000500u);
  CHECK(!chessPrepare(st, "abc", "", 1790086400u));
  CHECK(st.baseline);
  CHECK_EQ(st.watermark, 1790000500u);  // with marks taken the watermark stays
  CHECK_EQ(st.bestRapid, (uint16_t)978);
}

TEST(chess, las_marcas_de_antes_de_apuntar_la_cuenta_son_de_chess_user) {
  // older firmware: no "own" in NVS; with the same compiled account nothing is lost
  ChessState st = conMarcas("", 1790000500u);
  CHECK(!chessPrepare(st, "abc", "ABC", 1790086400u));
  CHECK_STREQ(st.owner, "abc");
  CHECK(st.baseline);
  CHECK_EQ(st.bestRapid, (uint16_t)978);
  CHECK_EQ(st.watermark, 1790000500u);
  // and if another one was set in the portal, those marks weren't theirs
  ChessState otra = conMarcas("", 1790000500u);
  CHECK(chessPrepare(otra, "xyz", "abc", 1790086400u));
  CHECK(!otra.baseline);
  CHECK_STREQ(otra.owner, "xyz");
}

TEST(chess, cambiar_de_cuenta_vuelve_a_la_primera_sincronizacion) {
  ChessState st = conMarcas("abc", 1790000500u);  // synced days ago
  CHECK(chessPrepare(st, "xyz", "", 1790600000u));
  CHECK_STREQ(st.owner, "xyz");
  CHECK(!st.baseline);
  CHECK_EQ(st.bestRapid, (uint16_t)0);
  CHECK_EQ(st.hundredRapid, (uint16_t)0);
  CHECK_EQ(st.watermark, 1790600000u);  // from today's midnight: the past isn't paid
  // the new account's first sync only records its marks
  JsonDocument doc;
  stats(doc, 1500, 1400, 2000, 40);
  ChessReport rep;
  chessScoreStats(doc.as<JsonVariantConst>(), st, rep);
  CHECK(st.baseline);
  CHECK_EQ(rep.bonusPts, (int32_t)0);
  CHECK_EQ(st.bestRapid, (uint16_t)1500);
  CHECK_EQ(st.hundredRapid, (uint16_t)1500);
}

TEST(chess, cambiar_de_cuenta_y_volver_no_paga_dos_veces_lo_de_hoy) {
  // games up to 1790003000 were already counted today; it's switched and switched back the same day
  ChessState st = conMarcas("abc", 1790003000u);
  CHECK(chessPrepare(st, "xyz", "", 1790000000u));
  CHECK_EQ(st.watermark, 1790003000u);  // doesn't go back to midnight
  st.baseline = true;  // (the other one was synced)
  CHECK(chessPrepare(st, "abc", "", 1790000000u));
  CHECK_EQ(st.watermark, 1790003000u);
}
