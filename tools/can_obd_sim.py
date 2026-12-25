#!/usr/bin/env python3
"""Stand-alone OBD-II responder for the Trofeo CAN dashboard bench test.

The IBMU ESP32 firmware is an OBD-II *client*: it sends requests to 0x7DF and
parses replies from 0x7E8..0x7EF.  A bare cansend() does not drive the gauges;
this script listens for those requests and replies as an ECU with changing RPM,
speed, coolant and battery voltage.

Requires Linux SocketCAN, a CAN interface brought up at 500 kbit/s, and the
can0 interface on the same bus as the IBMU board.  It uses only the Python
standard library; can-utils is not required.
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

PID_COOLANT = 0x05
PID_RPM = 0x0C
PID_SPEED = 0x0D
PID_VOLTAGE = 0x42

FRAME_STRUCT = struct.Struct("=IB3x8s")


def clamp(value: float, low: float, high: float) -> float:
    return low if value < low else high if value > high else value


def values_at(t: float, speed: float = 3.0) -> dict[int, float]:
    """Demo values that move all four needles and occasionally warn."""
    phase = t * 2.0 * math.pi * speed
    rpm = 4200.0 + 3000.0 * math.sin(phase / 8.0)
    speed_kmh = 90.0 + 65.0 * math.sin(phase / 11.0 + 0.7)
    coolant = 99.0 + 17.0 * math.sin(phase / 14.0 + 1.3)
    voltage = 13.1 + 1.2 * math.sin(phase / 9.0 + 0.3)
    return {
        PID_RPM: clamp(rpm, 0.0, 8000.0),
        PID_SPEED: clamp(speed_kmh, 0.0, 180.0),
        PID_COOLANT: clamp(coolant, 40.0, 130.0),
        PID_VOLTAGE: clamp(voltage, 10.0, 16.0),
    }


def reply_payload(pid: int, value: float) -> bytes:
    """Standard OBD-II service 01 positive response payload."""
    if pid == PID_RPM:
        raw = int(round(value * 4.0)) & 0xFFFF
        return bytes((0x04, 0x41, pid, raw >> 8, raw & 0xFF, 0, 0, 0))
    if pid == PID_SPEED:
        return bytes((0x03, 0x41, pid, int(round(value)) & 0xFF, 0, 0, 0, 0))
    if pid == PID_COOLANT:
        return bytes((0x03, 0x41, pid, (int(round(value)) + 40) & 0xFF, 0, 0, 0, 0))
    if pid == PID_VOLTAGE:
        raw = int(round(value * 1000.0)) & 0xFFFF
        return bytes((0x04, 0x41, pid, raw >> 8, raw & 0xFF, 0, 0, 0))
    raise ValueError(pid)


def send_standard(sock: socket.socket, can_id: int, data: bytes) -> None:
    sock.send(FRAME_STRUCT.pack(can_id, len(data), data))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("interface", nargs="?", default="can0", help="SocketCAN interface (default: can0)")
    ap.add_argument("--seconds", type=float, default=0.0, help="Stop after N seconds; 0 = forever")
    ap.add_argument("--speed", type=float, default=3.0,
                    help="Value-animation speed multiplier (default: 3.0; 1.0 = original)")
    args = ap.parse_args()

    start = time.monotonic()
    sock = socket.socket(socket.AF_CAN, socket.SOCK_RAW, CAN_RAW)
    try:
        sock.bind((args.interface,))
    except OSError as exc:
        print(f"cannot bind {args.interface}: {exc}", file=sys.stderr)
        print(f"bring it up first: sudo ip link set {args.interface} type can bitrate 500000 && "
              f"sudo ip link set {args.interface} up", file=sys.stderr)
        return 1

    sock.settimeout(0.25)
    replied = 0
    last_request: dict[int, float] = {}
    print(f"OBD responder on {args.interface}: listening for 0x{OBD_REQUEST_ID:03X}, "
          f"replying as 0x{OBD_REPLY_ID:03X}", flush=True)
    print("Values move with a sine pattern; Ctrl-C stops.", flush=True)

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
            if can_id & CAN_RTR_FLAG or length < 3:
                continue
            can_id &= ~CAN_EFF_FLAG
            if can_id != OBD_REQUEST_ID:
                continue
            if data[1] != 0x01:
                continue
            pid = data[2]
            if pid not in (PID_RPM, PID_SPEED, PID_COOLANT, PID_VOLTAGE):
                continue
            now = time.monotonic()
            # Ignore accidental loops of our own frames or duplicate requests.
            if now - last_request.get(pid, -1.0) < 0.01:
                continue
            last_request[pid] = now
            payload = reply_payload(pid, values_at(now - start, args.speed)[pid])
            send_standard(sock, OBD_REPLY_ID, payload)
            replied += 1
            if replied <= 4:
                print(f"replied pid 0x{pid:02X} at t={now - start:.2f}s", flush=True)
    finally:
        sock.close()
        print(f"stopped after {replied} replies", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
