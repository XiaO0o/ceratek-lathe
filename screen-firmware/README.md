# Ceratek lathe touchscreen firmware

**2026-11-24: the guided job follows the group's plan** (lathe/core/Plan.h): home to the start corner
(switches B and C), touch off, then passes that each go one fixed step further in, travel along the
tube until switch A (wired as the probe input, G38.2), and return to the start corner; after each
pass the operator answers whether the tube is right. The old diameter-based planner (passes.py port,
vectors.txt) is gone. The turning tube axis is added later.

**2026-11-26:**
- Speeds: X (the tube) up to 200 rev/min, and the cut uses 200 by default. Y and Z go up to
  960 mm/min (120 motor rev/min on the 8 mm lead). The moves themselves keep their slower speeds.
- Each new tube starts by asking for the step per round toward the tube (0.01 to 10 mm). The
  step used last is shown first and kept in flash.
- A length that ends at switch A is cut 1 mm short (`switch_a_margin_mm`), so the cut does not
  touch A again with the tool at depth.
- Warnings: the buzzer (`beeper_pin: I2SO.7`) sounds only for a stop nobody planned, shown in red
  as `WARNING:` on the screen. That means a switch touched during the depth steps, the cut, the
  way back or a manual move, or a failed homing.
  - Planned switch touches are messages only: homing at B and C, Locate and the length
    measurement at A.
  - Stops the operator makes are messages only: Main, or Stop during homing.
  - The buttons no longer click.

**2026-11-27:**
- The tube (X) turns by itself during the cut and stops with it. The X: ON / OFF switch is gone,
  so there is nothing to forget before a cut, and the tube never turns on its own between jobs.
  It does not turn during the depth rounds either (decided for now; to look at again on the
  machine). Test X motor (home page) still turns the motor alone.
- Found on the board before that: X: ON sent one jog of 100000 turns. FluidNC does its motion
  maths in 32-bit floats, so the tube crawled at about 0.7 rev/min instead of 200, and neither
  Pause, X: OFF nor a jog cancel stopped it; only a reset did. Now no move turns the tube more
  than 1000 turns (`MAX_TURNS_PER_MOVE` in `lathe/core/Plan.h`): a longer cut is sent as
  several equal moves, and the X test's Run stops after 1000 turns.
- A simpler screen. The home page has Locate, Start new tube, Speeds and Manual; Calibrate and
  Test X motor are on the Manual page. Reset and the status bar's End are gone: Main does what
  End did, and Locate (and Home) reset the controller first after a stop. Each step's buttons
  say what they do: Deeper / Depth OK, Measure again / Stop here, Change / Start cut. The unused
  touch-move page is removed.
- X goes up to 180 rev/min, and the cut uses 180 by default. On the desk (stand-in motor, no
  load) 200 ran for 6 minutes without trouble, and 240 shook too much.

**2026-11-29 (Kou's review):**
- Three looks, so that setting and running cannot be mixed up:
  - Dark blue while setting: the home page, the keypad, Yes / No, Ready to cut.
  - An amber frame and bar with a red STOP while the machine works: Locate, and a job's homing, depth rounds, length, cut
    and way back. The bar says what it is doing (`CUTTING  tube 180 rev/min`). STOP ends Locate or the
    job at once with a reset, as Main does, also between two moves.
  - Red after a stop nobody planned, once the machine has stopped: the warning, Home page and Locate.
- A picture for each step of a job:
  - The depth round: the tool coming up to the tube, the depth, `Deeper +1 mm` / Settings / Depth OK.
  - The length: the length so far, and the tool moving toward A.
  - Ready to cut: where on the tube, and length, depth, time, tube speed, feed and turns.
  - The cut: the tube turning, the part already cut, the progress and time left, and a big Pause / Resume.
  - After a tube: Tube finished, with Home page and Next tube.
- The map is drawn as the operator sees the machine: the tube across (switch C left, A right), the
  tool below it, switch B at the bottom. `map_c_on_left` and `map_tube_on_top` in the config turn
  it round.
- The map and the live pictures are drawn off screen in 4-bit sprites with 16 colours of their
  own: exact colours (an 8-bit sprite turns the dark blues black) and half the memory.
- The job tells the screen its step and numbers through `Ui::view(JobView)` (`lathe/core/Session.h`);
  a host test checks the steps and numbers of a whole job and of Locate.
- X goes up to 200 rev/min. This was chosen after the speed tests with the driver current set to 1 A (12 V).
  The cut still uses 180 by default. The motors stay powered when idle (`idle_ms: 255`).


**2026-11-30: Kou's interface and flow** (the mock-up Ceratek-DEMO.html, 320 x 240, scaled to
the 480 x 320 screen; the details from the group's discussion):
- Power-on: a boot screen, then the machine calibrates by itself, shown as X / Y / Z ticks: Y to
  switch B, Z to switch C, along the tube to switch A (the C-to-A distance; the arrows and the
  cut then stop 1 mm short of A), and back to the origin. Then the main menu: Recalibration, New
  Job, Manual Control, Preference. A warning sign lights on the menu when the machine is not
  calibrated.
- New Job (`lathe/core/Session.h`), with Abort and "Step n / 6" on every page:
  - Step 1: up / down to the start end of the tube. Step 2: left / right to the far end: the length.
    The arrows stop 1 mm short of A; should A be touched all the same, the length ends there and
    the machine calibrates again and goes back.
  - Step 3: how much deeper the next cut goes, then the cut (in, along the length while the
    tube turns, out, back to the start end).
  - Step 4: does the blade touch? No: Step 3 again.
  - Step 5: the diameter now and the one wanted. The difference on the radius is cut, split into
    cuts of at most `max_pass_mm`. The same diameter twice: no cut, Step 6 at once.
  - Step 6: at the target? No: Step 5 again. Yes: back to the origin.
  - The arrows: a tap moves 0.1 mm (Y) or 1 mm (Z); held, they move until let go, faster after
    1.5 s but never toward the tube.
- Abort: a feed hold at once and a question. Yes: once the hold is complete, a reset, which keeps
  the position (`Machine::stop_kept`). While the question is up nothing new is sent.
- Preference: spindle speed (tube rev/min), gantry speed (cutting feed mm/min), English or
  French, a click on each button (warnings always beep). Kept in flash.
- The motors are released 250 ms after a move again (`idle_ms: 250`): held at 1 A they got hot.
- X's `max_rate` is 300 rev/min for now, raised for more tests at 300; in the first try on
  2026-11-30 the motor did not turn at 300, still to be checked. Cuts turn the tube at the
  spindle speed of the Preference page (180 by default).
- The fonts are smooth (VLW) and made from Roboto with only the letters used (`tools/make_fonts.py`,
  `fonts/NOTICE`), since LovyanGFX's own fonts have no French letters.
- Gone: the dark blue / amber / red looks of 2026-11-29, Locate (the calibration now does B, C
  and A), the depth rounds without cutting, the map, the per-tube speed questions, Ready to cut and Tube finished. Config: `max_pass_mm`
  replaces `depth_step_mm`; `switch_c_on_right` replaces the two map settings (switch C is at the
  right end of the tube as the operator sees it, as on the machine).

**2026-12-01 (the group's review of the screen):**
- Calibration shows its three switches as Y, Z1 and Z2 (switches B, C and A, in the order they
  are found), then "Back to the origin…" until the blade is there. X has nothing to calibrate.
- Manual Control: `Back to zero` takes the blade to the origin of the last calibration, Y out
  from the tube first, then Z along it, fast. Its button turns into `Stop` while the blade goes
  back. The machine keeps that zero until a stop loses the position; then it calibrates first.
- X-motor test, rebuilt from Kou's sketch: `Test Duration` (5-60 s) and `Spindle Speed`
  (1-240 rev/min) typed on the keypad, then `Counter-clockwise` or `Clockwise`. That is one jog
  of speed x time / 60 turns (at most 240), with `Stop` while it turns, and `Back`.
  `x_forward_clockwise` in the config says which way is clockwise (now: forward, +X). The old
  speed choices, +1 turn and Run (`Machine::spin`, 1000 turns) are gone.
- The warning sign on the menu can be tapped. It opens a page that says why the machine is not
  calibrated: the stop that lost the position, the stop switch, `allow_motion`, or no
  calibration since power-on.
- Step 3 is typed in µm, with its range under the box (10 µm to `max_pass_mm`, now
  1000 µm); a refused value shows its reason there instead, in red. The job still works in mm.
  The fonts now have µ.
- X's `max_rate` is 240 rev/min, the spindle's upper limit. On the Preference page and the X test,
  a speed over it turns its box amber at once, with a warning above the keypad, and it is
  neither saved nor used. Both pages show each box's range. Note: on 2026-11-27, 240 shook on the
  desk (stand-in motor, no load).
- Step 5 with the same diameter now and wanted: nothing is cut, and Step 6 asks at once whether
  the tube is at the target. Yes ends the job as in Step 6 (the blade goes back to the origin,
  then the main menu); no is Step 5 again. Only a target larger than the diameter now is refused.
- PC tests: 67 (the Y / Z1 / Z2 steps, Back to zero and its Stop, the X test's jog, its range and
  the start-up alarm, the same diameter twice in Step 5).

**2026-12-03 (faster moves, the user's values, mm/min):**
- Calibration: switches B and C at 240 (homing `seek_mm_per_min`, was 120; the 2 mm pull-off
  stays at 60), along the tube to switch A at 360 (`switch_a_feed_mm_per_min`), then back to the
  origin at 960 (`calibration_return_feed_mm_per_min`).
- Before and after each cut (out from the tube, to the start end, back), back to the origin when
  the job ends, and back into place after switch A ends Step 2: 480 (`travel_feed_mm_per_min`).
- Unchanged: the arrows (`jog_feed_mm_per_min` 120, 480 once held, never faster toward the tube),
  Back to zero (480), the cut itself (the gantry speed, 60 unless saved on the Preference page)
  and Y's and Z's upper limit (960).
- Switch A is now taken where the probe report (`[PRB:...]`) says it closed, not where the blade
  stopped. At 360 mm/min the blade stops about 1 mm past the switch (on the machine: closed at
  Z 155.64, stopped at 156.70), so the old length put the arrows' far end (1 mm short of A) just
  past the switch.
- Step 5's diameters are typed in whole µm, like Step 3 (the job still works in mm). Step 6
  shows the target in µm too. The range, 1–99999 µm, is under the boxes; the job refuses a
  diameter above 99.999 mm (`Refusal::DiameterTooLarge`). A target above the diameter now is
  still refused (`TargetNotSmaller`, the boxes turn amber as it is typed).
- Every keypad box takes at most as many whole digits as its largest value has, and decimals only
  where they make sense (`core/Entry.h`): Step 3 and Step 5 whole µm (now 4 and 5 digits), the
  Preference page and the X test one decimal (spindle 3 digits, gantry 3, test time 2). A key
  beyond that is ignored, so nothing can run out of its box. A value is never shown in exponent
  form any more (99999999 was shown as "1e+08", and read back as 100000000).
- PC tests: 73; each speed now has its own number in the tests, so they check which speed every
  move uses; the simulator's probe stops past switch A and reports where it closed; the keypad
  limits, the µm reading and the largest diameter are tested.

FluidNC v4.1.1 plus one added module, `lathe_screen`, that drives the MKS TS35-R on the MKS
DLC32 and runs the operator's guided sequence on the controller, so the lathe can be used
without a computer. FluidNC's motion, homing, limit and stop code is unchanged except for the two
small changes in `Homing.cpp` and `Protocol.cpp` listed below (both under `#ifdef CERATEK_LATHE_SCREEN`).

Step-by-step instructions (Chinese, Windows 10): [GUIDE-zh-Windows.md](GUIDE-zh-Windows.md). Design: the team's design doc.

## Layout

```
lathe.bat + lathe.ps1          Windows: lathe setup / build / flash / config / monitor / restore / test
lathe.sh                      the same commands on macOS / Linux (./lathe.sh ...)
config/config_screen.yaml     the team's config.yaml + the lathe_screen: block (allow_motion: true since the S1-S3 screen tests)
config/config_stock.yaml      the team's config.yaml as of commit 2adacb1, for going back
fluidnc/                      copied over a FluidNC v4.1.1 checkout by lathe.sh
  platformio_override.ini     envs ceratek (no Wi-Fi), ceratek_wifi (8 MB layout), stock_wifi
  FluidNC/lathe/core/         port of lathe/grbl.py, link.py, passes.py, machine.py, session.py
                              (standard C++ only; also built by the PC tests)
  FluidNC/lathe/LatheScreen.* the FluidNC module: config block, command channel, status channel
  FluidNC/lathe/Display.*     LovyanGFX set-up for ST7796 + ADS7843E, calibration in NVS
  FluidNC/lathe/TouchUi.*     screens (home, manual, guided job), keypad, jog pad, and the job task
  FluidNC/src/Machine/Homing.cpp  FluidNC's file with two changes, both under #ifdef CERATEK_LATHE_SCREEN:
                              rearm all limit pins when homing starts/ends/fails (stuck Pn:YZ),
                              and wait up to 30 s for a switch still pressed after pull-off
                              instead of alarm 8 at once
  FluidNC/src/Protocol.cpp    FluidNC's file, one change under #ifdef CERATEK_LATHE_SCREEN: a stop switch
                              pressed during homing leaves Homing before the motors are released, so
                              they no longer stay powered in the alarm state (heating, 2026-11-22)
host-tests/                   PC tests (g++ or clang++): ports of tests/test_*.py and tests of the group's plan
```

## How it fits into FluidNC

`LatheScreen` is a `Channel` and a `ConfigurableModule`, like FluidNC's own `OLED` module. To
FluidNC it is one more command channel, like USB: lines pushed into it are run by FluidNC's
normal code, which answers with the same `ok`, `error:n`, `ALARM:n` and status lines it sends
over USB. The C++ port of the Python software therefore talks to it through a byte port, the
way `lathe/link.py` talks to the serial port, and the rules bench-tested in T7 and T8 carry over
unchanged. The command channel has automatic reports off, as USB does; a second, listen-only
channel (`StatusTap`, built like `Status_outputs`) feeds the status bar.

Tasks: the guided sequence runs on its own task (`lathejob`) and blocks while it waits, like the
Python; the display and touch run on `lathescr`. Both are on core 0 at priority 1, next to
FluidNC's polling task; core 1 (FluidNC's motion loop, priority 2) is left alone.

## Status

- Core logic: 67 PC tests pass (2026-12-01, clang++ on macOS, no warnings).
- 2026-11-21: built for the ESP32 (PlatformIO espressif32 6.10.0, Arduino core 2.0.17) and run on
  the bench board: screen, touch, inputs, homing (success, alarm 8, alarm 9), the guided job and the
  stop switch (T8) all worked. Fixes made after that run: limit pins rearmed at the start and end of
  homing; a held switch pauses homing instead of alarm 8; bench `feed_scaler` 5.0 so the slow second
  touch can be made by hand.
- To be measured at the first flash: free heap, backlight polarity (drawing says high = lit),
  touch calibration, image size of the Wi-Fi build.

Licence: the module is built into FluidNC, which is GPLv3, so the firmware and these files are
GPLv3 as well. LovyanGFX is FreeBSD-licensed.
