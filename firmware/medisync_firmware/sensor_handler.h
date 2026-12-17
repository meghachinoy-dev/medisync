#ifndef SENSOR_HANDLER_H
#define SENSOR_HANDLER_H

#include <Arduino.h>
#include "config.h"

// ─── Front-panel IR sensor and per-tube capsule counts ───────────────────────
// Counts are estimates (the unit cannot see inside the tubes): each dispense
// takes one off, a refill from the app sets it back to DEFAULT_PILLS_MAX.
// They are kept in flash via storage.h, so a reboot does not reset them.

// Set up the IR pin. Call storage_init() first.
void sensor_init();

// Raw "is something in front of the IR sensor right now" (one ADC read).
bool sensor_hand_present();

// Debounced pickup detector. Call sensor_pickup_arm() right after a capsule is
// dropped, then sensor_pickup_poll() often. It returns true once a hand is seen
// for IR_DEBOUNCE_READS reads in a row, but only after the sensor has read
// clear at least once since arming — so a sensor that is blocked all the time
// cannot fake a pickup.
void sensor_pickup_arm();
bool sensor_pickup_poll();

// Take one capsule off a tube's count (after a dispense).
void sensor_decrement_count(int tube);

// Refill a tube: count back to DEFAULT_PILLS_MAX.
void sensor_refill(int tube);

// Current estimated capsule count for a tube (1–6).
int sensor_get_count(int tube);

// "OK", "LOW" or "EMPTY" from the count.
const char* sensor_get_status(int tube);

// True if any wired tube is empty (drives the red LED).
bool sensor_any_empty();

#endif // SENSOR_HANDLER_H
