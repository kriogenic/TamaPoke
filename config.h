#pragma once

// The owner's personal data: name, chess.com account, weather location and
// time zone. The real ones go in config_private.h, which is NOT pushed to the
// repository (it's in .gitignore): copy config_private.example.h to
// config_private.h and fill it in. Without that file it builds with these example
// values.
#if __has_include("config_private.h")
#include "config_private.h"
#endif

#ifndef OWNER_NAME
#define OWNER_NAME "Trainer"  // in some phrases ("I love you, ...!")
#endif
static_assert(sizeof(OWNER_NAME) <= 17, "OWNER_NAME: 16 bytes at most (fits in the speech bubbles)");

// name on the home network: http://MDNS_HOST.local (steps and hockey from the phone). If another board
// is on the same network, each one needs its own (otherwise the phone may talk to the other one)
#ifndef MDNS_HOST
#define MDNS_HOST "tamapoke"
#endif

// mailbox for mail with faraway friends (mail.h): ntfy.sh (free, no account) or your own Worker
// (tools/mailbox-worker) with its key. Each board tells its friends its own when they meet
#ifndef MAILBOX_URL
#define MAILBOX_URL "https://ntfy.sh"
#endif
#ifndef MAILBOX_KEY
#define MAILBOX_KEY ""
#endif

#ifndef CHESS_USER
#define CHESS_USER ""  // default chess.com user; the Wi-Fi portal's one wins (empty = only the portal's)
#endif

// default location (the Wi-Fi portal's city wins). Open-Meteo weather: coordinates and IANA
// zone (with "/" written as %2F)
#ifndef WX_LAT
#define WX_LAT "40.71"
#define WX_DEFAULT_PLACE 1  // no location of its own (the web installer): looked up from the connection (wifisync.cpp)
#endif
#ifndef WX_DEFAULT_PLACE
#define WX_DEFAULT_PLACE 0
#endif
#ifndef WX_LON
#define WX_LON "-74.01"
#endif
#ifndef WX_TZ
#define WX_TZ "America%2FNew_York"
#endif

// local time: the POSIX string for NTP and, to turn UTC into wall time
// without touching TZ (walltime.cpp), the normal offset and whether there is daylight saving with
// the US and Canada rule (2nd Sunday of March - 1st Sunday of November)
#ifndef LOCAL_TZ
#define LOCAL_TZ "EST5EDT,M3.2.0,M11.1.0"
#endif
#ifndef TZ_STD_OFFSET_H
#define TZ_STD_OFFSET_H (-5)
#endif
#ifndef TZ_DST_NA
#define TZ_DST_NA 1
#endif
