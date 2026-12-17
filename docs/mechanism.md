# MediSync — Capsule Dispensing Mechanism

This describes the capsule dispensing assembly **ED-CDA-01**. The CAD and the
technical description are in [`../cad/`](../cad/). It replaces the earlier
OpenSCAD hopper enclosure in [`../enclosure/`](../enclosure/).

## The unit

| Item | Value |
|---|---|
| Overall size | 220 W × 300 L × ~357 H mm |
| Frame | 4 × aluminium extrusion pillars 40 × 40 R90 (PG40 4040R90-300), 5 mm white polycarbonate panels |
| Tubes | 6 × SS316 seamless, 14 OD × 10 ID, 135 mm long, M12 filling plug on top. All six are identical; each holds one medicine (not tied to a day) |
| Capsule | 7.5 mm Ø × 20.9 mm long |
| Capacity | **7 capsules per tube**: 6 stacked in the tube + 1 in the disc pocket |
| Gate | 1 nylon disc per tube (ED-CDA-07), Ø55 × 21 mm, on an SG90 servo under the rest plate |
| Collection | SS316 tray (ED-CDA-12) → pull-out drawer with handle and stopper |
| Front panel | 16×2 LCD, 2 indicator LEDs (green, red) |

## How one capsule is released

Measured from the STEP file:

```
          tube axis          servo shaft          drop hole
              ●───── 20 mm ─────●───── 20 mm ─────●
         (Z = 52.5)         (Z = 32.5)        (Z = 12.5)   ← rest plate ED-CDA-05R1
```

- The tube and the drop hole sit on **opposite sides** of the servo shaft, both
  20 mm away, so they are **180° apart** around the disc.
- The disc is **21 mm thick**, just more than one 20.9 mm capsule, so a pocket
  holds exactly one capsule standing upright.
- The disc has **two pockets** (Ø9 mm, counterbored Ø11.5 mm at the top), also
  180° apart, each 20 mm from the centre.

So at rest, one pocket is under the tube (holding the next capsule) and the
other is over the drop hole (empty).

```
  Rest on side A (0°)            Swing to side B (180°)          Rest on side B
  ┌────────────────────┐         ┌────────────────────┐         ┌────────────────────┐
  │ tube → [pocket 1]● │  ───▶   │ disc body closes   │  ───▶   │ tube → [pocket 2]● │
  │ drop → [pocket 2]○ │         │ the tube bottom    │         │ drop → [pocket 1]  │ → capsule falls
  └────────────────────┘         └────────────────────┘         └────────────────────┘
```

**One swing, from A to B or from B to A, releases exactly one capsule.**
The loaded pocket carries its capsule to the drop hole. At the same time the
empty pocket arrives under the tube and the next capsule drops into it. While
the disc turns, its solid body covers the tube bottom, so nothing else can fall.

> ⚠️ The disc must **never go out and come back** for one dose. On the way back,
> the pocket that just loaded would reach the drop hole and release a second
> capsule. The firmware alternates sides instead. The technical description's
> step 7 ("the servo returns the disc to its first position") describes a
> one-pocket disc; the CAD disc has two.

## What the firmware does (v3.0.0)

1. At the dose time the buzzer beeps and the LCD shows `Tube N Dispensing`.
2. The tube's servo sweeps the disc to its other side in 2° steps over about
   1.4 s, which is gentle on the capsule and on the 5 V supply.
3. It saves the new side to flash right away, then waits 0.6 s for the capsule
   to fall through the drop hole into the tray and drawer.
4. It nudges the disc 6° and back to seat the next capsule in the pocket. That
   is far from the drop hole: the pockets only start to overlap it within about
   27°.
5. The LCD shows `Tube N: Ready! / Pull the drawer`, and the **green LED blinks**
   for 10 seconds.
6. There is no sensor at the drawer, so the dose is logged as **taken** as soon
   as the capsule drops (with `confirmedByIR` false). If the disc fails to turn,
   the dose is logged as **missed** and the **red LED blinks**.
7. The tube's count goes down by one. At 2 or fewer it shows a low-stock
   warning. At 0 the **red LED stays on**.

Disc sides and capsule counts are kept in flash (`storage.cpp`), so a reboot
never moves a disc and never resets a count.

## Assembly and first power-up

1. Fit each disc on its servo **with the servo at 0° (side A)** and a pocket
   lined up under the tube. If you are unsure where 0° is: flash the firmware
   with the discs off. The servos go to their saved side, which is side A on a
   fresh board. Then fit the discs.
2. Leave the about 0.5 mm gap between the tube bottom and the disc, as in the
   drawing.
3. Test with **dummy capsules** first (see the setup guide's servo test).

## Calibrating the swing

SG90s vary. If a pocket stops short of the drop hole or the tube, change these
in `firmware/medisync_firmware/config.h`:

| Setting | Default | Change it when |
|---|---|---|
| `DISC_ANGLE_B` | 180 | The pocket stops short of the far hole: try 175–185 |
| `SERVO_MIN_US` / `SERVO_MAX_US` | 500 / 2400 | The servo buzzes at the end stops (narrow the range a little) or doesn't reach 180° (widen it) |
| `DISC_STEP_MS` | 15 | Capsules jam: try a slower sweep (20–25) |
| `DISC_DROP_MS` | 600 | Capsules hang in the drop hole: try a longer wait |
| `DISC_SETTLE_DEG` | 6 | The next capsule doesn't seat (raise to 8–10) or wobbles out (set to 0) |

If you take a disc off and refit it on the other side, the saved side no longer
matches. Either refit it on the same side, or reflash with `STORE_MAGIC` bumped
in `storage.cpp`. That resets every disc to side A and every tube to full.

## Refilling

1. Unscrew the knob (M12 filling plug) on the tube, drop capsules in one at a
   time (up to 7), and screw the knob back on.
2. In the web app, open **Hardware Monitor** and press **Refilled (7)** on that
   tube's card. The app writes `hardware_commands/refill`, and the dispenser
   resets its count to 7 and reports back.

## Limits

- Capsule counts are estimates. The unit can't see into the tubes, so the count
  is right only if every refill is recorded in the app.
- Nothing checks that the capsule was collected or swallowed: "taken" means
  the capsule dropped into the drawer. (The firmware can wait for an IR sensor
  at the drawer if one is added later: set `IR_ENABLED 1` in `config.h`.)
- This is a demonstration prototype. Use empty or dummy capsules, as the
  technical description says.
