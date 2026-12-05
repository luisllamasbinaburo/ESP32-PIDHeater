# ESP32-PIDHeater

**A PID controller holding the temperature of a simulated cup of water, plotted live on an M5StickC Plus.**

<p align="center">
  <img src="docs/images/demo.gif" alt="M5StickC Plus held sideways: a live chart of setpoint, water temperature and heater power while the PID heats the water to 60 C and 80 C, then a lagged heater, the PID switched off and on, and a cooler going down to 10 C" width="560">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-ESP32-blue" alt="Platform: ESP32">
  <img src="https://img.shields.io/badge/device-M5StickC%20Plus-orange" alt="Device: M5StickC Plus">
  <img src="https://img.shields.io/badge/framework-Arduino-00979D" alt="Framework: Arduino">
  <img src="https://img.shields.io/badge/license-AGPL--3.0-green" alt="License: AGPL-3.0">
</p>

There is no heater and no sensor: the ESP32 simulates the physics of 100 g of water, a heater and the
air around it, and a PID drives that model as it would drive a real one. You can watch what a PID does,
switch it off, change the setpoint, and see why a slow plant needs different gains, with nothing
but the StickC in your hand.

## Features

- 🌡️ Three plants: an immersion **heater**, a **lagged heater** (hotplate under the water) and a **cooler** (Peltier cell).
- 🎛️ Discrete PID with anti-windup, bumpless start and reverse action for the cooler.
- 📈 Scrolling chart: setpoint, water temperature, hotplate temperature, ambient and heater power.
- 🔘 Two buttons: PID on / off, setpoint, plant.
- 🧪 Deterministic fixed-step simulation, so the [PC simulator](#simulator) produces the same curves as the device.

## How it works

**The plant.** The water is one lump with a heat capacity `C` (100 g × 4180 J/kg·K = 418 J/K) that
loses heat to the air through a conductance `G` (10 W/K):

```
C · dT/dt = q − G · (T − T_ambient)
```

`q` is the heater power (up to 1000 W), or minus the cooling power for the cooler (up to 800 W).
The sketch integrates it with explicit Euler every 10 ms.

**The lag.** In the lagged heater the power goes into a 100 J/K hotplate, and the plate warms the water
through a 10 W/K contact. The PID measures the water, so it sees its own actions about 8 s late. When
the water reaches the setpoint the plate is still much hotter and keeps pushing heat in.

**The controller.** Every 100 ms a PID reads the water temperature and sets the power:

- proportional on the error, derivative on the measurement (no kick when the setpoint changes),
- trapezoidal integral that stops integrating while the output is saturated (anti-windup),
- bumpless start: switching the PID on continues from the current output,
- reverse action for the cooler: more power means lower temperature.

The gains that bring the heater to the setpoint in 20 s without overshoot make the lagged heater
overshoot and wobble for more than a minute. Gentler gains with some derivative settle it:

<p align="center">
  <img src="docs/images/step-response.svg" alt="Water temperature after a step from 25 C to 60 C: the heater gets there in about 20 s without overshoot; the lagged heater with the heater gains overshoots by 0.8 C and is still wobbling after a minute; with its own gains it settles in about 40 s" width="720">
</p>

| Plant | Max power | Kp (W/K) | Ki (W/K·s) | Kd (W·s/K) | Setpoints (°C) |
|---|---|---|---|---|---|
| Heater | 1000 W | 200 | 20 | 0 | 60, 80, 40 |
| Lagged heater | 1000 W | 150 | 8 | 200 | 60, 80, 40 |
| Cooler | 800 W | 200 | 20 | 0 | 10, 5, 15 |

## Hardware

Only the board itself: no wiring, no sensors.

| Device | Status |
|---|---|
| M5StickC Plus | ✅ tested on hardware |
| M5StickC Plus2 | 🟡 compiles, not tested |
| M5StickC | 🟡 compiles, not tested (160×80 screen, smaller chart) |
| M5Stack Core (Basic, Gray) | 🟡 compiles, not tested (320×240 screen, bigger text) |
| M5Stack Core2 | 🟡 compiles, not tested (buttons are the touch areas under the screen) |

It uses [M5Unified](https://github.com/m5stack/M5Unified), and the layout adapts to the screen size.

## Controls

Hold the device sideways (landscape).

| Input | Action |
|---|---|
| Button A (front), click | PID on / off. Off means the actuator is off and the water drifts to ambient |
| Button A, hold | Next setpoint |
| Button B (side), click | Next plant: heater → lagged heater → cooler. Restarts from ambient |

On screen: setpoint in red (grey while the PID is off), water in cyan, hotplate in yellow (lagged heater
only), ambient as a dashed green line, and the heater power as the orange strip at the bottom.

## Getting started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Add the ESP32 boards: *File → Preferences → Additional boards manager URLs*:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
   Then *Tools → Board → Boards Manager*, search **esp32** (by Espressif Systems) and install it.
   Compiled with version **4.0.0**.
3. *Tools → Manage Libraries*, search **M5Unified** and install it (version **0.3.1** or later).
   Accept installing its dependency **M5GFX** (**0.3.1** or later).
4. Select the board in *Tools → Board → esp32*: **M5StickCPlus** (or **M5StickCPlus2**, **M5StickC**, **M5Core**, **M5Core2**).
5. Open `PIDHeater/PIDHeater.ino` and upload.

From the command line:

```
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus PIDHeater
```

## Configuration

The physics are constants in [`ThermalPlant.h`](PIDHeater/ThermalPlant.h), and the PID gains, power
limits, setpoints and chart range of each plant are in the `SETTINGS` table of
[`ControlLoop.cpp`](PIDHeater/ControlLoop.cpp).

| Constant | Default | Meaning |
|---|---|---|
| `AMBIENT_C` | 25 | Air temperature and initial water temperature (°C) |
| `WATER_CAPACITY` | 418 | Heat capacity of the water (J/K) |
| `WATER_LOSSES` | 10 | Water to air conductance (W/K) |
| `PLATE_CAPACITY` | 100 | Hotplate heat capacity (J/K) |
| `PLATE_TO_WATER` | 10 | Hotplate to water conductance (W/K): lower means more lag |
| `PHYSICS_STEP_MS` | 10 | Integration step |
| `PID_STEP_MS` | 100 | PID sample time, also one chart sample |

## Simulator

[`tools/simulator`](tools/simulator) compiles the real sketch on a PC against a fake M5Unified, plays a
scripted sequence of button presses and writes `demo.gif` and `step-response.svg`:

```
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
tools/simulator/build/Release/pid_sim docs/images
```

See its [README](tools/simulator/README.md) for details.

## Project structure

```
PIDHeater/
├── PIDHeater.ino        # M5Unified: buttons, fixed-step loop, chart
├── ControlLoop.h/.cpp   # plant + PID + setpoint, settings of each plant
├── ThermalPlant.h/.cpp  # thermal model, no hardware
└── Pid.h                # discrete PID controller
tools/simulator/       # PC simulator that generates docs/images
```

## License

[GNU Affero General Public License v3.0](LICENSE).

Made by [Luis Llamas](https://www.luisllamas.es). The PID follows the
[Arduino-PIDController-Library](https://github.com/luisllamasbinaburo/Arduino-PIDController-Library)
([article](https://www.luisllamas.es/en/arduino-pidcontroller-library/)); for the theory see
[How to implement a PID controller in Arduino](https://www.luisllamas.es/en/implement-pid-controller-arduino/).
