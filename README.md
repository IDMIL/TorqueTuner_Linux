# TorqueTuner Linux

*A multi-motor haptic controller for digital musical instruments, running on Linux.*

TorqueTuner Linux is a Linux port of the TorqueTuner haptic module. It drives one or more brushless motors through [mjbots moteus](https://github.com/mjbots/moteus) controllers and renders haptic effects (clicks, springs, walls, spin) on each motor independently. It is designed to run on a Raspberry Pi 4 with the [Pi3Hat](https://github.com/mjbots/pi3hat). It can also run on a Linux computer with an [fdcanusb](https://mjbots.com/products/fdcanusb) adapter.

The haptic effects are implemented in a separate library, [Haptic_Gestures_Library](https://github.com/Maxw3llGM/Haptic_Gestures_Library). It is included as a git submodule, so you can reuse it in other projects.

---

## Table of contents
- [Hardware](#hardware)
- [Software prerequisites](#software-prerequisites)
- [Getting the code](#getting-the-code)
- [Motor setup](#motor-setup)
- [Building](#building)
- [Configuration](#configuration)
- [Running](#running)
- [Terminal commands](#terminal-commands)
- [Haptic effects](#haptic-effects)
- [Project structure](#project-structure)
- [Customizing the code](#customizing-the-code)
- [Troubleshooting](#troubleshooting)
- [License](#license)

---

## Hardware
- **Computer:** Raspberry Pi 4, or any Linux machine.
- **CAN-FD interface**, one of:
  - [Pi3Hat](https://github.com/mjbots/pi3hat) (Raspberry Pi only, recommended). Up to 4 CAN buses (JC1–JC4).
  - [fdcanusb](https://mjbots.com/products/fdcanusb) with a micro-USB to USB-A cable (any Linux machine).
- **Motors:** one or more brushless motors, each with a moteus controller, e.g. the [moteus developer kit](https://mjbots.com/products/moteus-r4-11-developer-kit).
- **Power supply** suitable for your moteus controllers. <!-- TODO: specify voltage/current used -->
- **Mount** for the motor(s). <!-- TODO: add CAD files for the mounting system -->

## Software prerequisites
- CMake ≥ 3.25
- A C++20 compiler (clang is preferred and tested)
- [liblo](https://github.com/radarsat1/liblo) (OSC library)
- pkg-config
- Internet access during the first configure: CMake downloads moteus and pi3hat from GitHub.

On Raspberry Pi OS / Debian:
```bash
sudo apt update
sudo apt install git cmake clang pkg-config liblo-dev
```

## Getting the code
This repository uses a git submodule, so clone it with `--recurse-submodules`:
```bash
git clone --recurse-submodules https://github.com/Maxw3llGM/TorqueTuner_Linux.git
cd TorqueTuner_Linux
```
If you have already cloned it without the submodule:
```bash
git submodule update --init --recursive
```

---

## Motor setup
Every motor needs to be **calibrated** and given a **unique CAN ID** before TorqueTuner can use it. Do this once per motor, on a separate computer (Linux, macOS or Windows) with an **fdcanusb**, using the moteus software tools.

> Set up **one motor at a time**. All moteus controllers ship with ID `1`, so two new controllers on the same bus will conflict.

### 1. Install the moteus tools
On the setup computer (Python 3 required):
```bash
pip install moteus moteus-gui
```
This installs:
- `moteus_tool`: command-line tool for calibration and configuration
- `tview`: graphical tool to view telemetry and send configuration commands

### 2. Connect the motor
1. Connect the moteus controller to the fdcanusb with a CAN cable.
2. Connect the fdcanusb to the computer over USB.
3. Power the moteus controller.
4. Check that the controller responds:
   ```bash
   python -m moteus_gui.tview --target 1
   ```
   You should see the controller's telemetry tree on the left. If nothing shows up, check the power, the CAN cable and the fdcanusb connection.

### 3. Calibrate the motor
> ⚠️ The motor **must be free to spin**. Remove any knob, load or mount that could stop it, and keep hands clear. The motor will spin during calibration.

```bash
python -m moteus.moteus_tool --target 1 --calibrate
```
This measures the motor's resistance, inductance, encoder offset and pole count, then writes the results to the controller's flash memory. It takes about a minute. Recalibrate if you change the motor, the magnet or the encoder mounting.

See the [moteus reference](https://github.com/mjbots/moteus/blob/main/docs/reference.md) for details and calibration options.

### 4. Set the motor ID
TorqueTuner expects the motors to be numbered **1, 2, 3, …** in order. Leave the first motor at ID `1`. For every other motor, open `tview` on its current ID:
```bash
python -m moteus_gui.tview --target 1
```
and enter the following in the tview command line (bottom right):
```
conf set id.id 2
conf write
```
`conf write` saves the setting to flash. Without it, the ID resets on the next power cycle. Power cycle the controller, then confirm it now answers on the new ID:
```bash
python -m moteus_gui.tview --target 2
```
Label each motor with its ID so you can tell them apart.

### 5. Wire the motors to the Pi3Hat
The code assumes **motor ID *n* is connected to Pi3Hat CAN bus *n***:

| Motor ID | Pi3Hat connector |
|---|---|
| 1 | JC1 |
| 2 | JC2 |
| 3 | JC3 |
| 4 | JC4 |

This mapping is set in [`src/main.cpp`](src/main.cpp) (`motor_id_bus`) and [`src/servo_vector.cpp`](src/servo_vector.cpp) (`options.bus = id`). Update both if you wire the motors differently.

### 6. Verify
With all motors connected and powered, check that every ID responds in `tview` (from the setup computer with an fdcanusb, or on the Pi). Set `servoNumber` in [`config.txt`](config.txt) to the number of motors connected.

---

## Building
### Pi3Hat or fdcanusb
In [`CMakeLists.txt`](CMakeLists.txt), set `pi3hat_var` to match your hardware:
```cmake
# ON  = Pi3Hat (Raspberry Pi)
# OFF = fdcanusb / default moteus transport
set(pi3hat_var ON)
```
With `pi3hat_var ON`, the Pi3Hat library is downloaded and linked, and the `pi3hat_var` preprocessor flag is defined. With it `OFF`, moteus uses its default transport, which finds an fdcanusb automatically. <!-- TODO: confirm the fdcanusb path has been tested with the multi-motor code -->

### Compile from the terminal
```bash
cmake -B build
cmake --build build --target TT_Linux
```
The first configure takes a while because it downloads the moteus and pi3hat sources.

### Compile in VS Code / VSCodium
Install these extensions: **C/C++**, **C/C++ Extension Pack**, **CMake** and **CMake Tools**. Select the `TT_Linux` target in the CMake Tools panel and build.

### Recommended development setup
The easiest way to work is to code directly on the Raspberry Pi with VS Code's [Remote - SSH](https://code.visualstudio.com/docs/remote/ssh) extension. For this, the Pi must be:
- connected to the internet (to clone the repo and fetch dependencies), and
- on the same network as your computer, or reachable through a tunnel.

---

## Configuration
Runtime settings are read from [`config.txt`](config.txt). The program loads it from the **current working directory** (`./config.txt`), so run it from the repository root.

Lines containing `#` are ignored. Values use the format `key=value`.

| Key | Description |
|---|---|
| `servoNumber` | Number of motors connected. Must match the motors wired to the Pi3Hat (IDs `1`…`servoNumber`). |
| `oscAddress` | IP address to send OSC messages to. <!-- TODO: OSC output currently inactive --> |
| `oscPort` | Port to send OSC messages to. |
| `springSlope` | Spring effect: slope of the restoring force. |
| `springInterpolator` | Spring effect: interpolation factor. |
| `springStrength` | Spring effect: overall strength. |
| `clickMaxDistance` | Click effect: angular range over which clicks are spread. |
| `numberofClicks` | Click effect: number of clicks within that range. |
| `clickStrength` | Click effect: strength of each click. |
| `wallStrength` | Wall effect: stiffness of the wall. |
| `spinVel` | Spin effect: target velocity (sign sets the direction). |

<!-- TODO: double-check the descriptions and units for each effect parameter -->

---

## Running
The Pi3Hat needs access to the Pi's hardware, so run the program with `sudo`. From the repository root:
```bash
sudo ./build/TT_Linux
```
Or use the helper script, which builds and then runs:
```bash
./run_TTL.sh
```

When it starts, the program reads the initial position of every motor and uses it as the reference point for the effects. Each motor starts on the first effect.

<!-- TODO: document the systemd service used to start TT_Linux at boot (unit file + install steps), or remove this note -->

## Terminal commands
Type a command and press **Enter**. For commands that take a motor number, use the motor's position in the list (1 = first motor).

| Command | Action |
|---|---|
| `+N` | Switch motor *N* to the next effect (e.g. `+1`) |
| `-N` | Switch motor *N* to the previous effect (e.g. `-2`) |
| `sy` | Start streaming live data for every motor (position, velocity, torque, commanded values) |
| `sn` | Stop streaming data |
| `q` | Stop the motors and quit |
| `y` / `n` | Start / stop effects. **Currently not connected**; see `TorqueTuner::update` |
| `p <value>` / `a <value>` | Set a position / alpha value. **Currently not used** |

When you switch effects, the motor's current position becomes the new reference point for the effect.

---

## Haptic effects
The active effects, in order:

| # | Effect | Description |
|---|---|---|
| 0 | **Click** | Evenly spaced detents, asymmetric around each latching point (sawtooth-like). |
| 1 | **Spring** | Pulls the knob back toward its reference position. |
| 2 | **Wall** | A hard stop at the reference position. |
| 3 | **Spin** | Spins the motor at a set velocity. It can be held and stopped, and it resumes when released. |

Other effects are implemented in the library but currently disabled: Click v2 (symmetric clicks with dead zones), Inertia and Reed pressure. To enable or reorder effects, edit the `effect_list` in [`Haptic_Gestures_Library.cpp`](lib/Haptic_Gestures_Library/Haptic_Gestures/src/Haptic_Gestures_Library.cpp).

---

## Project structure
```
TorqueTuner_Linux/
├── CMakeLists.txt          # Build configuration (pi3hat_var, targets, dependencies)
├── config.txt              # Runtime configuration
├── run_TTL.sh              # Build + run helper
├── src/
│   ├── main.cpp            # Entry point: loads config, creates motors, starts threads
│   ├── servo_vector.cpp    # Owns every moteus controller; runs the motor communication loop
│   ├── TorqueTuner.cpp     # One per motor: wraps the haptic effect library
│   ├── key_input_class.cpp # Terminal command handling
│   └── include/            # Headers (incl. config.hpp: config file loader)
└── lib/
    ├── Haptic_Gestures_Library/   # Haptic effects (git submodule)
    └── imported_code/             # Third-party code (STK)
```
<!-- TODO: describe or remove backups/, test_data/, pressure_flow/, threading_test/ -->

### How it works
- `main` creates a `servo_vector` holding one moteus `Controller` and one `TorqueTuner` per motor.
- **Motor thread** (`servo_vector::update`): in a loop, sends each motor its last command, receives its position, velocity and torque, and passes them to that motor's `TorqueTuner`. The `TorqueTuner` computes the next command from the active effect.
- **Input thread** (`Input_Class::run`): reads terminal commands and changes effects or the streaming state.
- If a motor fails to reply 3 times in a row, the program exits with `Motor Timeout!`.

---

## Customizing the code
### Moteus command format
In [`servo_vector.cpp`](src/servo_vector.cpp), each controller's `Options` sets the data type used for each command field:
```c++
options.position_format.position = moteus::kFloat;
options.position_format.velocity = moteus::kFloat;
options.position_format.feedforward_torque = moteus::kFloat;
options.position_format.kp_scale = moteus::kInt8;
options.position_format.kd_scale = moteus::kInt8;
```
Possible values:
```
moteus::kFloat   // highest resolution
moteus::kIgnore  // field is not sent
moteus::kIntXX   // integer formats of various sizes (kInt8, kInt16, kInt32)
```
See the [moteus reference](https://github.com/mjbots/moteus/blob/main/docs/reference.md#servopid_position) for what each field does.

### Adding an effect
1. Create a new effect class in `lib/Haptic_Gestures_Library/Haptic_Gestures/` (use `spring.hpp` / `spring.cpp` as a template).
2. Add it to `effect_list` in `Haptic_Gestures_Library.cpp`.
3. If it needs parameters, add them to `config.txt`, `config_struct`, and the config parsing in `main.cpp`.

---

## Troubleshooting
| Symptom | Likely cause / fix |
|---|---|
| `Motor Timeout!` at startup | A motor isn't responding. Check the power and CAN wiring, check that its ID matches its Pi3Hat connector, and check that `servoNumber` isn't larger than the number of connected motors. |
| `Motor N in fault mode` | The controller reported a fault, e.g. overcurrent when the knob is forced past an effect. The program resets the motor's reference position. Check the fault code in `tview`. |
| Program crashes reading config / wrong values | You're not running from the repository root, so `./config.txt` wasn't found. |
| Permission errors with the Pi3Hat | Run with `sudo`. |
| Code changes have no effect | You may be running an old binary. Check that you're running `build/TT_Linux` and that it was rebuilt. |
| Submodule folder is empty | Run `git submodule update --init --recursive`. |

---

## License
This project is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE) for the full text.

You are free to use, modify and distribute this software. If you distribute this software or a work based on it, you must release the complete source code under the same GPL-3.0 license.

### Third-party components
This project depends on code that has its own licenses:

| Component | License |
|---|---|
| [moteus](https://github.com/mjbots/moteus) | Apache-2.0 |
| [pi3hat](https://github.com/mjbots/pi3hat) | Apache-2.0 |
| [liblo](https://github.com/radarsat1/liblo) | LGPL-2.1-or-later |
| [STK](https://github.com/thestk/stk) (`lib/imported_code`) | STK license (MIT-style) |
| [Haptic_Gestures_Library](https://github.com/Maxw3llGM/Haptic_Gestures_Library) | GPL-3.0 |
