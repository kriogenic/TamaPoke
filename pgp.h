// Pokemon GO Plus emulator service: the one API the rest of the sketch uses.
// Settings in NVS namespace "pgp"; secrets only from /secrets.csv on the SD
// (held in RAM while running, never saved). Needs SD_MMC already mounted.
#pragma once
#include <stdint.h>

#include "pgp_proto.h"

enum PgpState : uint8_t {
  PGP_ST_OFF,         // switched off
  PGP_ST_NO_SD,       // on, but no SD card
  PGP_ST_NO_SECRETS,  // on, but no valid row in /secrets.csv
  PGP_ST_FAILED,      // on, but the radio didn't start
  PGP_ST_PAUSED,      // on, radio lent to the friends page
  PGP_ST_WAITING,     // advertising, no phone yet
  PGP_ST_HANDSHAKE,   // a phone is connecting
  PGP_ST_CONNECTED,   // the app is talking to us
};

#define PGP_MAX_DEVICES 8  // rows of secrets.csv shown in the picker

void pgpBegin();            // setup(), after the SD card: starts it if it was left on
void pgpLoop(uint32_t now); // loop(): idle switch-off

bool pgpSetEnabled(bool on);  // saves the choice; false if it couldn't start
bool pgpEnabled();
PgpState pgpState();
bool pgpActive();             // radio running: keeps light sleep away

// events for the pet: catches, spins, connect, auto-off...
bool pgpTake(PgpEvent &ev, uint8_t &shakes);

// the friends page needs the radio for ESP-NOW
void pgpPause();
void pgpResume();

bool pgpAutoCatch();
bool pgpAutoSpin();
void pgpSetAutoCatch(bool on);
void pgpSetAutoSpin(bool on);

// devices in secrets.csv (names only); re-reads the card
int pgpDeviceCount();
const char *pgpDeviceName(int i);
const char *pgpDeviceAdvName(int i);  // the name it broadcasts (icon column)
int pgpDevice();
void pgpSetDevice(int i);  // restarts the radio if it is on

// LED on the header (GO_LED_PIN): lit while the GO Plus is running, if it's switched on
bool pgpLed();
void pgpSetLed(bool on);
uint8_t pgpLedLevel();           // %
void pgpSetLedLevel(uint8_t pct);  // right away, without saving (the slider moves)
void pgpSaveLedLevel();            // the finger lifted: saves it if it changed

void pgpSetIdleTimeout(uint32_t ms);  // console testing; 0 = default 5 min
uint32_t pgpIdleLeftMs(uint32_t now); // 0 when connected or off
void pgpStatusLine(char *buf, int len);  // console
