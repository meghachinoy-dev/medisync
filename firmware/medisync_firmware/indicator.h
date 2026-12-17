#ifndef INDICATOR_H
#define INDICATOR_H

#include <Arduino.h>
#include "config.h"

// ─── Two front-panel indicator LEDs (pins in config.h) ───────────────────────
enum LedMode { LED_OFF, LED_ON, LED_BLINK };

void led_init();
void led_set_green(LedMode mode);
void led_set_red(LedMode mode);
void led_tick();   // call every loop pass; drives the blinking

#endif // INDICATOR_H
