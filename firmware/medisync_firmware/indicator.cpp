#include "indicator.h"

static LedMode greenMode = LED_OFF;
static LedMode redMode   = LED_OFF;

static void apply(int pin, LedMode mode, bool blinkPhase) {
  if (pin < 0) return;
  bool on = (mode == LED_ON) || (mode == LED_BLINK && blinkPhase);
  digitalWrite(pin, on ? HIGH : LOW);
}

void led_init() {
  if (LED_GREEN_PIN >= 0) { pinMode(LED_GREEN_PIN, OUTPUT); digitalWrite(LED_GREEN_PIN, LOW); }
  if (LED_RED_PIN   >= 0) { pinMode(LED_RED_PIN,   OUTPUT); digitalWrite(LED_RED_PIN,   LOW); }
}

void led_set_green(LedMode mode) { greenMode = mode; led_tick(); }
void led_set_red(LedMode mode)   { redMode   = mode; led_tick(); }

void led_tick() {
  bool phase = (millis() / 400) % 2;   // 400 ms on / 400 ms off
  apply(LED_GREEN_PIN, greenMode, phase);
  apply(LED_RED_PIN,   redMode,   phase);
}
