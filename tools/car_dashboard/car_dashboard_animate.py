#!/usr/bin/env python3
"""Animate the four-card Trofeo automotive gauge mock over USB.

The values are random-walked to make the needles and digits move. Frames are
rendered at 1x and sent as full-screen JPEGs via the public API (FRAME_JPEG).
"""

from __future__ import annotations

import argparse
import io
import math
import random
import sys
import time
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent
REPO_ROOT = BASE_DIR.parents[1]
sys.path.insert(0, str(BASE_DIR))
import car_dashboard_mock as mock

sys.path.insert(0, str(REPO_ROOT / "host"))
from trofeo.open_protocol import OpenTrofeoDevice

WARN = (246, 177, 68)
CRIT = (244, 63, 76)
GOOD = (78, 218, 153)


def set_targets(kind: str) -> float | int:
    if kind == "rpm":
        # Mostly normal driving, occasionally a redline sweep.
        return random.randint(6600, 7800) if random.random() < 0.25 else random.randint(850, 5600)
    if kind == "speed":
        return random.randint(0, 150)
    if kind == "coolant":
        return random.randint(70, 118)
    if kind == "battery":
        return round(random.uniform(11.6, 14.6), 1)
    raise ValueError(kind)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seconds", type=float, default=20.0)
    ap.add_argument("--fps", type=float, default=12.0)
    ap.add_argument("--quality", type=int, default=85)
    args = ap.parse_args()

    # The 2x renderer is prettier but too slow for animation; 1x is native.
    mock.SCALE = 1.0

    kinds = ["rpm", "speed", "coolant", "battery"]
    current = [float(card["value"]) for card in mock.CARDS]
    targets = current[:]
    next_target_time = [0.0] * len(kinds)
    phase = 0.0
    frame_no = 0
    t_start = time.monotonic()
    next_frame = t_start

    with OpenTrofeoDevice() as dev:
        while True:
            now = time.monotonic()
            if now - t_start >= args.seconds:
                break

            # Move the target every 0.8-2.2 s, independently per gauge.
            for i, kind in enumerate(kinds):
                if now >= next_target_time[i]:
                    targets[i] = float(set_targets(kind))
                    next_target_time[i] = now + random.uniform(0.8, 2.2)

            # Frame-rate adaptive smoothing.
            dt = max(0.005, min(0.2, now - (phase or now)))
            phase = now
            tau = [0.18, 0.45, 1.6, 1.2]
            for i in range(len(kinds)):
                alpha = 1.0 - math.exp(-dt / tau[i])
                current[i] += (targets[i] - current[i]) * alpha

            values = []
            for i, kind in enumerate(kinds):
                v = current[i]
                if kind == "battery":
                    values.append(round(v, 1))
                else:
                    values.append(int(round(v)))
            for card, v, kind in zip(mock.CARDS, values, kinds):
                card["value"] = v
                if kind == "rpm":
                    card["status_text"] = "警告" if v > 6500 else "正常"
                    card["status_color"] = WARN if v > 6500 else GOOD
                elif kind == "coolant":
                    card["status_text"] = "警告" if v > 110 else "正常"
                    card["status_color"] = CRIT if v > 118 else (WARN if v > 110 else GOOD)
                elif kind == "battery":
                    card["status_text"] = "警告" if v < 12.0 else "正常"
                    card["status_color"] = CRIT if v < 11.0 else (WARN if v < 12.0 else GOOD)
                else:
                    card["status_text"] = "正常"
                    card["status_color"] = GOOD

            img = mock.render()
            native = mock.make_native(img)
            jpg = io.BytesIO()
            native.save(jpg, "JPEG", quality=args.quality, subsampling=2)
            dev.send_jpeg_frame(jpg.getvalue(), hold=True)
            frame_no += 1

            next_frame += 1.0 / args.fps
            now2 = time.monotonic()
            if next_frame > now2:
                time.sleep(next_frame - now2)

    elapsed = time.monotonic() - t_start
    print(f"frames={frame_no} elapsed={elapsed:.1f}s fps={frame_no / elapsed:.2f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
