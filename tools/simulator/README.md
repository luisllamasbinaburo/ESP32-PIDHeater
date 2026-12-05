# Simulator

Runs the real PIDHeater sketch on a PC and generates the images of the main README.

## Build and run

Requires CMake and a C++17 compiler (Visual Studio 2022, GCC or Clang). From the repository root:

```
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
tools/simulator/build/Release/pid_sim docs/images
```

With GCC or Clang the executable is `tools/simulator/build/pid_sim`. The argument is the output folder.

## Output

| File | Content |
|---|---|
| `demo.gif` | 114 s of the screen inside a StickC Plus frame, played about 3x faster |
| `step-response.svg` | Water temperature after a step to 60 C: heater, lagged heater with the heater gains, lagged heater with its own gains |

Set the `SIM_TRACE` environment variable to print the plant state once per second.

## How it works

- `main.cpp` includes `PIDHeater.ino` and compiles `ControlLoop.cpp` and `ThermalPlant.cpp` unchanged.
- `fake/M5Unified.h` implements only what the sketch uses: a 135x240 display, a canvas with lines,
  rectangles and text, and two buttons with click and hold events.
- `fake/glcdfont.h` is the default font of M5GFX (BSD license, Adafruit), so the text looks like on the device.
- `fake/Arduino.h` provides `millis()`, which only advances when the simulator calls `SimAdvance()`,
  so every run produces the same images.
- The script (`PRESSES` in `main.cpp`) sets the button presses. `GifWriter.h` encodes the frames.
