# myOBD WiFi / CAN gateway (IBMU board, ESP32-S3)

This firmware is the OBD-II data source for **myOBD**. It runs on the IBMU_WIFI
board, reads OBD-II from the vehicle CAN bus, and exposes the values over WiFi
to the myOBD Android app (and any HTTP/TCP client).

The firmware:

- reads OBD-II at 500 kbit/s from the IBMU CAN transceiver;
- polls RPM, vehicle speed, coolant temperature and control-module voltage;
- exposes the values and raw CAN traffic through an HTTP/Web UI;
- exposes received CAN frames and raw transmit commands through a TCP socket;
- exposes OBD diagnostics (DTC, VIN, UDS) over HTTP;
- supports WiFi **AP** (default) and **STA** modes, selected in `menuconfig`,
  and changeable at runtime from the serial CLI (stored in NVS);
- has a USB serial console CLI (`status`, `send`, `wifi`, `mqtt status`, …);
- optionally bridges OBD/CAN and OBD diagnostics over MQTT.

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

WiFi credentials and mode default to the compile-time `menuconfig` values. They
can be overridden at runtime from the serial CLI (`wifi sta …`, `wifi ap …`,
`wifi clear`); the override is stored in NVS and survives reboots and firmware
upgrades.

## Serial console CLI

The USB serial port (`/dev/ttyACM0`, USB-Serial-JTAG) provides an interactive
CLI (prompt `myobd>`, disable with `CONFIG_WIFI_CAN_CONSOLE`). `help` lists all
commands:

| Command | What it does |
|---|---|
| `status` | OBD/CAN/WiFi/MQTT status |
| `send <can-frame>` | send one CAN frame (can-utils syntax) |
| `mqtt status` | MQTT broker/connected state |
| `can stats` | CAN counters |
| `poll [status|on|off|<ms>]` | stop/resume the proactive OBD poller or set its interval (0-10000 ms); on-demand diagnostics still work |
| `wifi` / `wifi status` | current WiFi mode/SSID/IP + NVS override state |
| `wifi sta <ssid> <password>` | save STA credentials to NVS + restart (no reflash) |
| `wifi ap <ssid> <password>` | save AP credentials to NVS + restart |
| `wifi clear` | erase the NVS WiFi override (back to sdkconfig defaults) + restart |
| `restart` | restart the board |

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

Diagnostic endpoints: `/api/obd?pid=0C`, `/api/dtc`, `/api/dtc/clear`,
`/api/vin`, `/api/uds/did?did=F190`, `/api/uds/security` (POST), and
`/api/readiness`.

> The HTTP server sets `config.max_uri_handlers = 16` (the IDF default is 8).
> The URI table holds 11 entries; with the default the 9th (`/api/vin`) fails
> to register — `/api/vin` and `/api/uds/*` answer 404 and the raw-CAN TCP
> server (started after the registration loop) never runs.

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

## MQTT remote access

Optional MQTT bridge for remote debugging (menuconfig → **myOBD WiFi/CAN
gateway** → *Enable MQTT remote access*, `CONFIG_WIFI_CAN_MQTT_*`). Set the
broker host/port, username/password, `base_topic` and `device_id`; the password
lives in `sdkconfig`, which is git-ignored.

Topic prefix: `P = <base_topic>/<device_id>` (defaults: `myobd/myobd`).

### Topics

| Topic | Direction | Payload |
|---|---|---|
| `P/online` | board → client (retained, sent on connect and refreshed with every status) | `online`; the LWT publishes `offline` on an unexpected disconnect |
| `P/status` | board → client (retained, every `STATUS_INTERVAL_MS`, default 2 s) | JSON with `online`, `uptime_s`, `rpm/speed/coolant/voltage` + `valid`, `can{state,rx,tx,obd_seen}`, `wifi{ip,connected}`, `ts` |
| `P/can/rx` | board → client | one received CAN frame per message (can-utils syntax, e.g. `7E8#04410C2EE0000000`) |
| `P/can/tx` | client → board | one CAN frame to transmit (can-utils syntax) |
| `P/obd/req` → `P/obd/resp` | client → board → client | req `{"service":"01","pid":"0C"}` → resp `{"ok":true,"service":"01","pid":"0C","hex":"…","decoded":{…}}` |
| `P/dtc/req` → `P/dtc/resp` | client → board → client | req `{}` → resp `{"ok":true,"count":N,"dtcs":["P0171",…]}` |
| `P/dtc/clear` → `P/dtc/clear/resp` | client → board → client | req `{}` → resp `{"ok":true,"cleared":true}` |
| `P/vin/req` → `P/vin/resp` | client → board → client | req `{}` → resp `{"ok":true,"vin":"…"}` |
| `P/uds/did/req` → `P/uds/did/resp` | client → board → client | req `{"did":"F190"}` → resp `{"ok":true,"did":"F190","vin":"…","hex":"…"}` |
| `P/uds/security/req` → `P/uds/security/resp` | client → board → client | req `{"level":3}` → resp `{"ok":true,"unlocked":true}` |
| `P/obd/poll/req` → `P/obd/poll/resp` | client → board → client | req `{"enable":false}` or `{"interval_ms":0}` stops the proactive OBD poller; `{"enable":true}` / `{"interval_ms":N}` resumes; `{}` queries state → resp `{"ok":true,"enabled":bool,"interval_ms":N}` |

Responses are QoS 1, not retained. Failures return `{"ok":false,"error":"…"}`.
VIN/UDS go through the ISO-TP (ISO 15765-2) layer, so multi-frame replies are
reassembled. The UDS SecurityAccess seed→key derivation is a stub (zero key)
with a `TODO` in `main/uds.c`; replace it with the vehicle's algorithm.

### Example (mosquitto)

```sh
B=<broker>; P=<port>; U=<user>; PASS=<password>
# live status + online
mosquitto_sub -h $B -p $P -u $U -P $PASS -v -t 'myobd/myobd/status'
# OBD read (RPM)
mosquitto_sub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/obd/resp'
mosquitto_pub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/obd/req' -m '{"service":"01","pid":"0C"}'
# DTC read / clear
mosquitto_pub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/dtc/req' -m '{}'
mosquitto_pub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/dtc/clear' -m '{}'
# VIN / UDS
mosquitto_pub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/vin/req' -m '{}'
mosquitto_pub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/uds/did/req' -m '{"did":"F190"}'
# stop / resume the proactive OBD poller (runtime, no reflash)
mosquitto_pub -h $B -p $P -u $U -P $PASS -t 'myobd/myobd/obd/poll/req' -m '{"enable":false}'
```

MQTT is plaintext (no TLS).

A ready-to-run remote CLI lives in
[`tools/myobd_mqtt.py`](../../tools/myobd_mqtt.py) (`status`, `online`, `watch`,
`send`, `obd`, `dtc`, `dtc-clear`, `vin`, `did`, `security`, `poll`); it needs
`paho-mqtt` and reads the password from `MQTT_PASSWORD`. Its `watch` command
accepts filters to tame the CAN stream: `--obd-only` (only OBD replies
0x7E8-0x7EF), `--id <hex>` (repeatable, only these CAN ids), and `--can-only`
(hide status/online).

## Limitations

- No display, gauge UI, USB host, or original battery monitoring code.
- TCP has one client at a time and no authentication beyond the AP password.
- The HTTP/TCP servers and MQTT are plaintext (no TLS) on the network.
- UDS SecurityAccess seed→key derivation is a stub (`main/uds.c`); multi-frame
  ISO-TP *transmit* is not implemented (all requests are single-frame).
