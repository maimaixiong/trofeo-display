# myOBD WiFi / CAN gateway (IBMU board, ESP32-S3)

This firmware is the OBD-II data source for **myOBD**. It runs on the IBMU_WIFI
board, reads OBD-II from the vehicle CAN bus, and exposes the values over WiFi
to the myOBD Android app (and any HTTP/TCP client).

The firmware:

- reads OBD-II at 500 kbit/s from the IBMU CAN transceiver;
- polls RPM, vehicle speed, coolant temperature and control-module voltage;
- exposes the values and raw CAN traffic through an HTTP/Web UI;
- exposes received CAN frames and raw transmit commands through a TCP socket;
- supports WiFi **AP** (default) and **STA** modes, selected in `menuconfig`.

```
WiFi client (browser / nc / curl)
             │  HTTP :80       raw CAN TCP :3333
             ▼
        IBMU ESP32-S3 ── TJA1042 ── CAN 500 kbit/s ── vehicle / Kvaser / OBD simulator
```

## Hardware

Only the CAN interface is used:

| IBMU pin | Signal | Use |
|---|---|---|
| X1 pin 8 | 12 V | board supply |
| X1 pin 5 | GND | ground |
| X1 pin 6 | CAN0_H | CAN H |
| X1 pin 7 | CAN0_L | CAN L |
| GPIO4 | CAN_RX | TJA1042 RX |
| GPIO5 | CAN_TX | TJA1042 TX |
| GPIO45 | CAN_STB | driven low to enable the transceiver |

The board has a 120 Ω termination resistor (R31). The USB port stays in device
mode because this firmware never starts the display USB host; the USB serial
console remains available for logs.

## Build and flash

```sh
cd esp32/wifi_can
./idf.sh set-target esp32s3
./idf.sh menuconfig       # myOBD WiFi/CAN gateway
./idf.sh build
./idf.sh -p /dev/ttyACM0 flash monitor
```

`./idf.sh` sources `~/esp/esp-idf/export.sh` automatically. The default target
configuration is AP mode. To flash, the board must be in USB download mode:
hold **BOOT**, press **RESET**, release **BOOT**, then connect the cable.

`idf.py build` and `idf.py flash` also work after sourcing ESP-IDF manually.

## WiFi modes

Configure in `idf.py menuconfig` → **myOBD WiFi/CAN gateway**.

### AP mode (default)

Defaults:

- SSID: `myOBD`
- password: `myobdpass`
- board IP: `192.168.4.1`
- channel: 1

Connect the phone/laptop to that AP and open:

```text
http://192.168.4.1/
```

Change the SSID/password/channel in `menuconfig`; an empty password creates an
open AP.

### STA mode

Select **Station** in `menuconfig`, then set the router SSID and password.
The board joins the network and gets a DHCP address. Its IP is printed on the
USB serial console; open `http://<board-ip>/`.

WiFi credentials and mode are compile-time settings for now. The same firmware
code supports both; only one mode is active at a time.

## Web UI

The page polls `/api/status` and `/api/frames` every 500 ms and shows:

- WiFi mode, SSID, IP and connection state;
- CAN state and RX/TX/error counters;
- decoded OBD-II RPM, speed, coolant and voltage;
- the most recent received raw CAN frames;
- an input box to send an arbitrary CAN frame in can-utils format.

Try a request from the page or from `curl`:

```sh
curl http://192.168.4.1/api/status
curl 'http://192.168.4.1/api/frames?after=0'
curl -X POST --data '7DF#02010C0000000000' http://192.168.4.1/api/send
```

`/api/send` accepts one frame in can-utils text syntax:

- `7DF#02010C0000000000` — standard ID;
- `18DAF110#02010C0000000000` — extended ID;
- `123#R` — remote frame.

## Raw CAN TCP protocol

Connect with `nc` or a small socket client:

```sh
nc 192.168.4.1 3333
```

The server sends:

```text
# myOBD raw CAN debug
# send ID#DATA, receive received frames
```

Every received CAN frame is streamed as one can-utils line:

```text
7E8#04410C2EE0000000
```

Send a line in the same format to transmit a frame:

```text
7DF#02010C0000000000
```

Lines starting with `#` are server messages (greeting/errors); malformed input
is answered with `# error: ...`. Only one TCP client is served at a time.

## OBD-II behavior

The firmware polls standard OBD-II service 01 with standard 11-bit CAN IDs:

| PID | Meaning |
|---|---|
| `0x0C` | engine RPM |
| `0x0D` | vehicle speed (km/h) |
| `0x05` | coolant temperature |
| `0x42` | control-module voltage |

Requests use `0x7DF`; replies from `0x7E8`-`0x7EF` are decoded. Active polling
uses four requests spaced over `CONFIG_WIFI_CAN_OBD_POLL_MS` (default 200 ms).
Set it to `0` in `menuconfig` to disable active polling and use the gateway
purely for raw CAN traffic. The decoder still updates the values from any
standard OBD-II response it receives.

The current bench setup uses 500 kbit/s. The OBD simulator in
[`tools/can_obd_sim.py`](../../tools/can_obd_sim.py) can answer the board over
Kvaser/SocketCAN while this firmware runs.

## Limitations

- No display, gauge UI, USB host, or original battery monitoring code.
- AP and STA are compile-time modes; there is no runtime switch yet.
- TCP has one client at a time and no authentication beyond the AP password.
- The HTTP/TCP servers are plaintext on the WiFi network.
