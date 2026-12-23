# Touchscreen firmware

FluidNC v4.1.1 with one module of our own, `lathe_screen`. The module draws the touchscreen and runs the whole job on the controller, so the lathe works without a computer. It is written for the MKS DLC32 V2.2 and the MKS TS35-R V2.0 screen.

- What changed, by date: [CHANGELOG.md](CHANGELOG.md)
- Step-by-step guide for Windows 10, in Chinese: [GUIDE-zh-Windows.md](GUIDE-zh-Windows.md)

## Commands

On macOS and Linux put `./lathe.sh` in front of the command, on Windows `lathe`.

| Command | What it does |
| --- | --- |
| `setup` | Installs PlatformIO and downloads FluidNC v4.1.1. Needed once, with internet |
| `build` | Builds the firmware into `output/` |
| `flash` | Builds it, then writes the firmware and the settings to the board |
| `config` | Writes only the settings, after a change in `config/config_screen.yaml` |
| `monitor` | Opens the serial console (`$SS` shows the startup log) |
| `test` | Runs the tests on the computer. Needs g++ or clang++ |
| `restore` | Puts back plain FluidNC with `config/config_stock.yaml`. The screen then stays dark |

With more than one serial port, name the right one: `PORT=/dev/cu.usbserial-130 ./lathe.sh flash`, or `lathe flash -Port COM5` on Windows.

The board does not run from USB, so connect the 12 V supply first. At the first start the screen asks for a tap in each corner to line up the touch. After that, and at every later start, the lathe looks for its switches by itself: **it moves**, so keep the blade clear.

`build wifi`, `flash wifi` and `config wifi` make a version with FluidNC's web page. It opens a hotspot with a default password. Change that password before using it.

## Settings

Everything that belongs to the machine is in [config/config_screen.yaml](config/config_screen.yaml), not in the code.

| Setting | Value | Meaning |
| --- | --- | --- |
| `steps_per_mm` (Y, Z) | 400 | 3200 steps per turn on an 8 mm lead screw. Y still needs a correction |
| `steps_per_mm` (X) | 3200 | One unit of X is one turn of the tube |
| `max_rate_mm_per_min` (X) | 240 | Highest tube speed, in rev/min |
| `max_rate_mm_per_min` (Y, Z) | 960 | Highest speed of the blade, in mm/min |
| `tube_rpm`, `cut_feed_mm_per_min` | 180, 60 | Tube speed and feed in a cut, until others are saved on the Preference page |
| `max_pass_mm` | 1.0 | Deepest single cut. Anything deeper is split |
| `switch_a_margin_mm` | 1.0 | The blade stops this far before switch A |
| `seek_mm_per_min` (Y, Z homing) | 240 | Speed when looking for switches B and C |
| `switch_a_feed_mm_per_min` | 360 | Speed when looking for switch A |
| `travel_feed_mm_per_min` | 480 | Moves before and after a cut |
| `idle_ms` | 250 | The motors are released this long after a move, so that they stay cool |
| `allow_motion` | true | `false` shows the pages but moves nothing |

## Files

```
lathe.sh, lathe.bat, lathe.ps1    the commands above
update.bat                        build and flash with a double-click on Windows (COM7)
config/config_screen.yaml         settings of the lathe
config/config_stock.yaml          settings for plain FluidNC, used by restore
fluidnc/                          copied over the FluidNC source before a build
  platformio_override.ini         the three builds: ceratek, ceratek_wifi, stock_wifi
  FluidNC/lathe/core/             the job, in standard C++; the tests build it too
  FluidNC/lathe/LatheScreen.*     the FluidNC module: settings and the two channels
  FluidNC/lathe/Display.*         the screen (ST7796) and the touch (ADS7843E)
  FluidNC/lathe/TouchUi.*         the pages, the keypad and the task that runs a job
  FluidNC/lathe/Fonts.*           the letters, made by tools/make_fonts.py
  FluidNC/src/Machine/Homing.cpp  FluidNC's own file with three small changes
  FluidNC/src/Protocol.cpp        FluidNC's own file with one small change
fonts/                            licence of Roboto
host-tests/                       73 tests against a simulated controller
```

The changes in FluidNC's own files are inside `#ifdef CERATEK_LATHE_SCREEN`:

- `Homing.cpp` rearms every limit input when homing starts, ends or fails, so that none stays latched. It waits up to 30 s for a switch that is still pressed after the blade has backed off, instead of giving alarm 8 at once. It stops if the switch of another axis is touched.
- `Protocol.cpp` leaves homing before the motors are released when a stop switch is pressed during homing. Before this change they stayed powered in the alarm state and got hot.

## How it fits into FluidNC

To FluidNC the module is one more command channel, like USB. Lines sent into it are run by FluidNC's normal code, which answers with the same `ok`, `error:n`, `ALARM:n` and status lines it sends over USB. A second channel only listens and feeds the status on the screen. This is why the job could be moved over from the first version, a Python program on a laptop, with its rules for stopping and starting again unchanged.

The job runs in one task (`lathejob`) and waits there for the machine. The display and the touch run in another (`lathescr`). Both are on core 0 at low priority. Core 1, which makes the motor steps, is left to FluidNC, so drawing the screen does not disturb a cut.

## Licence

The module is built into FluidNC, which is under the GPLv3, so the firmware and these files are under the GPLv3 as well. LovyanGFX has the FreeBSD licence. The fonts are made from Roboto (Apache 2.0, see [fonts/NOTICE](fonts/NOTICE)).
