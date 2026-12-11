#pragma once
#include <stdint.h>

// Holidays by the RTC's local date: the background is decorated and the pet says hello.
// The lunar-calendar ones (Chinese New Year, Lantern, Dragon Boat,
// Mid-Autumn) are in a table (HOL_LUNAR_FIRST..+N-1); outside it they don't appear.
enum : uint8_t {
  HOL_NONE = 0,
  HOL_NEWYEAR,      // 31 Dec - 1 Jan
  HOL_CNY,          // Chinese New Year's Eve .. 7th day
  HOL_LANTERN,      // 15th of the 1st lunar month
  HOL_VALENTINE,    // 14 Feb
  HOL_EASTER,       // Good Friday .. Easter Monday
  HOL_MOTHER,       // 2nd Sunday of May
  HOL_DRAGONBOAT,   // 5th of the 5th lunar month
  HOL_FATHER,       // 3rd Sunday of June
  HOL_CANADA,       // 1 Jul
  HOL_MIDAUTUMN,    // 15th of the 8th lunar month (and the eve and the day after)
  HOL_THANKSGIVING, // Canada: Saturday..Monday of the 2nd Monday of October
  HOL_HALLOWEEN,    // 25 - 31 Oct
  HOL_CHRISTMAS,    // 20 - 26 Dec
  HOL_BIRTHDAY,     // the owner's birthday (if the date has been set)
  HOL_COUNT
};

#define HOL_LUNAR_FIRST 2026
#define HOL_LUNAR_YEARS 20

// the day's holiday (y, m 1-12, d 1-31); bdayM/bdayD = 0 if there's no birthday
uint8_t holidayOn(int y, int m, int d, int bdayM, int bdayD);
// season (meteorological, for a place with long winters: winter runs
// from December to March, which is when there's snow)
enum : uint8_t { SEASON_SPRING = 0, SEASON_SUMMER, SEASON_AUTUMN, SEASON_WINTER };
uint8_t seasonOf(int m);  // month 1-12
// day of the week (0 = Sunday)
int holWeekday(int y, int m, int d);
// Easter Sunday of that year: *m, *d
void holEaster(int y, int *m, int *d);
