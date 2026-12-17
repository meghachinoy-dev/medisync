#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>
#include "config.h"

// ─── Settings that must survive a reboot, kept in flash (EEPROM emulation) ───
//   • which side (A or B) each gate disc rests on — moving a disc to the wrong
//     side at boot would drop a capsule
//   • the capsule count of each tube
// Writes happen only after a dispense or a refill (a few per day), so flash
// wear is not a concern.

// Load from flash. On a blank or corrupt store: all discs on side A, all tubes
// full (DEFAULT_PILLS_MAX). Returns true if saved data was found.
bool storage_init();

// 0 = side A (DISC_ANGLE_A), 1 = side B (DISC_ANGLE_B). Tube is 1–6.
uint8_t storage_get_disc_side(int tube);
void    storage_set_disc_side(int tube, uint8_t side);   // saves immediately

int  storage_get_count(int tube);
void storage_set_count(int tube, int count);             // saves immediately

#endif // STORAGE_H
