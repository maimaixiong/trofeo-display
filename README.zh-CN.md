<h1 align="center">myOBD</h1>

<p align="center">基于 ESP32-S3 的 WiFi OBD-II 网关，配套安卓 App</p>

<p align="center">
  <a href="README.md">English</a> · <b>简体中文</b>
</p>

---

**myOBD** 把一块 ESP32-S3 板子变成 WiFi OBD-II 网关，并搭配安卓 App 实时查看车辆数据。

板子从车辆 CAN 总线（500 kbit/s）读取标准 OBD-II 参数，并通过 WiFi 提供。安卓 App
连接到板子，显示仪表盘、实时 CAN 日志，并可发送原始 CAN 帧。

```text
myOBD 安卓 App  ──HTTP :80 / 原始 CAN TCP :3333──►  ESP32-S3 OBD 网关  ──CAN 500 kbit/s──►  车辆 / OBD 模拟器
```

## 包含内容

| 路径 | 说明 |
|---|---|
| [`esp32/wifi_can/`](esp32/wifi_can/) | ESP-IDF 固件——OBD-II → WiFi 网关（HTTP 状态/帧/发送、原始 CAN TCP、串口 CLI、可选的 MQTT 远程诊断）。见其 [README](esp32/wifi_can/README.md)。 |
| [`android/`](android/) | **myOBD** 安卓 App（Kotlin + Compose）：OBD 仪表、CAN 日志、发帧。 |
| [`tools/can_obd_sim.py`](tools/can_obd_sim.py) | 独立 OBD-II 应答器，无需实车即可台架测试。 |
| [`tools/myobd_mqtt.py`](tools/myobd_mqtt.py) | 网关的 MQTT 远程 CLI（status / watch / send / OBD / DTC / VIN / UDS）。 |

## 快速开始

1. **烧录网关。** 构建并烧录 [`esp32/wifi_can`](esp32/wifi_can/) 到 ESP32-S3
   （见其 [README](esp32/wifi_can/README.md)）。在 `menuconfig` → *myOBD WiFi/CAN
   gateway* 设置 WiFi（AP 或 STA 模式）。
2. **安装 App。** 构建 [`android/`](android/)，把 APK 装到同一网络下的安卓手机。
3. **连接。** 打开 myOBD，输入板子 IP，点 **Connect**。仪表盘显示转速/车速/水温/
   电压，**Log** 滚动原始 CAN 帧，**Send** 发送帧。

## 无实车台架测试

[`tools/can_obd_sim.py`](tools/can_obd_sim.py) 通过 SocketCAN/Kvaser 应答 OBD-II
请求，可在桌面上联调网关与 App：

```sh
python3 tools/can_obd_sim.py --can can0
```

## 远程 MQTT 诊断

固件可选地把 OBD/CAN 数据和 OBD 诊断（实时 PID、DTC 读/清、VIN、UDS）桥接到
MQTT，方便远程调试。话题列表、负载格式和示例见固件
[README](esp32/wifi_can/README.md#mqtt-remote-access)。

## 构建

- **网关固件**——ESP-IDF v5.x，target `esp32s3`；见
  [esp32/wifi_can/README.md](esp32/wifi_can/README.md)。
- **安卓 App**——Android Studio 或 Gradle：
  `cd android && ./gradlew :app:assembleDebug` →
  `android/app/build/outputs/apk/debug/app-debug.apk`。

## 说明

- HTTP/TCP 服务在本地 WiFi 网络上是明文的。
- OBD-II 轮询覆盖转速（`0x0C`）、车速（`0x0D`）、水温（`0x05`）和控制模块电压
  （`0x42`）；解码器也会解析总线上观察到的任何标准 OBD-II 响应。
