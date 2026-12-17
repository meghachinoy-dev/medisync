#ifndef LCD_DISPLAY_H
#define LCD_DISPLAY_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"

// ─── Prepare the shared I2C bus (call once, before any I2C device init) ──────
// Sets a clock-stretch timeout so a stuck device can't hang the sketch.
void i2c_bus_begin();

// ─── Scan and print all responding I2C addresses (diagnostic) ────────────────
void i2c_scan();

// ─── Initialise 16x2 I2C LCD (probes first; skips safely if absent) ──────────
void lcd_init();

// Screens name the tube (1-6). Tubes are not tied to days; each holds one medicine.

// ─── Dose due, disc about to turn ─────────────────────────────────────────────
// Line 1: "Tube 3 Dispensing"
// Line 2: "<name> <time>"
void lcd_show_medicine_due(int tube, const char* name, const char* time);

// ─── Capsule is in the drawer, waiting for the user ───────────────────────────
// Line 1: "Tube 3: Ready!"
// Line 2: "Pull the drawer"
void lcd_show_ready(int tube);

// ─── Capsule collected (IR saw the user at the drawer) ───────────────────────
// Line 1: "Tube 3 Collected"
// Line 2: "Thank you :)"
void lcd_show_taken(int tube);

// ─── Capsule not collected in time ────────────────────────────────────────────
// Line 1: "Tube 3: Missed"
// Line 2: "<name>"
void lcd_show_missed(int tube, const char* name);

// ─── Idle clock screen ────────────────────────────────────────────────────────
// Line 1: "  MediSync IoT  "
// Line 2: "HH:MM  DD/MM/YY"
void lcd_show_idle(const char* timeStr, const char* dateStr);

// ─── Low stock warning ────────────────────────────────────────────────────────
// Line 1: "LOW STOCK!"
// Line 2: "Tube <N>: <X> left"
void lcd_show_low_stock(int compartment, int remaining);

// ─── WiFi connecting status ───────────────────────────────────────────────────
void lcd_show_wifi_connecting();

// ─── WiFi connected ───────────────────────────────────────────────────────────
void lcd_show_wifi_connected(const char* ssid);

// ─── Firebase syncing ─────────────────────────────────────────────────────────
void lcd_show_syncing();

// ─── Generic two-line message ─────────────────────────────────────────────────
void lcd_show_message(const char* line1, const char* line2);

// ─── Clear the display ────────────────────────────────────────────────────────
void lcd_clear();

#endif // LCD_DISPLAY_H
