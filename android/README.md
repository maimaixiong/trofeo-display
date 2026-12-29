# Trofeo Connect (Android)

A Kotlin + Jetpack Compose app for the Trofeo WiFi devices on the
`wifi-can-debug` branch. It speaks **both** firmware protocols:

| Device firmware | Protocol | What the app does |
|---|---|---|
| `esp32/wifi_can` (CAN debug gateway) | HTTP `:80` + TCP `:3333` | status, OBD-II gauges, raw CAN log, send frames |
| `esp32/wifi_bridge` (display bridge) | TCP `:5410`, binary TDOF | ping / info / brightness / test pattern / fill |

```
Phone (Trofeo Connect)
   │  Wi-Fi (same LAN, or the board's AP)
   ├── CAN debug gateway ── HTTP /api/status, /api/frames, /api/send
   │                        └─ CAN 500 kbit/s ── vehicle / Kvaser / OBD simulator
   └── Display bridge ────── TCP :5410 TDOF ── USB OTG ── Trofeo Vision display
```

## Build and run

1. Open the `android/` folder in **Android Studio** (Ladybug or newer).
   It syncs Gradle 8.11.1 / AGP 8.7.3 / Kotlin 2.0.21 automatically.
   - If you prefer the command line, run `gradle wrapper --gradle-version 8.11.1`
     once inside `android/` to generate the wrapper, then `./gradlew :app:assembleDebug`.
2. Use a physical device or emulator on the **same Wi-Fi network** as the board
   (or connected to the board's AP). The emulator can reach the board's AP only
   if the host machine is on it; a physical phone is the reliable choice.
3. Run the `app` configuration.

No `local.properties` is committed; Android Studio creates it with your SDK path.

## Use

### Connection screen
- Pick **CAN debug** or **Display bridge**.
- Enter the board IP (e.g. `192.168.4.1` for AP mode, or the DHCP address for
  STA mode). You may append a port (`192.168.4.1:8080`); defaults are 80 for the
  CAN gateway HTTP API and 5410 for the display bridge.
- Tap **Connect**. A wrong host fails fast with an error message.

### CAN debug gateway
- **Dashboard** — polls `/api/status` every 500 ms: WiFi/CAN state, RX/TX/error
  counters, and live OBD-II RPM / speed / coolant / voltage cards.
- **Log** — polls `/api/frames?after=<seq>`, newest first, with a Clear button.
- **Send** — type a can-utils frame (`7DF#02010C0000000000`) and POST it to
  `/api/send`. Preset buttons for the four OBD-II PIDs are included.

### Display bridge
- **Ping** verifies the bridge and screen answer (TDOF `PING`).
- **Read info** decodes the `INFO` reply (width/height/brightness/FPS).
- **Brightness** slider sends `SET_BRIGHTNESS` (0–100%).
- **Test pattern / Animated** send `TEST_PATTERN`.
- **Fill color** swatches send `FILL` with an RGB565 color.

Full JPEG / rectangle frame streaming to the display is **not** implemented yet;
that is the natural next step (it needs a JPEG encoder and the pipelined
`RECT_JPEG`/`PRESENT` flow from `host/trofeo/net_device.py`).

## Project layout

```
app/src/main/java/com/trofeo/connect/
  model/      data classes + can-utils and TDOF codecs + JSON parsers
  net/        CanGatewayClient (HTTP), TdofClient (raw TCP TDOF)
  data/       TrofeoRepository (connection state, polling, actions)
  vm/         MainViewModel
  ui/         ConnectionScreen, theme, can/*, display/*
  MainActivity.kt
app/src/test/ JVM unit tests for the can-utils and TDOF codecs
```

## Protocol notes

- **CAN gateway JSON** matches `esp32/wifi_can/main/web.c`:
  `/api/status` returns `uptime_ms`, `ports`, `wifi`, `can`, `obd`;
  `/api/frames` returns an array of `{seq, ms, id, ext, rtr, dlc, data}`;
  `/api/send` takes a can-utils text body.
- **TDOF** matches `host/trofeo/open_protocol.py`: 512-byte little-endian command
  header (`TDOF` magic, cmd, flags, seq, payload_len, arg0..3), 64-byte reply
  (`TDOR` magic). The bridge returns status `0x00FE` when the screen did not
  answer; the app surfaces that as an error.

## Limitations

- Plaintext HTTP/TCP on the local network; no authentication beyond the AP
  password. Use on a trusted network.
- The CAN log uses HTTP polling (same as the firmware web UI), not the TCP
  `:3333` stream; the TCP client can be added later if live streaming is wanted.
- AP and STA are compile-time firmware modes; the app just connects to whatever
  address the board ends up with.
