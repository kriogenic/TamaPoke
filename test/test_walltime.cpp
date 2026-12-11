// Local time from UTC (walltime.cpp), with the zone from config.h.
#include "framework.h"
#include "../walltime.h"
#include "../config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const long OFF = TZ_STD_OFFSET_H * 3600L;  // standard offset in seconds

#if TZ_DST_NA
TEST(walltime, cambios_de_hora_de_2026_y_2027) {
  // it starts at 2:00 local on the 2nd Sunday of March and ends at 2:00 (summer
  // time) on the 1st Sunday of November: in UTC, 2:00 - offset and 1:00 - offset
  const uint32_t ini26 = 1772928000u + 2 * 3600 - OFF;  // 2026-03-08
  const uint32_t fin26 = 1793491200u + 1 * 3600 - OFF;  // 2026-11-01
  const uint32_t ini27 = 1804982400u + 2 * 3600 - OFF;  // 2027-03-14
  const uint32_t fin27 = 1825545600u + 1 * 3600 - OFF;  // 2027-11-07
  CHECK(!localIsDst(ini26 - 1));
  CHECK(localIsDst(ini26));
  CHECK(localIsDst(fin26 - 1));
  CHECK(!localIsDst(fin26));
  CHECK(!localIsDst(ini27 - 1));
  CHECK(localIsDst(ini27));
  CHECK(localIsDst(fin27 - 1));
  CHECK(!localIsDst(fin27));
}
#endif

TEST(walltime, hora_de_pared) {
  // 2026-11-06 12:00 UTC: standard time
  CHECK_EQ(wallFromUtc(1793966400u), (uint32_t)(1793966400u + OFF));
  // 2026-07-01 16:00 UTC: in summer, one hour more if there's daylight saving time
  CHECK_EQ(wallFromUtc(1782921600u), (uint32_t)(1782921600u + OFF + (TZ_DST_NA ? 3600 : 0)));
}

// against the PC's libc with the LOCAL_TZ string (that way it's also checked that
// TZ_STD_OFFSET_H and TZ_DST_NA match it): every hour around the
// 2026-2045 changes and one date per week
TEST(walltime, coincide_con_la_libc_y_local_tz) {
  const char *antes = getenv("TZ");
  char guardada[64] = "";
  if (antes) snprintf(guardada, sizeof(guardada), "%s", antes);
  setenv("TZ", LOCAL_TZ, 1);
  tzset();
  int fallos = 0;
  for (uint32_t u = 1767225600u; u < 2398377600u && fallos < 5; u += 3600) {  // 2026-01-01 .. 2046-01-01
    struct tm tm;
    time_t t = u;
    localtime_r(&t, &tm);
    bool cerca = (tm.tm_mon == 2 || tm.tm_mon == 10) && tm.tm_mday <= 15;  // March or November, up to the 15th
    if (!cerca && (u / 3600) % (24 * 7) != 0) continue;
    uint32_t esperado = (uint32_t)timegm(&tm);
    if (wallFromUtc(u) != esperado) {
      char m[48];
      snprintf(m, sizeof(m), "utc=%lu", (unsigned long)u);
      CHECK_MSG(false, m);
      fallos++;
    }
  }
  if (antes) setenv("TZ", guardada, 1);
  else unsetenv("TZ");
  tzset();
}

// the portal's city: it sends its offset (the one Open-Meteo gives with the weather) and it can be removed
TEST(walltime, el_desfase_de_la_ciudad_manda_y_se_quita) {
  const uint32_t julio = 1782921600u;  // 2026-07-01 16:00 UTC
  const uint32_t cfg = wallFromUtc(julio);
  wallSetCityOffset(8 * 3600);  // Shanghai
  CHECK_EQ(wallFromUtc(julio), julio + 8 * 3600);
  wallSetCityOffset(-(2 * 3600 + 30 * 60));  // Newfoundland in summer
  CHECK_EQ(wallFromUtc(julio), julio - (2 * 3600 + 30 * 60));
  wallSetCityOffset(20 * 3600);  // doesn't exist: the previous one stays
  CHECK_EQ(wallFromUtc(julio), julio - (2 * 3600 + 30 * 60));
  wallClearCityOffset();
  CHECK_EQ(wallFromUtc(julio), cfg);
}

// the clock in 24 h or in 12 h with AM/PM (issue #15)
TEST(walltime, reloj_de_24_y_de_12_horas) {
  char t[8];
  const uint32_t dia = 20000u * 86400u;  // any day: only the time counts
  struct { unsigned h, m; const char *h24, *h12, *ap; } C[] = {
    { 0, 0, "00:00", "12:00", "AM" },  { 0, 5, "00:05", "12:05", "AM" },  { 7, 5, "07:05", "7:05", "AM" },
    { 11, 59, "11:59", "11:59", "AM" }, { 12, 0, "12:00", "12:00", "PM" }, { 12, 30, "12:30", "12:30", "PM" },
    { 15, 30, "15:30", "3:30", "PM" },  { 23, 59, "23:59", "11:59", "PM" },
  };
  for (auto &c : C) {
    uint32_t e = dia + c.h * 3600 + c.m * 60 + 59;  // the seconds don't count
    CHECK_STREQ(clockHHMM(e, false, t, sizeof(t)), "");
    CHECK_STREQ(t, c.h24);
    CHECK_STREQ(clockHHMM(e, true, t, sizeof(t)), c.ap);
    CHECK_STREQ(t, c.h12);
  }
}
