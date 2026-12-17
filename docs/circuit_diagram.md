# MediSync — Circuit Diagram & Wiring Table

Wiring for the capsule dispensing assembly (ED-CDA-01): NodeMCU on a solderless
breadboard stuck to the bottom plate, with jumper wires routed inside the panels.

> **Not used in this build:** no DS3231 RTC (the NodeMCU gets the time over
> WiFi from an NTP server) and no IR sensor (A0 is left unconnected).

## NodeMCU ESP8266 Pin Reference

| NodeMCU Label | GPIO | Notes |
|---|---|---|
| D0 | GPIO16 | No PWM; avoid for servos |
| D1 | GPIO5 | I2C SCL (default) |
| D2 | GPIO4 | I2C SDA (default) |
| D3 | GPIO0 | Boot mode pin — use with care |
| D4 | GPIO2 | Onboard LED — boot mode pin |
| RX | GPIO3 | UART receive — used for the green LED (Serial runs TX-only) |
| SD3 | GPIO10 | Free only in DIO flash mode — used for the red LED |
| D5 | GPIO14 | SPI CLK — free for general use |
| D6 | GPIO12 | SPI MISO — free for general use |
| D7 | GPIO13 | SPI MOSI — free for general use |
| D8 | GPIO15 | Pull-down required on boot |
| A0 | ADC0 | Single 10-bit analog input (0–3.3V) — not used in this build |
| 3V3 | — | 3.3V regulated output |
| 5V (VIN) | — | 5V USB power input |
| GND | — | Common ground |

---

## Complete Wiring Table

### 16×2 I2C LCD Display (PCF8574 backpack)

| LCD Pin | → | NodeMCU Pin | Notes |
|---|---|---|---|
| VCC | → | 3V3 | Power the PCF8574 backpack from 3.3V — see note |
| GND | → | GND | Common ground |
| SDA | → | D2 (GPIO4) | I2C data |
| SCL | → | D1 (GPIO5) | I2C clock |

> **Power the LCD backpack from 3V3, not 5V.** The PCF8574's I2C pull-ups tie to
> its own VCC. At 5V they pull SDA/SCL toward 5V, which is out of spec for the
> ESP8266's 3.3V-rated GPIOs (they are **not** 5V-tolerant). Running the bus at
> 3.3V keeps it safe.

> **Contrast:** at 3.3V a 16×2 HD44780 can look dim. Turn the blue contrast pot on
> the back of the backpack until the characters are crisp. If you specifically need
> full 5V brightness, power VCC from 5V **and** add a bidirectional I2C level
> shifter on SDA/SCL — do not connect a 5V-powered backpack straight to the ESP8266.

> Default I2C address: 0x27. If display doesn't initialize, try 0x3F.  
> I2C address can be found with an I2C scanner sketch.

---

### SG90 Servo Motors (×6, one per tube / gate disc)

All six servos connect directly to NodeMCU GPIO. Only the **signal** line differs
per servo — every servo's VCC (red) goes to the external 5V rail and GND (brown)
to common ground.

| Servo | Signal → NodeMCU Pin | GPIO | Notes |
|---|---|---|---|
| Servo 1 (Tube 1) | D5 | GPIO14 | Clean GPIO |
| Servo 2 (Tube 2) | D6 | GPIO12 | Clean GPIO |
| Servo 3 (Tube 3) | D7 | GPIO13 | Clean GPIO |
| Servo 4 (Tube 4) | D3 | GPIO0 | Boot pin — HIGH at boot (internal pull-up); disconnect signal while flashing |
| Servo 5 (Tube 5) | D4 | GPIO2 | Boot pin — HIGH at boot (internal pull-up, onboard LED); disconnect signal while flashing |
| Servo 6 (Tube 6) | D8 | GPIO15 | Boot pin — LOW at boot; **requires 10kΩ pull-down to GND**; disconnect signal while flashing |

> **Range**: the firmware drives each SG90 with 500–2400 µs pulses for a full
> 0–180° swing. Each disc rests at 0° or 180° and one swing drops one capsule
> (see [mechanism.md](mechanism.md)).

> **Power**: Servo motors draw 250–700 mA each under load. Do NOT power any of
> them from NodeMCU's 3.3V pin. Use an external 5V 3A supply and tie its GND to
> the NodeMCU GND (common ground).

> **Boot pins (tubes 4–6)**: D3/D4 must be HIGH and D8 must be LOW at power-up.
> An SG90 signal input is high-impedance so it won't fight the strapping, but
> **disconnect the tube-4/5/6 signal wires whenever you flash firmware** — the
> auto-reset/flash sequence toggles these pins. The D8 pull-down must stay in place.

---

### Active Buzzer

Driven from **D0 (GPIO16)** — D8 is now servo 6. GPIO16 has no PWM, which is fine
for a self-oscillating active buzzer that only needs HIGH/LOW.

| Buzzer Pin | → | NodeMCU Pin | Notes |
|---|---|---|---|
| + (positive) | → | 5V (through buzzer, low-side switched) | |
| - (negative) | → | Collector of NPN transistor | |

> Low-side switch with a BC547 (or 2N2222) NPN transistor:
> - Base → D0 (GPIO16) via 1kΩ resistor
> - Collector → Buzzer (−)
> - Buzzer (+) → 5V
> - Emitter → GND

---

### Indicator LEDs (×2, front panel next to the LCD)

| LED | NodeMCU Pin | GPIO | Meaning |
|---|---|---|---|
| Green | RX | GPIO3 | Blinks after a capsule drops |
| Red | SD3 | GPIO10 | On = a tube is empty or WiFi is down |

Wire each one: **GPIO → 1 kΩ → LED anode (long leg), LED cathode → GND.**

> **RX as an output**: the firmware starts Serial in TX-only mode, so the Serial
> Monitor still shows all debug output. USB flashing still works, and the green
> LED flickers while it does.

> **SD3 / GPIO10** is only free when the board runs in **DIO** flash mode. In
> Arduino IDE: *Tools → Flash Mode → DIO*, which is the default for "NodeMCU 1.0
> (ESP-12E Module)". In QIO mode, using GPIO10 crashes the board. To leave an
> LED out, set its pin to `-1` in `config.h`.

---

## Power Supply Diagram

```
USB 5V ──┬── NodeMCU VIN (powers NodeMCU)
         │
         └── External 5V 3A supply ──── Servo VCC rail (all 6 servos)

NodeMCU 3V3 ──── LCD VCC (PCF8574 backpack)

NodeMCU RX (GPIO3)   ── 1kΩ ── green LED ── GND
NodeMCU SD3 (GPIO10) ── 1kΩ ── red LED   ── GND

Common GND: NodeMCU GND + External supply GND + All component GNDs
```

---

## I2C Address Summary

The LCD is the only I2C device.

| Component | I2C Address |
|---|---|
| LCD (PCF8574) | 0x27 (or 0x3F) |

Use this I2C scanner to verify addresses on your hardware:
```cpp
#include <Wire.h>
void setup() {
  Wire.begin(); Serial.begin(115200);
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0)
      Serial.println(addr, HEX);
  }
}
void loop() {}
```
