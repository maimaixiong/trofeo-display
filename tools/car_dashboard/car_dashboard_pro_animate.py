#!/usr/bin/env python3
"""Random-value animation for the Pro automotive gauge mock."""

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
sys.path.insert(0, str(REPO_ROOT / "host"))

import car_dashboard_pro as pro
from trofeo.open_protocol import OpenTrofeoDevice


def set_targets(kind: str):
    if kind == "rpm":
        return random.randint(6600, 7800) if random.random() < 0.25 else random.randint(850, 5600)
    if kind == "speed":
        return random.randint(0, 150)
    if kind == "coolant":
        return random.randint(70, 118)
    if kind == "battery":
        return round(random.uniform(11.6, 14.6), 1)
    raise ValueError(kind)


def ease_in_out(x: float) -> float:
    x = max(0.0, min(1.0, x))
    return 3 * x * x - 2 * x * x * x


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seconds", type=float, default=20.0)
    ap.add_argument("--fps", type=float, default=20.0)
    ap.add_argument("--quality", type=int, default=85)
    ap.add_argument("--startup", type=float, default=3.0,
                    help="Needle sweep duration at start; 0 disables")
    ap.add_argument("--pulse-hz", type=float, default=1.5)
    args = ap.parse_args()

    kinds = ["rpm", "speed", "coolant", "battery"]
    cards = {c["key"]: c for c in pro.CARDS}
    dashboard = pro.ProDashboard(scale=1.0)
    current = {c["key"]: float(c["value"]) for c in pro.CARDS}
    targets = dict(current)
    next_target = {k: 0.0 for k in kinds}
    initial_frac = {
        k: (current[k] - cards[k]["min"]) / (cards[k]["max"] - cards[k]["min"])
        for k in kinds
    }
    phase = 0.0
    random_started = False
    frames = 0
    t0 = time.monotonic()
    next_frame = t0

    with OpenTrofeoDevice() as dev:
        while True:
            now = time.monotonic()
            if now - t0 >= args.seconds:
                break

            t = now - t0
            pulse = 0.5 + 0.5 * math.sin(t * 2.0 * math.pi * args.pulse_hz)

            if args.startup > 0 and t < args.startup:
                # Classic cluster self-test: all needles sweep to maximum, hold,
                # then settle back to the initial values.
                if t < 0.3:
                    p, back = 0.0, None
                elif t < 1.5:
                    p, back = ease_in_out((t - 0.3) / 1.2), None
                elif t < 1.85:
                    p, back = 1.0, None
                else:
                    p, back = 1.0, ease_in_out((t - 1.85) / max(0.01, args.startup - 1.85))
                for kind in kinds:
                    c = cards[kind]
                    pk = p if back is None else 1.0 + (initial_frac[kind] - 1.0) * back
                    current[kind] = c["min"] + (c["max"] - c["min"]) * pk
                phase = now
            else:
                if not random_started:
                    random_started = True
                    targets = dict(current)
                    for kind in kinds:
                        next_target[kind] = now + random.uniform(0.8, 2.2)
                    phase = now
                for kind in kinds:
                    if now >= next_target[kind]:
                        targets[kind] = float(set_targets(kind))
                        next_target[kind] = now + random.uniform(0.8, 2.2)

                dt = max(0.005, min(0.2, now - phase)) if phase else 0.005
                phase = now
                taus = {"rpm": 0.18, "speed": 0.45, "coolant": 1.6, "battery": 1.2}
                for kind in kinds:
                    alpha = 1.0 - math.exp(-dt / taus[kind])
                    current[kind] += (targets[kind] - current[kind]) * alpha

            values = {}
            for kind in kinds:
                v = current[kind]
                values[kind] = round(v, 1) if kind == "battery" else int(round(v))

            img = dashboard.render(values, pulse=pulse)
            native = pro.make_native(img)
            jpg = io.BytesIO()
            native.save(jpg, "JPEG", quality=args.quality, subsampling=2)
            dev.send_jpeg_frame(jpg.getvalue(), hold=True)
            frames += 1

            next_frame += 1.0 / args.fps
            left = next_frame - time.monotonic()
            if left > 0:
                time.sleep(left)

    elapsed = time.monotonic() - t0
    print(f"frames={frames} elapsed={elapsed:.1f}s fps={frames / elapsed:.2f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
