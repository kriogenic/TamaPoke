#include "walltime.h"
#include "config.h"
#include "holiday.h"  // holWeekday
#include <stdio.h>
#include <time.h>

// days since 1970-01-01 (H. Hinnant, days_from_civil)
static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097LL + (int64_t)doe - 719468;
}

static uint32_t utcAt(int y, int m, int d, int h) { return (uint32_t)(daysFromCivil(y, m, d) * 86400 + h * 3600); }

bool localIsDst(uint32_t utc) {
#if TZ_DST_NA
  time_t t = utc;
  struct tm tm;
  gmtime_r(&t, &tm);
  int y = tm.tm_year + 1900;
  int ini = 8 + (7 - holWeekday(y, 3, 8)) % 7;   // 2nd Sunday of March (the first >= 8)
  int fin = 1 + (7 - holWeekday(y, 11, 1)) % 7;  // 1st Sunday of November
  // at 2:00 local: in UTC, 2 - normal offset at the start and 2 - (offset + 1) at the end
  return utc >= utcAt(y, 3, ini, 2 - TZ_STD_OFFSET_H) && utc < utcAt(y, 11, fin, 1 - TZ_STD_OFFSET_H);
#else
  (void)utc;
  return false;
#endif
}

// written by the network task and read by both: 32 bits, read and written in one go
#define SIN_CIUDAD INT32_MIN
static volatile int32_t gCiudad = SIN_CIUDAD;

void wallSetCityOffset(int32_t secs) {
  if (secs >= -14 * 3600 && secs <= 14 * 3600) gCiudad = secs;
}
void wallClearCityOffset() { gCiudad = SIN_CIUDAD; }

uint32_t wallFromUtc(uint32_t utc) {
  int32_t ciudad = gCiudad;
  if (ciudad != SIN_CIUDAD) return utc + (uint32_t)ciudad;
  return utc + (uint32_t)((TZ_STD_OFFSET_H + (localIsDst(utc) ? 1 : 0)) * 3600);
}

const char *clockHHMM(uint32_t wall, bool h12, char *out, size_t n) {
  unsigned h = (unsigned)((wall / 3600) % 24), m = (unsigned)((wall / 60) % 60);
  if (!h12) {
    snprintf(out, n, "%02u:%02u", h, m);
    return "";
  }
  snprintf(out, n, "%u:%02u", h % 12 ? h % 12 : 12, m);
  return h < 12 ? "AM" : "PM";
}
