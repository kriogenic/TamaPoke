// Which saved Wi-Fi network to try first (wifipick.h).
#include "framework.h"
#include "../wifipick.h"

TEST(wifipick, se_prueba_primero_la_de_mas_senal) {
  const char *saved[WIFI_SLOTS] = { "Home", "School", "" };
  const char *seen[] = { "Neighbour", "School", "Home" };
  const int16_t rssi[] = { -40, -55, -72 };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, seen, rssi, 3, -1, out), (uint8_t)2);
  CHECK_EQ(out[0], (uint8_t)1);  // School, -55
  CHECK_EQ(out[1], (uint8_t)0);  // Home, -72
}

TEST(wifipick, las_que_no_se_ven_no_se_prueban) {
  const char *saved[WIFI_SLOTS] = { "Home", "School", "Phone" };
  const char *seen[] = { "Phone", "Other" };
  const int16_t rssi[] = { -60, -30 };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, seen, rssi, 2, 0, out), (uint8_t)1);
  CHECK_EQ(out[0], (uint8_t)2);
}

TEST(wifipick, un_nombre_repetido_cuenta_con_su_mejor_senal) {
  const char *saved[WIFI_SLOTS] = { "Home", "School", nullptr };
  const char *seen[] = { "Home", "School", "Home" };  // two access points of Home
  const int16_t rssi[] = { -80, -60, -45 };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, seen, rssi, 3, -1, out), (uint8_t)2);
  CHECK_EQ(out[0], (uint8_t)0);
  CHECK_EQ(out[1], (uint8_t)1);
}

TEST(wifipick, sin_ver_ninguna_se_prueba_la_ultima_buena) {
  const char *saved[WIFI_SLOTS] = { "Home", "Hidden", "" };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, nullptr, nullptr, 0, 1, out), (uint8_t)1);
  CHECK_EQ(out[0], (uint8_t)1);  // it may be a hidden network
  CHECK_EQ(wifiOrder(saved, nullptr, nullptr, 0, -1, out), (uint8_t)1);
  CHECK_EQ(out[0], (uint8_t)0);  // no last good one: the first saved
}

TEST(wifipick, la_ultima_buena_vaciada_no_se_prueba) {
  const char *saved[WIFI_SLOTS] = { "", "School", "" };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, nullptr, nullptr, 0, 0, out), (uint8_t)1);
  CHECK_EQ(out[0], (uint8_t)1);
}

TEST(wifipick, sin_redes_guardadas_nada) {
  const char *saved[WIFI_SLOTS] = { "", nullptr, "" };
  const char *seen[] = { "Home" };
  const int16_t rssi[] = { -50 };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, seen, rssi, 1, 0, out), (uint8_t)0);
}

TEST(wifipick, los_nombres_distinguen_mayusculas) {
  const char *saved[WIFI_SLOTS] = { "home", "", "" };
  const char *seen[] = { "Home" };
  const int16_t rssi[] = { -50 };
  uint8_t out[WIFI_SLOTS];
  CHECK_EQ(wifiOrder(saved, seen, rssi, 1, -1, out), (uint8_t)1);  // not seen: blind
  CHECK_EQ(out[0], (uint8_t)0);
}

TEST(wifipick, la_lista_del_portal_sin_repetidos_ni_ocultas_de_mas_a_menos_senal) {
  const char *seen[] = { "Home", "", "Neighbour", "Home", "School", nullptr };
  int16_t rssi[] = { -70, -40, -80, -50, -60, -30 };
  uint8_t out[8];
  uint8_t n = wifiNearby(seen, rssi, 6, out, 8);
  CHECK_EQ(n, (uint8_t)3);  // the hidden one ("" or nameless) doesn't come out; "Home" once
  CHECK_EQ(out[0], (uint8_t)3);  // "Home" with its best signal (-50)
  CHECK_STREQ(seen[out[1]], "School");
  CHECK_STREQ(seen[out[2]], "Neighbour");
  CHECK_EQ(wifiNearby(seen, rssi, 6, out, 2), (uint8_t)2);  // with a cap
  CHECK_EQ(wifiNearby(seen, rssi, 0, out, 8), (uint8_t)0);  // nothing scanned
}
