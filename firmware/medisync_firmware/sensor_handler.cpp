#include "sensor_handler.h"
#include "storage.h"
#include "servo_controller.h"

static bool    pickupSawClear = false;
static uint8_t pickupHits     = 0;

void sensor_init() {
  pinMode(IR_ANALOG_PIN, INPUT);
  Serial.print(F("[Sensor] Front IR on A0; capsules per tube:"));
  for (int t = 1; t <= NUM_COMPARTMENTS; t++) {
    Serial.print(' ');
    Serial.print(sensor_get_count(t));
  }
  Serial.println();
}

bool sensor_hand_present() {
  return analogRead(IR_ANALOG_PIN) < IR_HAND_THRESHOLD;
}

void sensor_pickup_arm() {
  pickupSawClear = false;
  pickupHits     = 0;
}

bool sensor_pickup_poll() {
  int reading = analogRead(IR_ANALOG_PIN);
  bool seen = reading < IR_HAND_THRESHOLD;

  if (!seen) {
    pickupSawClear = true;
    pickupHits = 0;
    return false;
  }
  if (!pickupSawClear) return false;   // blocked since arming — ignore

  if (++pickupHits >= IR_DEBOUNCE_READS) {
    Serial.print(F("[Sensor] Pickup seen at the drawer (IR "));
    Serial.print(reading);
    Serial.println(')');
    return true;
  }
  return false;
}

void sensor_decrement_count(int tube) {
  int c = storage_get_count(tube);
  if (c > 0) storage_set_count(tube, c - 1);
  Serial.print(F("[Sensor] Tube "));
  Serial.print(tube);
  Serial.print(F(" capsules left: "));
  Serial.println(storage_get_count(tube));
}

void sensor_refill(int tube) {
  storage_set_count(tube, DEFAULT_PILLS_MAX);
  Serial.print(F("[Sensor] Tube "));
  Serial.print(tube);
  Serial.println(F(" refilled"));
}

int sensor_get_count(int tube) {
  return storage_get_count(tube);
}

const char* sensor_get_status(int tube) {
  int count = sensor_get_count(tube);
  if (count == 0)                    return "EMPTY";
  if (count <= LOW_STOCK_THRESHOLD)  return "LOW";
  return "OK";
}

bool sensor_any_empty() {
  for (int t = 1; t <= NUM_COMPARTMENTS; t++) {
    if (servo_is_wired(t) && sensor_get_count(t) == 0) return true;
  }
  return false;
}
