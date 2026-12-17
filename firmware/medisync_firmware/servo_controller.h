#ifndef SERVO_CONTROLLER_H
#define SERVO_CONTROLLER_H

#include <Arduino.h>
#include <Servo.h>
#include "config.h"

// ─── Gate disc control (one SG90 + nylon disc per tube) ──────────────────────
// Each disc rests on side A or side B (see "Gate disc" in config.h). Moving it
// to the other side releases exactly one capsule into the tray and drawer.

// Attach every wired servo AT ITS SAVED SIDE, so no disc moves at boot.
// Call storage_init() first.
void servo_init();

// True if this tube's servo is wired on the current build.
bool servo_is_wired(int tube);

// Release one capsule from the tube (1–6): sweep the disc to its other side,
// wait for the capsule to fall, save the new side, then nudge to seat the next
// capsule. Returns false if the tube is out of range or not wired.
bool servo_dispense(int tube);

// Hardware check without dispensing: nudge each disc a few degrees and back.
// The pockets never reach the drop holes, so no capsule is released.
void servo_test_all();

// Re-send every servo its saved rest angle (call after an error or reset).
void servo_hold_all();

#endif // SERVO_CONTROLLER_H
