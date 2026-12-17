#ifndef CONFIG_H
#define CONFIG_H

// ─── WiFi credentials (fill before flashing, keep this file out of git) ───
#define WIFI_SSID     "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// ─── Firebase ───────────────────────────────────────────────────────────────
#define FIREBASE_HOST "your-project-default-rtdb.firebaseio.com"
// Legacy database secret — authenticates the device as admin, which bypasses the
// per-user security rules so it can write into its owner's /users/{uid}/ subtree.
#define FIREBASE_AUTH "YOUR_LEGACY_DATABASE_SECRET"
#define DEVICE_ID     "MEDISYNC-001"
#define FIRMWARE_VER  "3.0.0-disc"

// ─── Device owner ─────────────────────────────────────────────────────────────
// All app data now lives under /users/{uid}/… (one subtree per registered user).
// Set this to the Firebase Auth UID of the account that owns THIS dispenser, then
// re-flash. Find the UID in Firebase Console → Authentication → Users (copy the
// "User UID" of the account you signed up with in the web app).
#define FIREBASE_OWNER_UID "PASTE_YOUR_FIREBASE_UID"

// Base path for every read/write this device performs.
#define USER_BASE "/users/" FIREBASE_OWNER_UID

// ─── Tubes (capsule dispensing assembly ED-CDA-01) ──────────────────────────
// Six identical SS316 tubes (10 mm bore). Tubes are not tied to days: each holds
// one medicine (up to 6). Each sits over its own nylon gate disc (ED-CDA-07) and SG90.
// The code keeps the name "compartment" for a tube so the Firebase schema
// (/compartments/<n>, compartmentNumber) does not change.
#define NUM_COMPARTMENTS      6   // Logical count — array sizes, Firebase schema
#define ACTIVE_COMPARTMENTS   6   // All 6 servos physically wired

// ─── Servo pins (one per tube) ──────────────────────────────────────────────
// NodeMCU GPIO map: D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15
// D1/D2 carry the I2C bus (LCD + RTC) and must stay clear of servos.
// Tubes 1–3 sit on the three "clean" GPIOs (D5/D6/D7).
// Tubes 4–6 sit on the boot-strapping pins (D3/D4/D8) — usable for servos, but:
//   • D3 (GPIO0) and D4 (GPIO2) must be HIGH at boot; both have internal
//     pull-ups and an SG90 signal line is high-impedance, so they boot fine.
//   • D8 (GPIO15) must be LOW at boot — keep its 10kΩ pull-down to GND.
//   • Disconnect the tube-4/5/6 servo signal wires while flashing firmware.
// Any tube set to -1 is treated as unwired and skipped by servo_init().
#define SERVO1_PIN  14  // D5 — Tube 1
#define SERVO2_PIN  12  // D6 — Tube 2
#define SERVO3_PIN  13  // D7 — Tube 3
#define SERVO4_PIN  0   // D3 — Tube 4 (boot pin, HIGH at boot)
#define SERVO5_PIN  2   // D4 — Tube 5 (boot pin, HIGH at boot; onboard LED)
#define SERVO6_PIN  15  // D8 — Tube 6 (boot pin, LOW at boot; 10kΩ pull-down)

// ─── IR sensor (front panel, ED-CDA-24 sensor plate) ──────────────────────────
// One IR obstacle module on the front panel watches the drawer/handle area.
// After a capsule is dropped, the unit waits for a hand at the drawer and logs
// the dose as collected. It works for all six tubes, because every tube drops
// into the same tray and drawer. The module is an LM393 comparator with a
// digital output read on A0, so the reading sits near 0 (object) or near 1023.
#define IR_ANALOG_PIN          A0

// ─── Indicator LEDs (front panel, next to the LCD) ───────────────────────────
// Each LED: GPIO → 1 kΩ → LED anode, LED cathode → GND (active HIGH).
//   GREEN on RX (GPIO3): blinks while a capsule is waiting in the drawer.
//     Using RX means Serial runs TX-only (debug output still works; the serial
//     monitor just can't send to the board). Flashing over USB still works.
//   RED on SD3 (GPIO10): on = a tube is empty or WiFi is down,
//     blinking = the last dose was not collected in time.
//     GPIO10 is free only in DIO flash mode — Arduino IDE: Tools → Flash Mode →
//     "DIO" (the default for "NodeMCU 1.0"). In QIO mode it crashes the board.
// Set a pin to -1 to leave that LED out.
#define LED_GREEN_PIN   3    // RX
#define LED_RED_PIN     10   // SD3

// ─── Buzzer ─────────────────────────────────────────────────────────────────
// Active (self-oscillating) buzzer, low-side switched through a BC547:
//   D0 → 1kΩ → base, collector → buzzer(−), buzzer(+) → 5V, emitter → GND
// GPIO16 has no PWM, which is fine — an active buzzer only needs HIGH/LOW.
#define BUZZER_PIN  16  // D0

// ─── LCD (I2C) ───────────────────────────────────────────────────────────────
// SDA = D2 (GPIO4), SCL = D1 (GPIO5), shared with the DS3231.
// Power the PCF8574 backpack from 3V3, not 5V: its I2C pull-ups tie to its own
// VCC, and at 5V they drive the ESP8266's 3.3V-rated pins out of spec.
#define LCD_I2C_ADDR    0x27
#define LCD_COLS        16
#define LCD_ROWS        2

// ─── RTC (DS3231, I2C shared with LCD) ───────────────────────────────────────
// DS3231 default I2C address: 0x68

// ─── Gate disc (ED-CDA-07) ────────────────────────────────────────────────────
// From the CAD: the servo shaft sits 20 mm from the tube axis and 20 mm from the
// drop hole in the rest plate (ED-CDA-05R1), on opposite sides, so tube and drop
// hole are 180° apart around the shaft. The disc is 21 mm thick (one 20.9 mm
// capsule) and has TWO pockets, also 180° apart. At rest one pocket is under the
// tube (holding the next capsule) and the other is over the drop hole (empty).
//
// So ONE move from side A to side B (or B to A) releases exactly one capsule:
// the loaded pocket swings over the drop hole while the empty one swings under
// the tube and loads. The disc never "goes out and comes back" — a return trip
// would drop a second capsule. The side each disc is on is saved in flash, so a
// reboot never moves a disc.
//
// Assemble every disc with the servo at DISC_ANGLE_A and a pocket under the tube.
#define DISC_ANGLE_A        0      // degrees — rest side A
#define DISC_ANGLE_B        180    // degrees — rest side B (tune if the pocket
                                   // stops short of the drop hole)
#define SERVO_MIN_US        500    // SG90 pulse at 0°  (library default 1000 µs
#define SERVO_MAX_US        2400   // SG90 pulse at 180°  gives only ~90° travel)
#define DISC_STEP_DEG       2      // sweep in small steps: gentle on the capsule
#define DISC_STEP_MS        15     //   and on the 5 V rail (180° ≈ 1.4 s)
#define DISC_DROP_MS        600    // wait at the drop hole for the capsule to fall
#define DISC_SETTLE_DEG     6      // small nudge after loading to seat the next
                                   //   capsule (0 = off). Stays far from the drop
                                   //   hole: pockets only overlap it within ~27°.

// ─── Timing intervals (milliseconds) ─────────────────────────────────────────
#define STATUS_UPLOAD_INTERVAL_MS   60000   // Upload hardware status every 60s
#define SCHEDULE_POLL_INTERVAL_MS   30000   // Check for schedule updates every 30s
#define PILL_COUNT_INTERVAL_MS      600000  // Write compartment counts every 10min
#define DOSE_CHECK_INTERVAL_MS      1000    // Check scheduled doses every second
#define DOSE_MATCH_WINDOW_S         30      // Trigger if within ±30s of scheduled time

// ─── Buzzer patterns ─────────────────────────────────────────────────────────
#define BUZZ_SHORT_MS   150
#define BUZZ_GAP_MS     100
#define BUZZ_BEEPS      3         // Default: 3 short beeps per dose alert

// ─── Capsule count (per tube) ────────────────────────────────────────────────
// Tube bore length 135 mm / 20.9 mm capsule = 6 capsules in the tube, plus one
// in the disc pocket = 7 per tube. Counts are saved in flash and only reset
// when the app sends a refill command for that tube.
#define DEFAULT_PILLS_MAX   7     // Capsules per tube when full
#define LOW_STOCK_THRESHOLD 2     // Mirrors the app's low-stock rule

// ─── IR sensor and pickup ────────────────────────────────────────────────────
#define IR_HAND_THRESHOLD   512        // ADC reading below this = hand/object seen
#define IR_DEBOUNCE_READS   3          // consecutive "seen" reads to count it
#define IR_SAMPLE_MS        50         // how often the IR is read while waiting
#define PICKUP_TIMEOUT_MS   900000UL   // 15 min to collect before "missed"
#define PICKUP_REMIND_MS    60000UL    // re-beep every minute while waiting
#define IR_ENABLED          0          // 0 = no IR sensor fitted (A0 unconnected): a dose counts
                                       //     as taken as soon as the capsule drops. 1 = wait for IR.
#define DROP_SHOW_MS        10000UL    // without IR: green LED blinks this long after a drop

#endif // CONFIG_H
