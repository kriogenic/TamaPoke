#pragma once
#include <stdint.h>

// Backup of the save on the SD card (/backup.bin): the NVS namespaces
// "tamapoke" (pet, pokedex, points, bag, language...), "chess" and
// "fest". The network and its password ("wifi") are NOT copied. There is only one: each backup
// replaces the previous one.
bool backupSave(uint32_t wallEpoch);   // local time of the backup
bool backupInfo(uint32_t &wallEpoch);  // is there a backup? and from when
// writes the backup into NVS (clears those namespaces first). Afterwards the board must
// reboot without saving anything else (the pet in RAM is the old one).
bool backupRestore();

// the companion there was when the backup was made, as a farm card (without touching the
// current save): to recover one that left (an accidental farewell). now: local time
struct PetRec;
bool backupPetRec(PetRec &r, uint32_t now);
