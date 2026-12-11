#pragma once

// Copy this file to config_private.h (it isn't pushed: it's in .gitignore) and
// put your details in. Anything you don't define here takes the example value from config.h.

#define OWNER_NAME "Ash"
#define CHESS_USER "your_chess_com_username"  // default; the Wi-Fi portal's one wins

#define WX_LAT "40.71"
#define WX_LON "-74.01"
#define WX_TZ "America%2FNew_York"

#define LOCAL_TZ "EST5EDT,M3.2.0,M11.1.0"
#define TZ_STD_OFFSET_H (-5)
#define TZ_DST_NA 1

// mail with faraway friends: ntfy.sh by default (public, no key). With your own Worker
// (tools/mailbox-worker/README.md) put its address and the key; all friends, the same one
// #define MAILBOX_URL "https://tamapoke-mailbox.<your-subdomain>.workers.dev"
// #define MAILBOX_KEY "the KEY secret you set with wrangler"
