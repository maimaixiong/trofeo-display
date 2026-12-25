#!/usr/bin/env python3
"""Animated demo for the Pro automotive gauge dashboard.

Supports:
- startup needle sweep with a temporary background color wash
- random driving values
- pulsing / blinking / double-flash warning rhythm
- theme selection and optional automatic theme cycling
- repeating cycles (--loop)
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


def warning_wave(t: float, hz: float, rhythm: str) -> float:
    if rhythm == "pulse":
        return 0.5 + 0.5 * math.sin(t * 2.0 * math.pi * hz)
    phase = (t * hz) % 1.0
    if rhythm == "blink":
        return 1.0 if phase < 0.5 else 0.0
    if rhythm == "double":
        return 1.0 if (phase < 0.10 or 0.20 <= phase < 0.32) else 0.0
    raise ValueError(rhythm)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seconds", type=float, default=30.0, help="Seconds per cycle")
    ap.add_argument("--fps", type=float, default=20.0)
    ap.add_argument("--quality", type=int, default=85)
    ap.add_argument("--startup", type=float, default=3.0,
                    help="Needle sweep duration at each cycle; 0 disables")
    ap.add_argument("--pulse-hz", type=float, default=1.5)
    ap.add_argument("--rhythm", choices=("pulse", "blink", "double"), default="pulse",
                    help="Warning flash rhythm")
    ap.add_argument("--theme", choices=pro.THEME_NAMES, default="cyber")
    ap.add_argument("--layout", choices=pro.LAYOUT_NAMES, default="asym")
    ap.add_argument("--theme-cycle", type=float, default=0.0,
                    help="Seconds between automatic theme switches; 0=off")
    ap.add_argument("--loop", action="store_true", help="Repeat the animation cycles")
    ap.add_argument("--cycles", type=int, default=0,
                    help="Number of cycles with --loop; 0=infinite")
    args = ap.parse_args()

    kinds = ["rpm", "speed", "coolant", "battery"]
    cards = {c["key"]: c for c in pro.CARDS}
    initial = {c["key"]: float(c["value"]) for c in pro.CARDS}
    initial_frac = {
        k: (initial[k] - cards[k]["min"]) / (cards[k]["max"] - cards[k]["min"])
        for k in kinds
    }

    theme_order = list(pro.THEME_NAMES)
    start = theme_order.index(args.theme)
    theme_order = theme_order[start:] + theme_order[:start]
    if args.theme_cycle <= 0:
        theme_order = [args.theme]
    dashboards = {
        name: pro.ProDashboard(scale=1.0, theme=name, layout=args.layout)
        for name in theme_order
    }

    frames_total = 0
    cycles = 0
    start_all = time.monotonic()
    try:
        with OpenTrofeoDevice() as dev:
            while True:
                cycle_start = time.monotonic()
                next_frame = cycle_start
                current = dict(initial)
                targets = dict(initial)
                next_target = {k: 0.0 for k in kinds}
                phase = 0.0
                random_started = False

                while True:
                    now = time.monotonic()
                    if now - cycle_start >= args.seconds:
                        break

                    t = now - cycle_start
                    pulse = warning_wave(t, args.pulse_hz, args.rhythm)
                    startup_glow = 0.0

                    if args.startup > 0 and t < args.startup:
                        if t < 0.3:
                            p, back = 0.0, None
                        elif t < 1.5:
                            p, back = ease_in_out((t - 0.3) / 1.2), None
                        elif t < 1.85:
                            p, back = 1.0, None
                        else:
                            p, back = 1.0, ease_in_out(
                                (t - 1.85) / max(0.01, args.startup - 1.85)
                            )
                        for kind in kinds:
                            c = cards[kind]
                            pk = p if back is None else 1.0 + (initial_frac[kind] - 1.0) * back
                            current[kind] = c["min"] + (c["max"] - c["min"]) * pk
                        startup_glow = p if back is None else 1.0 - back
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

                    values = {
                        kind: (round(current[kind], 1) if kind == "battery"
                               else int(round(current[kind])))
                        for kind in kinds
                    }

                    theme_name = args.theme
                    if args.theme_cycle > 0:
                        elapsed_all = time.monotonic() - start_all
                        theme_name = theme_order[
                            int(elapsed_all / args.theme_cycle) % len(theme_order)
                        ]
                    img = dashboards[theme_name].render(
                        values, pulse=pulse, startup=startup_glow
                    )
                    native = pro.make_native(img)
                    jpg = io.BytesIO()
                    native.save(jpg, "JPEG", quality=args.quality, subsampling=2)
                    dev.send_jpeg_frame(jpg.getvalue(), hold=True)
                    frames_total += 1

                    next_frame += 1.0 / args.fps
                    left = next_frame - time.monotonic()
                    if left > 0:
                        time.sleep(left)

                cycles += 1
                if not args.loop:
                    break
                if args.cycles and cycles >= args.cycles:
                    break
    except KeyboardInterrupt:
        print("interrupted")

    elapsed = time.monotonic() - start_all
    print(f"cycles={cycles} frames={frames_total} elapsed={elapsed:.1f}s "
          f"fps={frames_total / max(elapsed, 1e-9):.2f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
