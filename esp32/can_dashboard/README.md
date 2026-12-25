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

## Build this ESP32 program

Targets ESP-IDF v5.5.2 for `esp32s3`:

```sh
cd esp32/can_dashboard
idf.py set-target esp32s3
idf.py build
idf.py -p <PORT> flash monitor
```

If you open a fresh shell and see `No module named 'click'` from `idf.py`, the
ESP-IDF environment was not loaded (or another Python was picked up). Use the
included wrapper instead of `idf.py`:

```sh
cd /home/ding/work/trofeo-display/esp32/can_dashboard
./idf.sh --version
./idf.sh -p /dev/ttyACM0 flash
```

It sources `~/esp/esp-idf/export.sh` and executes `idf.py` with the ESP-IDF
virtualenv every time. If ESP-IDF is installed somewhere else, set
`IDF_ROOT=/path/to/esp-idf`.

The project has been compiled successfully with ESP-IDF v5.5.2 in this
workspace. Runtime behavior on the physical IBMU board is still to be verified.

If tool downloads from GitHub are slow or fail, set the Espressif asset mirror
before running `install.sh`:

```sh
export IDF_GITHUB_ASSETS=dl.espressif.cn/github_assets
```

The IBMU board's native USB port is the only console. Once USB host mode starts
during boot, that port switches to host mode and the serial monitor disappears.
For later flashing, put the board into download mode using its BOOT strap and
reset it, then connect a USB device cable.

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
Kvaser Leaf Light v2 on `can0`), use the included responder:

```sh
sudo ip link set can0 down
sudo ip link set can0 type can bitrate 500000
sudo ip link set can0 up
python3 tools/can_obd_sim.py can0
```

The script listens for the board's `0x7DF` requests and replies as ECU
`0x7E8` with changing RPM, speed, coolant and control-module voltage. It uses
only the Python standard library, so `can-utils` is not needed for this test.
The default value-animation speed is 3x; pass `--speed 1` for the original
pace or a larger value for a faster needle sweep.
Connect CAN_H/CAN_L and GND between the Kvaser and the IBMU board, and provide
120 Ω termination at the Kvaser end of a two-node bench bus.

Manual example replies for reference (the board must be in its request window):

- `7E8#04410C2EE0000000` — 3000 RPM
- `7E8#03410D6400000000` — 100 km/h
- `7E8#0341058200000000` — 90 °C
- `7E8#04414235E8000000` — 13.8 V

## Notes

- One display connection only; the existing `tdof_usb.c` is the direct,
  full-speed, single-device ESP32-S3 host driver.
- The car is 12 V. The board's logic supply comes from X1 pin 8 (12 V), while
  X1 pin 4 is the 24 V measurement input and is not needed here.
- The board's UART0 pins are not brought out; use the USB port for flashing. After
  the USB host mode starts, the serial log is unavailable.
