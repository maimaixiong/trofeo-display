<h1 align="center">myOBD</h1>

<p align="center">WiFi OBD-II gateway on an ESP32-S3, with an Android companion app</p>

<p align="center">
  <b>English</b> · <a href="README.zh-CN.md">简体中文</a>
</p>

---

**myOBD** turns an ESP32-S3 board into a WiFi OBD-II gateway and pairs it with an
Android app to watch your car's live data.

The board reads standard OBD-II parameters off the vehicle CAN bus (500 kbit/s)
and serves them over WiFi. The Android app connects to the board and shows the
gauges, a live CAN log, and lets you send raw CAN frames.

```text
myOBD Android app  ──HTTP :80 / raw CAN TCP :3333──►  ESP32-S3 OBD gateway  ──CAN 500 kbit/s──►  vehicle / OBD simulator
```

## What's in the box

| Path | What it is |
|---|---|
| [`esp32/wifi_can/`](esp32/wifi_can/) | ESP-IDF firmware — the OBD-II → WiFi gateway (HTTP status/frames/send, raw CAN TCP, serial console CLI, optional MQTT remote diagnostics). See its [README](esp32/wifi_can/README.md). |
| [`android/`](android/) | **myOBD** Android app (Kotlin + Compose): OBD gauges, CAN log, frame sender. |
| [`tools/can_obd_sim.py`](tools/can_obd_sim.py) | Stand-alone OBD-II responder for bench testing without a car. |
| [`tools/myobd_mqtt.py`](tools/myobd_mqtt.py) | MQTT remote CLI for the gateway (status / watch / send / OBD / DTC / VIN / UDS). |

## Quick start

1. **Flash the gateway.** Build and flash [`esp32/wifi_can`](esp32/wifi_can/) to the
   ESP32-S3 (see its [README](esp32/wifi_can/README.md)). Set WiFi in `menuconfig`
   → *myOBD WiFi/CAN gateway* (AP or STA mode).
2. **Install the app.** Build [`android/`](android/) and install the APK on an
   Android phone joined to the same network.
3. **Connect.** Open myOBD, type the board's IP, tap **Connect**. The dashboard
   shows RPM / speed / coolant / voltage, **Log** streams raw CAN frames, and
   **Send** transmits a frame.

## Bench testing without a car

[`tools/can_obd_sim.py`](tools/can_obd_sim.py) answers OBD-II requests over
SocketCAN/Kvaser so you can exercise the gateway and app on a desk:

```sh
python3 tools/can_obd_sim.py --can can0
```

## Remote MQTT diagnostics

The firmware can optionally bridge OBD/CAN and OBD diagnostics (live PID reads,
DTC read/clear, VIN, UDS) over MQTT for remote debugging. See the firmware
[README](esp32/wifi_can/README.md#mqtt-remote-access) for the topic list,
payloads and examples.

## Building

- **Gateway firmware** — ESP-IDF v5.x, target `esp32s3`; see
  [esp32/wifi_can/README.md](esp32/wifi_can/README.md).
- **Android app** — Android Studio or Gradle:
  `cd android && ./gradlew :app:assembleDebug` →
  `android/app/build/outputs/apk/debug/app-debug.apk`.

## Notes

- The HTTP/TCP services are plaintext on your local WiFi network.
- OBD-II polling covers RPM (`0x0C`), speed (`0x0D`), coolant (`0x05`) and
  control-module voltage (`0x42`); the decoder also picks up any standard
  OBD-II response it observes on the bus.
