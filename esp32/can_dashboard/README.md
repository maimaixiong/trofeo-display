# Trofeo CAN dashboard (IBMU board, ESP32-S3)

CAN-to-display bridge for the car project. The IBMU_WIFI board is repurposed as
a dedicated dashboard controller; its original battery-monitor firmware is not
used.

```
car OBD-CAN 500 kbit/s ── X1 ──▶ IBMU ESP32-S3 ──USB OTG──▶ Trofeo Vision (layout 3)
```

The display firmware draws the 2-large/2-small pointer gauges and Chinese
titles; this ESP32-S3 program only sends four widget updates over USB. Bandwidth
is tiny (four 48-byte widgets per update), so the display's USB full-speed link
is not the bottleneck.

## Hardware/wiring

IBMU board pins, read from `IBMU_WIFI.pdf`:

| X1 pin | Signal | Use |
|---:|---|---|
| 1 | EXT_TEMP | unused |
| 2 | WK2 | unused |
| 3 | WK1 | unused |
| 4 | 24V | unused for dashboard-only use |
| 5 | GND | ground |
| 6 | CAN0_H | car CAN H |
| 7 | CAN0_L | car CAN L |
| 8 | 12V | car 12 V supply |

- CAN transceiver: TJA1042T/3, `GPIO4=CAN_RX`, `GPIO5=CAN_TX`, `GPIO45=STB`
  (firmware drives STB low).
- Native USB: `GPIO19=USB_N`, `GPIO20=USB_P`; J5 is a 1.25 mm 4-pin connector:
  1=VBUS, 2=USB_P, 3=USB_N, 4=GND.
- **J5 VBUS is a device-side input** (it feeds the board's 5 V rail through D4);
  the board does not supply 5 V to the display. Power the display from a
  separate 5 V / 2 A+ supply. Use only D+/D-/GND from J5, or a data-only cable;
  do not tie the display's 5 V to J5 VBUS.
- The board's CAN transceiver has a 120 Ω termination resistor (R31). If the
  vehicle bus is already terminated at both ends, check whether R31 should be
  removed for the chosen installation point.
- The IBMU board has a 24 V measurement input and on-board current sensors. This
  dashboard build ignores them and does not drive the original 24 V battery
  monitor functions.

## Display firmware requirement

The display must run the gauge firmware from this repository (layout 3,
`TDOF-DISP-1.2` plus the CJK pointer-gauge commit). A stock display firmware
does not support layout 3.

Build and flash the display firmware from the repository root:

```sh
python firmware/build.py --toolchain-bin <arm-none-eabi>/bin --name trofeo-gauge
trofeo open-ota firmware/build/trofeo-gauge.bin
```

The display is then ready for `LAYOUT_SELECT 3` and `WIDGET_DATA`.

## ESP-IDF environment (verified)

This project has been built, flashed and exercised on hardware with:

| Component | Verified setup |
|---|---|
| OS | Arch Linux / Omarchy, kernel 7.3.6-11-omarchy |
| ESP-IDF | v5.5.2, cloned to `~/esp/esp-idf` |
| Python | 3.14.10, IDF virtualenv at `~/.espressif/python_env/idf5.5_py3.14_env` |
| ESP32 tools | installed by `install.sh esp32s3` under `~/.espressif` |
| Build/flash | `idf.py build`, `idf.py -p /dev/ttyACM0 flash` |
| Hardware run | display gauge firmware + IBMU board + Kvaser OBD simulation |

### Arch packages

ESP-IDF installs its compiler/debugger tools itself. The system packages used
for this setup were:

```sh
sudo pacman -S --needed git wget flex bison gperf cmake ninja ccache \
  dfu-util libusb python python-pip python-virtualenv libffi openssl
```

### Install ESP-IDF

```sh
git clone -b v5.5.2 --recursive https://github.com/espressif/esp-idf.git ~/esp/esp-idf
cd ~/esp/esp-idf
IDF_GITHUB_ASSETS=dl.espressif.cn/github_assets ./install.sh esp32s3
source export.sh
```

`IDF_GITHUB_ASSETS=dl.espressif.cn/github_assets` is the Espressif mirror that
was used here after direct GitHub downloads timed out. The install script
creates the Python virtualenv; `export.sh` alone cannot create it.

The repository includes `idf.sh`, which sources `~/esp/esp-idf/export.sh` and
runs `idf.py` with the ESP-IDF virtualenv every time:

```sh
cd esp32/can_dashboard
./idf.sh --version
./idf.sh set-target esp32s3
./idf.sh build
./idf.sh -p /dev/ttyACM0 flash
```

If ESP-IDF is installed under another directory, run with
`IDF_ROOT=/path/to/esp-idf ./idf.sh ...`.

### Problems encountered and fixes

- `No module named 'click'` from `idf.py` — a new shell did not source
  `export.sh`, so `idf.py` ran with the system Python. Use `./idf.sh` (or
  `source ~/esp/esp-idf/export.sh` in the same shell).
- `ERROR: ESP-IDF Python virtual environment .../idf5.5_py3.14_env not found`
  — `install.sh esp32s3` had not completed. Rerun it, using the mirror if
  needed, then source `export.sh`.
- `Failed to download ... Connection timed out` while installing tools — set
  `IDF_GITHUB_ASSETS=dl.espressif.cn/github_assets` before `install.sh`.
- `Path '/dev/ttyACM0' is not readable` — on Arch/Omarchy the serial node is
  `root:uucp`, mode 0660. Add the user and refresh group membership:

  ```sh
  sudo usermod -aG uucp "$USER"
  newgrp uucp
  ```

  (or log out and back in). Verify with `id` and `ls -l /dev/ttyACM0`.
- `driver/twai.h, provided by driver component(s)` during build —
  `main/CMakeLists.txt` must include `driver` in `PRIV_REQUIRES`; this is
  already fixed in the project.
- The IBMU board's native USB port is the only console. Once USB host mode
  starts during boot, that port switches to host mode and the serial monitor
  disappears. For later flashing, put the board into download mode using its
  BOOT strap and reset it, then connect a USB device cable.

## Environment shortcut script

From the repository root, `scripts/env.sh` enters the two working
environments:

```sh
./scripts/env.sh dev     # ESP-IDF shell, in esp32/can_dashboard
./scripts/env.sh test    # can0 UP at 500 kbit/s, in the repository root
./scripts/env.sh sim     # test environment + OBD responder in the foreground
./scripts/env.sh tmux    # tmux session with dev and test windows
```

`dev` sources `~/esp/esp-idf/export.sh` and changes to
`esp32/can_dashboard`. `test` verifies `can0`, configures it at 500 kbit/s if
needed (it may ask for sudo), and prints the simulator, `candump` and
`cansend` commands. `sim` additionally runs `tools/can_obd_sim.py`; extra
arguments go to the simulator, for example
`./scripts/env.sh sim --speed 6`.

Each mode can also run one command instead of opening a shell:

```sh
./scripts/env.sh dev idf.py build
./scripts/env.sh test ip -details link show can0
```

## CAN protocol

`can_obd.c` currently polls standard OBD-II on 500 kbit/s:

- PID `0x0C` — engine RPM
- PID `0x0D` — vehicle speed
- PID `0x05` — coolant temperature
- PID `0x42` — control module voltage

Until the customer-specific CAN protocol is provided, this is the fallback. The
decoder is isolated in `can_obd.c`; replacing those four PID handlers with the
custom CAN frame parser is the intended integration point.

The display shows `--` and a muted status while a PID has not answered yet.
Warning thresholds are RPM > 6500, coolant > 110 °C and battery < 12 V; critical
thresholds are RPM > 7600, coolant > 118 °C and battery < 11 V.

## Bench test with Kvaser / SocketCAN

The IBMU board is an OBD-II client, so a bare `cansend` is not enough: the
gauges only move when the board receives positive replies to the requests it
sends on `0x7DF`. For a bench test with a second CAN interface (for example a
Kvaser Leaf Light v2 on `can0`), use the included responder.

### Verified SocketCAN setup

The following was verified with a **Kvaser Leaf Light v2** (`0bfd:0120`):

| Component | Verified setup |
|---|---|
| Kernel driver | in-kernel `kvaser_usb` module (no vendor SDK needed) |
| Interface | `can0`, 500000 bit/s, sample-point 0.875 |
| AUR helper | `yay` (used to install `can-utils`) |
| CAN tools | `can-utils 2025.01-3` from the AUR (`yay -S can-utils`) |
| Simulator | `tools/can_obd_sim.py`, Python standard library only |
| Hardware | Kvaser — IBMU board — gauge display, all four needles moving |

On Arch/Omarchy, `can-utils` is not in the official repositories, so
`pacman -S can-utils` reports that the package does not exist. Install it from
the AUR:

```sh
sudo pacman -S --needed base-devel git
yay -S can-utils
```

SocketCAN itself is part of the Linux kernel; there is no separate
`socketcan` package. The userspace `candump`/`cansend` tools come from
`can-utils`.

The Kvaser Leaf Light v2 is handled by the kernel `kvaser_usb` driver. Do not
install Kvaser's proprietary Linux SDK/Canlib when using SocketCAN.

### Bring up can0

`can0` starts DOWN. Bring it up at the car's 500 kbit/s rate:

```sh
sudo ip link set can0 down
sudo ip link set can0 type can bitrate 500000
sudo ip link set can0 up
ip -details link show can0
```

`lsusb` should show `0bfd:0120 Kvaser AB Kvaser Leaf Light v2`, and
`lsmod | grep kvaser_usb` should show the driver.

### OBD simulator

Run the responder from the repository root:

```sh
python3 tools/can_obd_sim.py can0
```

The script listens for the board's `0x7DF` requests and replies as ECU
`0x7E8` with changing RPM, speed, coolant and control-module voltage. It uses
only the Python standard library, so `can-utils` is not required for the
simulator. The default value-animation speed is 3x; pass `--speed 1` for the
original pace or a larger value for a faster needle sweep.

Measured bench behavior:

- the IBMU board sends four `0x7DF` requests about every 23 ms;
- the simulator replies to each request within about 1 ms;
- the display firmware redraws all four gauges in about 69 ms, so the needle
  refresh rate is roughly 10–14 FPS even though CAN itself is much faster.

Connect CAN_H/CAN_L and GND between the Kvaser and the IBMU board, and provide
120 Ω termination at the Kvaser end of a two-node bench bus.

Manual example replies for reference (the board must be in its request window):

- `7E8#04410C2EE0000000` — 3000 RPM
- `7E8#03410D6400000000` — 100 km/h
- `7E8#0341058200000000` — 90 °C
- `7E8#04414235E8000000` — 13.8 V

### SocketCAN problems encountered and fixes

- `can0` exists but is `DOWN` — run the three `ip link` commands above.
- `candump: command not found` — install `can-utils` from the AUR; listing
  `can-utils` in the official Arch repositories does not work.
- `cansend`/requests do not move the gauges — the IBMU board is the OBD
  client; it ignores requests it did not ask for. Use reactive replies, for
  example `tools/can_obd_sim.py`, rather than a one-shot `cansend`.
- Kvaser sees no board traffic — check CAN_H/CAN_L/GND wiring, 500 kbit/s,
  interface UP state, and 120 Ω termination at both ends of a bench bus.
- `can0` works but no OBD reply appears — verify the bus is connected to the
  IBMU board and the simulator is running on the same interface.

## Notes

- One display connection only; the existing `tdof_usb.c` is the direct,
  full-speed, single-device ESP32-S3 host driver.
- The car is 12 V. The board's logic supply comes from X1 pin 8 (12 V), while
  X1 pin 4 is the 24 V measurement input and is not needed here.
- The board's UART0 pins are not brought out; use the USB port for flashing. After
  the USB host mode starts, the serial log is unavailable.
