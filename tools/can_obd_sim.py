#!/usr/bin/env python3
"""Stand-alone OBD-II responder for the myOBD CAN/OBD bench test.

The IBMU ESP32 firmware is an OBD-II *client*: it sends requests to 0x7DF and
parses replies from 0x7E8..0x7EF.  A bare cansend() does not drive the gauges;
this script listens for those requests and replies as an ECU.

It answers:
  * service 01  current data -- the four dashboard PIDs (RPM, speed, coolant,
    voltage) plus extra PIDs the app can query on demand (engine load, throttle,
    intake temp, MAF, fuel level, fuel rate, distance) and the readiness PID
    0x01 monitor bitmap;
  * service 03  show stored DTCs (two demo codes);
  * service 04  clear DTCs (acknowledgement);
  * service 09  PID 02 -- the VIN, returned as a multi-frame ISO-TP reply
    (ISO 15765-2: first-frame / flow-control / consecutive frames);
  * UDS 0x22    ReadDataByIdentifier -- F190 returns the demo VIN (multi-frame
    ISO-TP), a couple of other DIDs return a few demo bytes, unknown DIDs get
    a negative response;
  * UDS 0x27    SecurityAccess -- requestSeed returns a demo seed and sendKey
    accepts any key (the firmware's derivation algorithm is a stub).

Values move with a sine pattern so the needles breathe. Requires Linux
SocketCAN and a can0 interface at 500 kbit/s on the same bus as the board.
Standard library only; can-utils is not required.
"""

from __future__ import annotations

import argparse
import math
import signal
import socket
import struct
import sys
import time

CAN_RAW = getattr(socket, "CAN_RAW", 1)
CAN_EFF_FLAG = 0x80000000
CAN_RTR_FLAG = 0x40000000
OBD_REQUEST_ID = 0x7DF
OBD_REPLY_ID = 0x7E8
# Tester->ECU physical address for the ECU that replies on OBD_REPLY_ID
# (ISO 15765-4: 0x7E0..0x7E7 map to 0x7E8..0x7EF). Flow control for a
# multi-frame reply goes here; 0x7DF is also accepted for older firmware.
OBD_FLOW_CONTROL_ID = OBD_REPLY_ID - 8  # 0x7E0

# Service 01 PIDs this responder knows how to answer.
PID_READINESS = 0x01
PID_ENGINE_LOAD = 0x04
PID_COOLANT = 0x05
PID_RPM = 0x0C
PID_SPEED = 0x0D
PID_INTAKE_TEMP = 0x0F
PID_MAF = 0x10
PID_THROTTLE = 0x11
PID_FUEL_LEVEL = 0x2F
PID_DISTANCE = 0x31
PID_VOLTAGE = 0x42
PID_FUEL_RATE = 0x5E

DATA_PIDS = {
    PID_RPM, PID_SPEED, PID_COOLANT, PID_VOLTAGE, PID_ENGINE_LOAD,
    PID_THROTTLE, PID_INTAKE_TEMP, PID_MAF, PID_FUEL_LEVEL, PID_FUEL_RATE,
    PID_DISTANCE,
}

FRAME_STRUCT = struct.Struct("=IB3x8s")


def clamp(value: float, low: float, high: float) -> float:
    return low if value < low else high if value > high else value


def demo_values(t: float, speed: float) -> dict[int, float]:
    """Physical values for every animated PID at time t."""
    phase = t * 2.0 * math.pi * speed
    return {
        PID_RPM: clamp(4200.0 + 3000.0 * math.sin(phase / 8.0), 0.0, 8000.0),
        PID_SPEED: clamp(90.0 + 65.0 * math.sin(phase / 11.0 + 0.7), 0.0, 180.0),
        PID_COOLANT: clamp(99.0 + 17.0 * math.sin(phase / 14.0 + 1.3), 40.0, 130.0),
        PID_VOLTAGE: clamp(13.1 + 1.2 * math.sin(phase / 9.0 + 0.3), 10.0, 16.0),
        PID_ENGINE_LOAD: clamp(38.0 + 30.0 * math.sin(phase / 7.0 + 0.2), 0.0, 100.0),
        PID_THROTTLE: clamp(26.0 + 24.0 * math.sin(phase / 6.0 + 1.1), 0.0, 100.0),
        PID_INTAKE_TEMP: clamp(28.0 + 8.0 * math.sin(phase / 16.0 + 0.5), -40.0, 90.0),
        PID_MAF: clamp(12.0 + 10.0 * math.sin(phase / 9.0 + 0.9), 0.0, 120.0),
        PID_FUEL_LEVEL: clamp(62.0 + 6.0 * math.sin(phase / 40.0), 0.0, 100.0),
        PID_FUEL_RATE: clamp(4.5 + 3.0 * math.sin(phase / 10.0 + 0.4), 0.0, 30.0),
        PID_DISTANCE: 12345.0 + (t % 3600.0),
    }


def _svc01(count: int, pid: int, *payload: int) -> bytes:
    """Build a service-01 positive response in the bench frame layout:
    [byte-count, 0x41, pid, data...]. Trailing bytes are zero padding."""
    body = bytes((count, 0x41, pid, *payload))
    return body + bytes(8 - len(body))


def encode_pid(pid: int, value: float) -> bytes:
    """Encode one physical value into its service-01 response payload."""
    if pid == PID_RPM:
        raw = int(round(value * 4.0)) & 0xFFFF
        return _svc01(4, pid, raw >> 8, raw & 0xFF)
    if pid == PID_SPEED:
        return _svc01(3, pid, int(round(value)) & 0xFF)
    if pid == PID_COOLANT:
        return _svc01(3, pid, (int(round(value)) + 40) & 0xFF)
    if pid == PID_VOLTAGE:
        raw = int(round(value * 1000.0)) & 0xFFFF
        return _svc01(4, pid, raw >> 8, raw & 0xFF)
    if pid in (PID_ENGINE_LOAD, PID_THROTTLE, PID_FUEL_LEVEL):
        return _svc01(3, pid, int(round(value * 255.0 / 100.0)) & 0xFF)
    if pid == PID_INTAKE_TEMP:
        return _svc01(3, pid, (int(round(value)) + 40) & 0xFF)
    if pid == PID_MAF:
        raw = int(round(value * 100.0)) & 0xFFFF
        return _svc01(4, pid, raw >> 8, raw & 0xFF)
    if pid == PID_FUEL_RATE:
        raw = int(round(value * 20.0)) & 0xFFFF
        return _svc01(4, pid, raw >> 8, raw & 0xFF)
    if pid == PID_DISTANCE:
        raw = int(round(value)) & 0xFFFF
        return _svc01(4, pid, raw >> 8, raw & 0xFF)
    if pid == PID_READINESS:
        # 4-byte monitor bitmap; demo shows a couple of monitors complete.
        return _svc01(5, pid, 0x81, 0x00, 0x00, 0x00)
    raise ValueError(f"pid 0x{pid:02X}")


def dtc_response() -> bytes:
    """Service 03 positive response: [_, 0x43, n, dtc...] with two demo codes
    (P0171 = 01 71, P0300 = 03 00)."""
    dtcs = [(0x01, 0x71), (0x03, 0x00)]
    body = bytes((0x06, 0x43, len(dtcs)))
    for hi, lo in dtcs:
        body += bytes((hi, lo))
    return body + bytes(8 - len(body))


def clear_response() -> bytes:
    """Service 04 positive acknowledgement: [_, 0x44, ...]."""
    body = bytes((0x01, 0x44))
    return body + bytes(8 - len(body))


def send_standard(sock: socket.socket, can_id: int, data: bytes) -> None:
    sock.send(FRAME_STRUCT.pack(can_id, len(data), data))


# --- ISO-TP (ISO 15765-2) framing for multi-byte replies --------------------

DEMO_VIN = b"5" + b"X" * 11 + b"12345"  # 17-character demo VIN


def wait_for_flow_control(sock: socket.socket, timeout: float = 1.0):
    """Block until the tester's flow-control frame arrives.

    The FC arrives on the ECU's physical request address (0x7E0, ISO 15765-4)
    with PCI type 0x3; the functional 0x7DF is also accepted for older
    firmware. Returns ``(found, stmin_seconds)``."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            raw = sock.recv(FRAME_STRUCT.size)
        except socket.timeout:
            continue
        if len(raw) != FRAME_STRUCT.size:
            continue
        can_id, length, data = FRAME_STRUCT.unpack(raw)
        if can_id & CAN_RTR_FLAG:
            continue
        can_id &= ~CAN_EFF_FLAG
        if can_id not in (OBD_FLOW_CONTROL_ID, OBD_REQUEST_ID) or length < 1 or (data[0] >> 4) != 3:
            continue  # not a flow-control frame; keep waiting
        st = data[1] if length >= 2 else 0
        if st <= 0x7F:
            return True, st / 1000.0
        if 0xF1 <= st <= 0xF9:
            return True, (st - 0xF0) / 1000.0
        return True, 0.0
    return False, 0.0


def send_iso_tp(sock: socket.socket, payload: bytes) -> bool:
    """Send *payload* from the ECU (0x7E8) using ISO-TP.

    Payloads of up to 7 bytes go out as a single frame; longer payloads use
    first-frame -> wait for flow control -> consecutive frames (SN toggling
    1,0,1,0...). Returns False if no flow control arrived for a multi-frame
    reply."""
    total = len(payload)
    if total <= 7:
        frame = bytes((total, *payload)) + bytes(7 - total)
        send_standard(sock, OBD_REPLY_ID, frame)
        return True
    ff = bytes((0x10 | ((total >> 8) & 0x0F), total & 0xFF, *payload[:6]))
    send_standard(sock, OBD_REPLY_ID, ff)
    found, delay = wait_for_flow_control(sock)
    if not found:
        print("ISO-TP: no flow control; aborting multi-frame reply",
              file=sys.stderr)
        return False
    sn = 1
    offset = 6
    while offset < total:
        chunk = payload[offset:offset + 7]
        send_standard(sock, OBD_REPLY_ID, bytes((0x20 | sn, *chunk)))
        offset += len(chunk)
        sn ^= 1
        if delay > 0:
            time.sleep(delay)
    return True


# --- UDS (ISO 14229) demo responders ----------------------------------------

UDS_VIN_DID = 0xF190
UDS_EXTRA_DIDS = (0x0100, 0xF100)  # answered with a few demo bytes


def uds_did_payload(did: int) -> bytes:
    """ReadDataByIdentifier (0x22) response payload (service byte first)."""
    if did == UDS_VIN_DID:
        # [0x62, 0xF1, 0x90, VIN x17] = 20 bytes -> ISO-TP multi-frame.
        return bytes((0x62, 0xF1, 0x90)) + DEMO_VIN
    if did in UDS_EXTRA_DIDS:
        # A few demo bytes -> single frame.
        return bytes((0x62, did >> 8, did & 0xFF, 0xAA, 0xBB, 0xCC))
    # Unknown DID -> negative response, NRC 0x31 (requestOutOfRange).
    return bytes((0x7F, 0x22, 0x31))


def uds_security_payload(sub: int) -> bytes:
    """SecurityAccess (0x27) response payload. Odd sub = requestSeed, even
    sub = sendKey. The key is accepted unconditionally (the firmware's
    seed->key derivation is a stub)."""
    if sub % 2 == 1:  # requestSeed: hand back a 4-byte demo seed.
        seed = struct.pack(
            ">I", (int(time.monotonic() * 1000) ^ 0x5A5A5A5A) & 0xFFFFFFFF)
        return bytes((0x67, sub, *seed))
    if sub >= 2:  # sendKey: accept any key.
        return bytes((0x67, sub))
    return bytes((0x7F, 0x27, 0x12))  # subFunctionUnsupported


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("interface", nargs="?", default="can0",
                    help="SocketCAN interface (default: can0)")
    ap.add_argument("--seconds", type=float, default=0.0,
                    help="Stop after N seconds; 0 = forever")
    ap.add_argument("--speed", type=float, default=3.0,
                    help="Value-animation speed multiplier (default: 3.0)")
    args = ap.parse_args()

    start = time.monotonic()
    sock = socket.socket(socket.AF_CAN, socket.SOCK_RAW, CAN_RAW)
    try:
        sock.bind((args.interface,))
    except OSError as exc:
        print(f"cannot bind {args.interface}: {exc}", file=sys.stderr)
        print("bring it up first: sudo ip link set "
              f"{args.interface} type can bitrate 500000 && sudo ip link set "
              f"{args.interface} up", file=sys.stderr)
        return 1

    sock.settimeout(0.25)
    replied = 0
    last_request: dict[tuple[int, int], float] = {}
    print(f"OBD responder on {args.interface}: listening for 0x{OBD_REQUEST_ID:03X}, "
          f"replying as 0x{OBD_REPLY_ID:03X}", flush=True)
    print("Answers svc 01 (11 PIDs + readiness), svc 03 (DTCs), svc 04 (clear), "
          "svc 09 (VIN, ISO-TP), UDS 0x22/0x27. Ctrl-C stops.", flush=True)

    stop = False

    def on_signal(_signum, _frame):
        nonlocal stop
        stop = True

    signal.signal(signal.SIGINT, on_signal)
    signal.signal(signal.SIGTERM, on_signal)

    try:
        while not stop:
            if args.seconds > 0.0 and time.monotonic() - start >= args.seconds:
                break
            try:
                raw = sock.recv(FRAME_STRUCT.size)
            except socket.timeout:
                continue
            if len(raw) != FRAME_STRUCT.size:
                continue
            can_id, length, data = FRAME_STRUCT.unpack(raw)
            if can_id & CAN_RTR_FLAG or length < 2:
                continue
            can_id &= ~CAN_EFF_FLAG
            if can_id != OBD_REQUEST_ID:
                continue

            now = time.monotonic()
            reply: bytes | None = None    # pre-framed single OBD frame
            payload: bytes | None = None  # ISO-TP payload (single or multi)
            label = ""

            if data[0] == 0x02 and length >= 3:
                # OBD-framed request: [0x02, mode, pid]
                mode = data[1]
                label = f"mode 0x{mode:02X}"
                if mode == 0x01:
                    pid = data[2]
                    if pid == PID_READINESS:
                        reply = encode_pid(PID_READINESS, 0.0)
                    elif pid in DATA_PIDS:
                        key = (mode, pid)
                        if now - last_request.get(key, -1.0) < 0.01:
                            continue
                        last_request[key] = now
                        reply = encode_pid(
                            pid, demo_values(now - start, args.speed)[pid])
                elif mode == 0x03:
                    reply = dtc_response()
                elif mode == 0x04:
                    reply = clear_response()
                elif mode == 0x09 and data[2] == 0x02:
                    # VIN: [0x49, 0x02, 0x01, VIN x17] -> ISO-TP multi-frame.
                    payload = bytes((0x49, 0x02, 0x01)) + DEMO_VIN
            elif data[0] == 0x22 and length >= 3:
                # UDS ReadDataByIdentifier: [0x22, did_hi, did_lo]
                payload = uds_did_payload((data[1] << 8) | data[2])
                label = "UDS 0x22"
            elif data[0] == 0x27 and length >= 2:
                # UDS SecurityAccess: [0x27, sub-function]
                payload = uds_security_payload(data[1])
                label = "UDS 0x27"

            if payload is not None:
                if send_iso_tp(sock, payload):
                    replied += 1
                    if replied <= 12:
                        print(f"replied {label} at t={now - start:.2f}s",
                              flush=True)
            elif reply is not None:
                send_standard(sock, OBD_REPLY_ID, reply)
                replied += 1
                if replied <= 12:
                    print(f"replied {label} at t={now - start:.2f}s",
                          flush=True)
    finally:
        sock.close()
        print(f"stopped after {replied} replies", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
