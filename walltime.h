#pragma once
#include <stddef.h>
#include <stdint.h>

// Local time from UTC (NTP's), without touching the TZ variable: the
// rest of the firmware relies on TZ = UTC to turn "wall" time into an epoch
// (see rtcbat.cpp), and changing it from the network task would break it.
// The zone is in config.h: TZ_STD_OFFSET_H (normal offset) and, if TZ_DST_NA,
// one hour more from the 2nd Sunday of March at 2:00 until the 1st Sunday of
// November at 2:00 (the US and Canada rule, the same as LOCAL_TZ).
// With a city in the Wi-Fi portal its current offset wins (with daylight saving already
// included), which Open-Meteo gives with every forecast: the clock is corrected by the NTP that comes right
// after, so a time change arrives at the same moment it did with the config.h rule.
bool localIsDst(uint32_t utc);
uint32_t wallFromUtc(uint32_t utc);  // local "wall" time as an epoch
void wallSetCityOffset(int32_t secs);  // seconds east of UTC; outside +-14 h it's ignored
void wallClearCityOffset();            // back to the config.h zone

// a clock's time, for display (issue #15): with 24 h "07:05" and returns ""; with 12 h "7:05"
// and returns "AM" or "PM" (0:05 is 12:05 AM and 12:05 is 12:05 PM)
const char *clockHHMM(uint32_t wall, bool h12, char *out, size_t n);
