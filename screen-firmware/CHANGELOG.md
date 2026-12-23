# What changed

Newest first. The present state is described in the [README](README.md).

## 2026-12-03: faster moves, micrometres in Step 5

- Calibration: switches B and C at 240 mm/min (was 120; the 2 mm pull-off stays at 60), along the tube to switch A at 360, then back to the origin at 960.
- Before and after each cut, back to the origin when a job ends, and back into place after switch A ends Step 2: 480 mm/min.
- Unchanged: the arrows (120, or 480 once held, never faster toward the tube), Back to zero (480), the cut itself (60 unless another speed is saved on the Preference page) and the upper limit of Y and Z (960).
- Switch A is taken where the probe report (`[PRB:...]`) says it closed, not where the blade stopped. At 360 mm/min the blade stops about 1 mm past the switch (on the machine: closed at Z 155.64, stopped at 156.70), so the old length put the far end of the arrows just past the switch.
- Step 5's diameters are typed in whole µm, like Step 3, and Step 6 shows the target in µm. The job still works in mm. The range, 1 to 99999 µm, is under the boxes. A target above the diameter now is still refused, and the boxes turn amber as it is typed.
- Every keypad box takes at most as many whole digits as its largest value has, and decimals only where they make sense (`core/Entry.h`): whole µm in Steps 3 and 5, one decimal on the Preference page and in the X-motor test. A value is never shown in exponent form any more (99999999 was shown as "1e+08" and read back as 100000000).
- 73 PC tests. Each speed has its own number in the tests, so they check which speed every move uses. The simulated probe stops past switch A and reports where it closed.

## 2026-12-01: the group's review of the screen

- Calibration shows its three switches as Y, Z1 and Z2 (switches B, C and A, in the order they are found), then "Back to the origin…" until the blade is there. X has nothing to calibrate.
- Manual Control: `Back to zero` takes the blade to the origin of the last calibration, Y out from the tube first, then Z along it. The button turns into `Stop` while the blade goes back.
- X-motor test, rebuilt from Kou's sketch: `Test Duration` (5 to 60 s) and `Spindle Speed` (1 to 240 rev/min) are typed on the keypad, then `Counter-clockwise` or `Clockwise`. That is one move of speed × time / 60 turns, with `Stop` while it turns. `x_forward_clockwise` in the settings says which way is clockwise.
- The warning sign on the menu can be tapped. It opens a page that says why the machine is not calibrated.
- Step 3 is typed in µm, with its range under the box (10 µm to `max_pass_mm`, now 1000 µm). A refused value shows its reason there in red.
- X's `max_rate` is 240 rev/min. On the Preference page and in the X-motor test, a speed over it turns its box amber at once and is neither saved nor used.
- Step 5 with the same diameter now and wanted cuts nothing, and Step 6 asks at once whether the tube is at the target.

## 2026-11-30: Kou's screen design and job flow

Taken from his mock-up (Ceratek-DEMO.html, 320 × 240, scaled to the 480 × 320 screen).

- Power-on: a boot screen, then the machine calibrates by itself: Y to switch B, Z to switch C, along the tube to switch A (this measures the distance from C to A; the arrows and the cut then stop 1 mm short of A), and back to the origin. Then the main menu: Recalibration, New Job, Manual Control, Preference. A warning sign lights on the menu when the machine is not calibrated.
- New Job (`lathe/core/Session.h`), with Abort and "Step n / 6" on every page:
  - Step 1: up / down to the start end of the tube. Step 2: left / right to the far end, which gives the length. Should A be touched all the same, the length ends there, and the machine calibrates again and goes back.
  - Step 3: how much deeper the next cut goes, then the cut (in, along the length while the tube turns, out, back to the start end).
  - Step 4: does the blade touch? No: Step 3 again.
  - Step 5: the diameter now and the one wanted. The difference on the radius is cut, split into cuts of at most `max_pass_mm`.
  - Step 6: at the target? No: Step 5 again. Yes: back to the origin.
  - The arrows: a tap moves 0.1 mm (Y) or 1 mm (Z). Held, they move until let go, faster after 1.5 s but never toward the tube.
- Abort: a feed hold at once and a question. Yes: once the hold is complete, a reset, which keeps the position (`Machine::stop_kept`). While the question is up nothing new is sent.
- Preference: spindle speed (tube, rev/min), gantry speed (feed in a cut, mm/min), English or French, a click on each button (warnings always beep). Kept in flash.
- The motors are released 250 ms after a move again (`idle_ms: 250`). Held at 1 A they got hot.
- The fonts are smooth and made from Roboto with only the letters used (`tools/make_fonts.py`), since LovyanGFX's own fonts have no French letters.
- Gone: the looks of 2026-11-29, Locate (the calibration does B, C and A now), the depth rounds without cutting, the map, and the speed questions for each tube. In the settings, `max_pass_mm` replaces `depth_step_mm`, and `switch_c_on_right` replaces the two map settings.

## 2026-11-29: the first review

- Three looks, so that setting and running could not be mixed up: dark blue while setting, an amber frame with a red STOP while the machine works, red after a stop nobody planned.
- A picture for each step of a job, and a map drawn as the operator sees the machine.
- The job tells the screen its step and numbers through `Ui::view(JobView)`. A PC test checks the steps and numbers of a whole job.
- X up to 200 rev/min, after the speed tests with the driver current set to 1 A (12 V).

## 2026-11-27: the tube turns only during a cut

- The tube (X) turns by itself during the cut and stops with it. The X: ON / OFF switch is gone, so there is nothing to forget before a cut, and the tube never turns on its own between jobs.
- Found on the board before that: X: ON sent one jog of 100000 turns. FluidNC does its motion maths in 32-bit floats, so the tube crawled at about 0.7 rev/min instead of 200, and neither Pause nor a jog cancel stopped it. Only a reset did. Now no move turns the tube more than 1000 turns (`MAX_TURNS_PER_MOVE` in `lathe/core/Plan.h`), and a longer cut is sent as several equal moves.
- A simpler screen, with fewer buttons and names that say what they do.
- The cut uses 180 rev/min by default. With a motor on the desk and no load, 200 ran for 6 minutes without trouble and 240 shook too much.

## 2026-11-26: speeds and warnings

- X up to 200 rev/min. Y and Z up to 960 mm/min (120 motor rev/min on the 8 mm lead).
- A length that ends at switch A is cut 1 mm short (`switch_a_margin_mm`), so that the cut does not touch A again with the tool at depth.
- The buzzer (`beeper_pin: I2SO.7`) sounds only for a stop nobody planned, such as a switch touched during a cut. Planned switch touches and stops the operator makes are shown as messages only.

## 2026-11-24: the guided job follows the group's plan

- Home to the start corner (switches B and C), touch off, then cuts that each go one step further in and travel along the tube (`lathe/core/Plan.h`). Switch A, at the far end, is wired as the probe input (G38.2).
- The planner of the first version, which worked from the diameters alone, is gone.

## 2026-11-21: first run on the board

- Built for the ESP32 (PlatformIO espressif32 6.10.0, Arduino core 2.0.17). Screen, touch, inputs, homing with its two failure alarms, the guided job and the stop switch all worked.
- Fixed after that run: the limit inputs are rearmed at the start and the end of homing, and a switch that is still held pauses homing instead of giving alarm 8.
