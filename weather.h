#pragma once
#include <stdint.h>
#include <ArduinoJson.h>

// Real weather for the location (Open-Meteo, no key) for the background: rain,
// snow, fog, storm, clouds; and sunrise/sunset for day and
// night. Here only what doesn't depend on the hardware (tested on the PC); the
// download is in wifisync.cpp.

#define WX_EVERY_MS (60UL * 60 * 1000)      // updated every hour (with USB)
#define WX_EVERY_BATT_MS (3UL * 60 * 60 * 1000)  // on battery, every 3 h (the radio is what costs the most)
#define WX_BATT_QUIET_UNTIL 6                // on battery, it doesn't connect from 0 to 6 h
#define WX_STALE_MS (4UL * 60 * 60 * 1000)  // no data from the last 4 h: normal sky (on battery it's requested every 3)

enum : uint8_t { WX_UNKNOWN = 0, WX_CLEAR, WX_CLOUDY, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM };

struct Weather {
  bool valid = false;
  uint8_t kind = WX_UNKNOWN;
  int16_t sunriseMin = -1, sunsetMin = -1;  // minute of the local day, -1 = unknown
  int8_t tempC = 0;
  int16_t tempF = 32;  // the same in Fahrenheit, only for display (the logic uses tempC)
  int32_t utcOffset = INT32_MIN;  // current offset at the location (seconds, with daylight saving); MIN = not provided
};

// Open-Meteo WMO code -> WX_*
uint8_t wxFromWmo(int code);
// "2026-11-06T07:05" -> 425 (minute of the day); -1 if it can't be parsed
int16_t wxMinuteOf(const char *iso);
// response of /v1/forecast?current=weather_code,temperature_2m&daily=sunrise,sunset
bool weatherParse(JsonVariantConst doc, Weather &w);

// the location: config.h's (WX_LAT, WX_LON, WX_TZ) or the Wi-Fi portal's city, which is
// looked up with Open-Meteo's geocoder (it understands "Springfield, IL" or "Lyon, France")
struct Place {
  char name[96] = "";       // "Springfield, Illinois, United States"
  char lat[12] = "", lon[12] = "";  // with 2 decimals (~1 km), as they go in the URL
  char tz[40] = "";         // IANA zone, "America/Chicago"
};
// response of geocoding-api.open-meteo.com/v1/search: the first result; false if none
bool placeParse(JsonVariantConst doc, Place &p);
// response of ipapi.co/json/ (where the internet connection is); false if it says error
bool placeFromIp(JsonVariantConst doc, Place &p);
// the IANA zone the phone sends from the portal: "America/Chicago" yes, "UTC" or "Etc/GMT+4" no
bool zoneOk(const char *iana);
// the city that names the zone: "America/Argentina/Buenos_Aires" -> "Buenos Aires"
void zoneCity(const char *iana, char *out, size_t cap);
// for the URL: anything that isn't a letter, digit or -_.~ goes as %XX (UTF-8 included)
void urlEncode(const char *s, char *out, size_t cap);

// phase of the day by local time: day, dawn/dusk (near sunrise or
// sunset) or night. Without sun data: it rises at 6:30 and sets at 19:30.
enum : uint8_t { PH_DAY = 0, PH_TWILIGHT, PH_NIGHT };
#define TWILIGHT_BEFORE 30  // minutes of "dawn/dusk light" before...
#define TWILIGHT_AFTER 40   // ...and after sunrise (the other way round at sunset)
uint8_t dayPhase(int minuteOfDay, int sunriseMin, int sunsetMin);
