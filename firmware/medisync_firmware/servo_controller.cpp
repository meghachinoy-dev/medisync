#include "servo_controller.h"
#include "storage.h"

static Servo servos[NUM_COMPARTMENTS];
static int   currentAngle[NUM_COMPARTMENTS];
static const int SERVO_PINS[NUM_COMPARTMENTS] = {
  SERVO1_PIN, SERVO2_PIN, SERVO3_PIN,
  SERVO4_PIN, SERVO5_PIN, SERVO6_PIN
};

static int side_angle(uint8_t side) {
  return side ? DISC_ANGLE_B : DISC_ANGLE_A;
}

// Move one servo gradually from its current angle to the target.
static void sweep_to(int idx, int target) {
  int a = currentAngle[idx];
  int step = (target > a) ? DISC_STEP_DEG : -DISC_STEP_DEG;
  while (a != target) {
    a += step;
    if ((step > 0 && a > target) || (step < 0 && a < target)) a = target;
    servos[idx].write(a);
    delay(DISC_STEP_MS);
  }
  currentAngle[idx] = target;
}

// Small move away from the rest angle and back, staying on the safe side
// (toward the middle of the travel), to settle a capsule into the pocket.
static void nudge(int idx, int degrees) {
  if (degrees <= 0) return;
  int rest = currentAngle[idx];
  int toward = (rest <= (DISC_ANGLE_A + DISC_ANGLE_B) / 2) ? rest + degrees : rest - degrees;
  sweep_to(idx, toward);
  delay(80);
  sweep_to(idx, rest);
}

bool servo_is_wired(int tube) {
  if (tube < 1 || tube > NUM_COMPARTMENTS) return false;
  return SERVO_PINS[tube - 1] >= 0;
}

void servo_init() {
  int wired = 0;
  for (int i = 0; i < NUM_COMPARTMENTS; i++) {
    if (SERVO_PINS[i] < 0) continue;   // Not wired on this build
    currentAngle[i] = side_angle(storage_get_disc_side(i + 1));
    // The 4-argument attach sends the saved angle as the very first pulse;
    // attach(pin) would first jump to 90° and use a 1000–2000 µs range that
    // only gives an SG90 about 90° of travel.
    servos[i].attach(SERVO_PINS[i], SERVO_MIN_US, SERVO_MAX_US, currentAngle[i]);
    delay(50);   // Stagger startup to avoid a power spike
    wired++;
  }
  Serial.print(F("[Servo] "));
  Serial.print(wired);
  Serial.println(F(" disc servo(s) attached at their saved side"));
}

bool servo_dispense(int tube) {
  if (!servo_is_wired(tube)) {
    Serial.print(F("[Servo] Tube not wired on this build: "));
    Serial.println(tube);
    return false;
  }

  int idx = tube - 1;
  uint8_t side    = storage_get_disc_side(tube);
  uint8_t newSide = side ? 0 : 1;

  Serial.print(F("[Servo] Tube "));
  Serial.print(tube);
  Serial.print(F(": disc side "));
  Serial.print(side ? 'B' : 'A');
  Serial.print(F(" -> "));
  Serial.println(newSide ? 'B' : 'A');

  sweep_to(idx, side_angle(newSide));
  // Save the new side straight away: if power fails after this point the disc
  // is already there, and a reboot must not move it back (that would drop the
  // capsule that just loaded into the other pocket).
  storage_set_disc_side(tube, newSide);

  delay(DISC_DROP_MS);           // capsule falls through the drop hole
  nudge(idx, DISC_SETTLE_DEG);   // seat the next capsule in the loaded pocket

  Serial.print(F("[Servo] Tube "));
  Serial.print(tube);
  Serial.println(F(" released one capsule"));
  return true;
}

void servo_test_all() {
  Serial.println(F("[Servo] Test: nudging each disc (no capsule released)"));
  for (int i = 0; i < NUM_COMPARTMENTS; i++) {
    if (SERVO_PINS[i] < 0) continue;
    nudge(i, 15);
    delay(150);
  }
  Serial.println(F("[Servo] Test complete"));
}

void servo_hold_all() {
  for (int i = 0; i < NUM_COMPARTMENTS; i++) {
    if (SERVO_PINS[i] < 0) continue;
    servos[i].write(currentAngle[i]);
  }
}
