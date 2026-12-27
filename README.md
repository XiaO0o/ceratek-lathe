# Ceratek ceramic tube lathe

[![tests](https://github.com/XiaO0o/ceratek-lathe/actions/workflows/tests.yml/badge.svg)](https://github.com/XiaO0o/ceratek-lathe/actions/workflows/tests.yml)
[![FluidNC 4.1.1](https://img.shields.io/badge/FluidNC-4.1.1-4a6785)](https://github.com/bdring/FluidNC)
[![Board MKS DLC32 V2.2](https://img.shields.io/badge/board-MKS%20DLC32%20V2.2-4a6785)](docs/hardware.md)

A small lathe that cuts the outside of a ceramic tube down to the diameter you type in.

One motor turns the tube between two printed tips. A carbide blade moves along it and takes off a thin layer. The lathe is run from a touchscreen and needs no computer.

<p align="center">
  <img src="docs/images/lathe.jpg" alt="The finished lathe with its touchscreen and red stop button" width="720">
  <br>
  <em>The finished lathe with its touchscreen and red stop button.</em>
</p>

[Using the lathe](#using-the-lathe) | [Build the firmware](#build-the-firmware) | [How it works](#how-it-works) | [Parts](#parts) | [Limitations](#limitations) | [User manual and CAD model](https://makerepo.com/XiaoWang4396/3194.ceramic-lathe)

## Features

- The whole job runs on the controller. A computer is only needed to build the firmware.
- The touchscreen guides you through a cut in six steps.
- Deep cuts are split into passes of at most 1 mm.
- After power-on the lathe finds its starting point by itself.
- It stops when it runs into an end stop. The red button cuts the power to the whole machine.
- Pins, speeds and travel are in one settings file.
- 73 tests run the job on your computer, against a simulated controller.

## Using the lathe

Press **New Job** on the main menu and follow the six steps:

<p align="center">
  <img src="docs/images/six-steps.png" alt="The six steps on the touchscreen">
</p>

1. Move the blade to the right end of the tube.
2. Move it along to the left end. This sets the length of the cut.
3. Type how far the blade should move in. The lathe makes one cut.
4. Check that the blade touched the tube. If it did not, go back and type another distance.
5. Measure the tube with a caliper. Type the diameter it has now and the one you want, and the lathe cuts the difference.
6. Measure again. If the tube is still too thick, go back to step 5.

**Abort** is on every page of a job.

## Build the firmware

You need Python 3, Git and about 2 GB of free disk space. On macOS or Linux:

```bash
git clone https://github.com/XiaO0o/ceratek-lathe.git
cd ceratek-lathe/screen-firmware
./lathe.sh setup    # only once: gets FluidNC and the build tools
./lathe.sh build
./lathe.sh flash    # connect the 12 V supply first, then USB
```

On Windows, open a command prompt in `screen-firmware` and use `lathe setup`, `lathe build` and `lathe flash`. There is also a [step-by-step guide for Windows](screen-firmware/GUIDE-zh-Windows.md) in Chinese.

> [!WARNING]
> The lathe moves by itself as soon as it has power, because it looks for its starting point. Keep hands and tools away from the blade when you switch it on.

Two more commands help when you change something:

```bash
./lathe.sh config   # writes only the settings in config/config_screen.yaml
./lathe.sh test     # runs the tests on your computer
```

All commands and settings are in the [firmware guide](screen-firmware/README.md).

## How it works

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/figures/system-dark.svg">
    <img src="docs/figures/system-light.svg" width="846" alt="Block diagram. The touchscreen talks to a screen module on the ESP32 controller. The module sends G-code to FluidNC and gets its status back. FluidNC drives three motors through three drivers and reads three end stops. The red stop button sits between the 12 V supply and the controller.">
  </picture>
</p>

1. The screen module draws the pages and runs the job. We wrote it as a module of [FluidNC](https://github.com/bdring/FluidNC), a CNC firmware for the ESP32.
2. It turns the diameters you type into cuts and sends them to FluidNC as G-code, the way a computer would over USB.
3. FluidNC moves the three motors and reports back when a move is done or when something went wrong.
4. The screen and the job run on one core of the ESP32, and the motor steps on the other. Drawing the screen does not disturb a cut.

## Parts

| Part | What we used |
| --- | --- |
| Controller | MKS DLC32 V2.2 (ESP32) |
| Touchscreen | MKS TS35-R V2.0, 3.5 inch |
| Motor drivers | Three TMC2209 modules, 16 microsteps |
| Motors | Three NEMA 17: one turns the tube (X), one moves the blade in and out (Y), one moves it along the tube (Z) |
| Switches | Three end stops, one at the start of Y and one at each end of Z |
| Power | 12 V, 2.5 A, wired through the red stop button |

The [hardware notes](docs/hardware.md) have the pins and the wiring.

## Project structure

| Folder | Content |
| --- | --- |
| [screen-firmware](screen-firmware) | The touchscreen module, the machine settings, the tests, and the scripts that build the firmware and write it to the board |
| [docs](docs) | [Controller and wiring](docs/hardware.md), [bench tests](docs/bench-tests.md), and `figures/draw.py`, which draws the diagram of this page |
| [records](records) | Raw output of the bench tests. Add new files, do not edit old ones |

A Python program that ran the lathe from a laptop is no longer on `main`. It is still in the history, at [commit 9680694](https://github.com/XiaO0o/ceratek-lathe/tree/9680694d3286d0b0f030e0056f9f61c2890b6518/lathe).

## Limitations

- We have only cut a printed resin tube so far. It measured 10.1 mm at the ends for a target of 10.0 mm.
- Fired ceramic has not been cut yet. It needs a way to control the dust first.
- The blade moved 9.4 mm when it was asked for 10.0 mm, so `steps_per_mm` of the Y axis still has to be corrected.

## License

The firmware is built into FluidNC, which is under the GPLv3, so everything in `screen-firmware` is under the GPLv3 as well. The letters on the screen are made from Roboto (Apache 2.0).

## Acknowledgements

Built in the fall of 2026 by Group 3 (Ceratek) in GNG5140 at the University of Ottawa, for a research team that needs thin ceramic tubes for hydrogen experiments. The lathe runs on [FluidNC](https://github.com/bdring/FluidNC), and its screen is drawn with [LovyanGFX](https://github.com/lovyan03/LovyanGFX).
