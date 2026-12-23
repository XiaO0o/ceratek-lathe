# Ceratek ceramic tube lathe

<img src="docs/images/lathe.jpg" alt="The finished lathe with its touchscreen and red stop button" width="720">

A small lathe that cuts the outside of a ceramic tube down to the diameter you type in. One motor turns the tube between two printed tips, and a carbide blade moves along it and takes off a thin layer. It is run from a touchscreen and needs no computer.

We built it in the fall of 2026 for GNG5140 at the University of Ottawa (Group 3, Ceratek), for a research team that needs thin ceramic tubes for hydrogen experiments. This repository has the code, the machine settings and the test records. The user manual is on our [MakerRepo page](https://makerepo.com/XiaoWang4396/3194.ceramic-lathe), and its Appendix I links to the CAD model.

## Using the lathe

After power-on the lathe finds its starting point by itself and shows the main menu. **New Job** goes through six steps:

![The six steps on the touchscreen](docs/images/six-steps.png)

1. Move the blade to the right end of the tube.
2. Move it along to the left end. This sets the length of the cut.
3. Type how far the blade should move in. The lathe makes one cut.
4. Check that the blade touched the tube. If it did not, go back and type another distance.
5. Measure the tube with a caliper. Type the diameter it has now and the one you want, and the lathe cuts the difference, at most 1 mm deeper at a time.
6. Measure again. If the tube is still too thick, go back to step 5.

**Abort** is on every page of a job. The red button cuts the power to the whole machine.

## What is in this repository

| Folder | Contents |
| --- | --- |
| [screen-firmware](screen-firmware) | The program that runs on the lathe: FluidNC v4.1.1 with our touchscreen module, the machine settings, and the scripts that build it and write it to the board |
| [docs](docs) | Notes on the [controller and its wiring](docs/hardware.md), and the [bench tests](docs/bench-tests.md) we did before the frame was ready |
| [records](records) | The raw output of those tests. Add new files, do not edit old ones |

## Building the firmware

You need Python 3, Git and about 2 GB of free disk space. On macOS or Linux:

```bash
cd screen-firmware
./lathe.sh setup    # only once: gets FluidNC and the build tools
./lathe.sh build
./lathe.sh flash    # connect the 12 V supply first, then USB
```

On Windows, open a command prompt in `screen-firmware` and use `lathe setup`, `lathe build` and `lathe flash`. A [step-by-step guide for Windows](screen-firmware/GUIDE-zh-Windows.md) is there too, in Chinese.

The lathe finds its starting point as soon as it has power, so **it moves by itself**. Keep hands and tools away from the blade when you switch it on.

Pins, speeds and travel are in [config_screen.yaml](screen-firmware/config/config_screen.yaml). After changing them, `./lathe.sh config` writes only the settings. `./lathe.sh test` runs the 73 tests of the job on your computer, against a simulated controller.

More about how the firmware works is in its own [README](screen-firmware/README.md).

## Parts

| Part | What we used |
| --- | --- |
| Controller | MKS DLC32 V2.2 (ESP32) |
| Touchscreen | MKS TS35-R V2.0, 3.5 inch |
| Motor drivers | Three TMC2209 modules, 16 microsteps |
| Motors | Three NEMA 17: one turns the tube (X), one moves the blade in and out (Y), one moves it along the tube (Z) |
| Switches | Three end stops, one at the start of Y and one at each end of Z |
| Power | 12 V, 2.5 A, wired through the red stop button |

## Known limits

- We have only cut a printed resin tube so far. It measured 10.1 mm at the ends for a target of 10.0 mm.
- Fired ceramic has not been cut yet. It needs a way to control the dust first.
- The blade moved 9.4 mm when it was asked for 10.0 mm, so `steps_per_mm` of the Y axis still has to be corrected.

## The first version

At first the lathe was run from a laptop, with a program in Python. We then rewrote it in C++ so that it runs on the controller. The Python program is no longer on `main`, but it is still in the history, at [commit 9680694](https://github.com/XiaO0o/ceratek-lathe/tree/9680694d3286d0b0f030e0056f9f61c2890b6518/lathe).

## Licence

The firmware is built into [FluidNC](https://github.com/bdring/FluidNC), which is under the GPLv3, so everything in `screen-firmware` is under the GPLv3 as well. The letters on the screen are made from Roboto (Apache 2.0).
