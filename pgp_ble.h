// Pokemon GO Plus over BLE (NimBLE host API). Moves bytes between the phone
// and pgp_proto; reports events through a queue read from loop().
#pragma once
#include <stdint.h>

#include "pgp_proto.h"

struct PgpBleEvent {
  PgpEvent ev;       // LED event, or PGP_EV_CONNECTED / PGP_EV_DISCONNECTED
  uint8_t shakes;
  uint16_t conn;
};

// starts the controller and host with the clone's MAC; false if anything fails
bool pgpBleStart(const PgpSecrets &s, uint8_t targetConns, bool autocatch, bool autospin);
void pgpBleStop();
bool pgpBleRunning();
void pgpBleSetAuto(bool autocatch, bool autospin);

int pgpBleLinks();      // BLE connections (handshake or not)
int pgpBleConnected();  // connections that finished the handshake
bool pgpBleAdvertising();
int pgpBleAdvError();    // last advertising start error (NimBLE rc), 0 = none

bool pgpBleTake(PgpBleEvent &e);  // non-blocking

// BT address the controller really uses (to check the clone MAC took)
void pgpBleAddr(uint8_t out[6]);
