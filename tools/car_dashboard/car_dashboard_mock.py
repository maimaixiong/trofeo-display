#!/usr/bin/env python3
"""Generate a 1920x462 four-card automotive gauge mock for the Trofeo display.

This is a UI mock, not the final renderer. It draws four cards with Chinese
titles, circular pointer gauges and live-looking values, then optionally sends
the JPEG to a connected Trofeo display.
"""

from __future__ import annotations

import io
import math
import os
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

W, H = 1920, 462
SCALE = 2  # render at 2x and downsample for anti-aliasing

BASE_DIR = Path(__file__).resolve().parent
REPO_ROOT = BASE_DIR.parents[1]
CJK = os.environ.get("TROFEO_CJK_FONT", "/usr/share/fonts/noto-cjk/NotoSansCJK-VF.otf.ttc")
CJK_REGULAR = int(os.environ.get("TROFEO_CJK_REGULAR_INDEX", "262146"))  # Noto Sans CJK SC Regular
CJK_BOLD = int(os.environ.get("TROFEO_CJK_BOLD_INDEX", "393218"))        # Noto Sans CJK SC Bold

BG = (10, 17, 30)
CARD = (19, 30, 49)
CARD_EDGE = (42, 60, 88)
TRACK = (45, 61, 85)
TEXT = (232, 240, 252)
MUTED = (139, 155, 177)
GOOD = (78, 218, 153)

CARDS = [
    {
        "title": "转速", "unit": "RPM", "value": 2840, "min": 0, "max": 8000,
        "major": [0, 2000, 4000, 6000, 8000], "minor_step": 500,
        "red": (6500, 8000), "accent": (242, 100, 78),
    },
    {
        "title": "车速", "unit": "KM/H", "value": 88, "min": 0, "max": 180,
        "major": [0, 45, 90, 135, 180], "minor_step": 15,
        "red": None, "accent": (78, 190, 255),
    },
    {
        "title": "水温", "unit": "°C", "value": 91, "min": 40, "max": 130,
        "major": [40, 60, 80, 100, 120], "minor_step": 5,
        "red": (110, 130), "accent": (246, 177, 68),
    },
    {
        "title": "电压", "unit": "V", "value": 13.8, "min": 10, "max": 16,
        "major": [10, 12, 14, 16], "minor_step": 0.5,
        "red": (10, 12), "accent": (84, 214, 150),
    },
]
CARD_W, CARD_H = 460, 426
MARGIN_X, MARGIN_Y = 16, 18
START_DEG, SWEEP_DEG = 150.0, 240.0


def s(x):
    return int(round(x * SCALE))


def font(size, bold=False):
    return ImageFont.truetype(CJK, s(size), index=CJK_BOLD if bold else CJK_REGULAR)


def angle_for(value, lo, hi):
    f = max(0.0, min(1.0, (value - lo) / (hi - lo)))
    deg = START_DEG + SWEEP_DEG * f
    rad = math.radians(deg)
    return deg, math.cos(rad), math.sin(rad)


def arc_points(cx, cy, radius, start_deg, end_deg, steps=120):
    pts = []
    for i in range(steps + 1):
        deg = start_deg + (end_deg - start_deg) * i / steps
        rad = math.radians(deg)
        pts.append((s(cx + radius * math.cos(rad)), s(cy + radius * math.sin(rad))))
    return pts


def draw_arc(draw, cx, cy, radius, start_deg, end_deg, color, width):
    if end_deg <= start_deg:
        return
    draw.line(arc_points(cx, cy, radius, start_deg, end_deg),
              fill=color, width=s(width), joint="curve")


def draw_gauge(draw, card_x, card_y, card, value):
    cx = card_x + CARD_W / 2
    cy = card_y + 232
    radius = 126
    label_radius = 91
    lo, hi = card["min"], card["max"]
    accent = card["accent"]

    # Track, active arc, then redline so a low-side red zone is not hidden.
    draw_arc(draw, cx, cy, radius, START_DEG, START_DEG + SWEEP_DEG, TRACK, 9)
    cur_deg = START_DEG + SWEEP_DEG * (value - lo) / (hi - lo)
    draw_arc(draw, cx, cy, radius, START_DEG, cur_deg, accent, 9)
    if card["red"]:
        r0, r1 = card["red"]
        a0 = START_DEG + SWEEP_DEG * (r0 - lo) / (hi - lo)
        a1 = START_DEG + SWEEP_DEG * (r1 - lo) / (hi - lo)
        draw_arc(draw, cx, cy, radius, a0, a1, (244, 63, 76), 9)

    # Ticks and labels.
    major_values = card["major"]
    minor_step = card["minor_step"]
    n = int(round((hi - lo) / minor_step))
    for i in range(n + 1):
        v = lo + i * minor_step
        deg, c, sn = angle_for(v, lo, hi)
        is_major = any(abs(v - m) < 1e-6 for m in major_values)
        inner = 104 if is_major else 111
        outer = 121 if is_major else 118
        x0, y0 = cx + inner * c, cy + inner * sn
        x1, y1 = cx + outer * c, cy + outer * sn
        draw.line([(s(x0), s(y0)), (s(x1), s(y1))],
                  fill=TEXT if is_major else MUTED, width=s(2 if is_major else 1))

    for v in major_values:
        deg, c, sn = angle_for(v, lo, hi)
        x = cx + label_radius * c
        y = cy + label_radius * sn
        label = f"{v:g}"
        draw.text((s(x), s(y)), label, font=font(14), fill=MUTED, anchor="mm")

    # Needle and hub.
    deg = START_DEG + SWEEP_DEG * (value - lo) / (hi - lo)
    rad = math.radians(deg)
    c, sn = math.cos(rad), math.sin(rad)
    tail = 16
    x0, y0 = cx - tail * c, cy - tail * sn
    x1, y1 = cx + 100 * c, cy + 100 * sn
    # dark underlay for legibility
    draw.line([(s(x0), s(y0)), (s(x1), s(y1))], fill=(5, 10, 18), width=s(8))
    draw.line([(s(x0), s(y0)), (s(x1), s(y1))], fill=(250, 252, 255), width=s(4))
    draw.ellipse((s(cx - 10), s(cy - 10), s(cx + 10), s(cy + 10)),
                 fill=(244, 247, 252), outline=accent, width=s(3))
    draw.ellipse((s(cx - 4), s(cy - 4), s(cx + 4), s(cy + 4)), fill=(18, 27, 44))

    # Big value in the open bottom of the dial.
    txt = f"{value:.1f}" if isinstance(value, float) else str(value)
    draw.text((s(cx), s(card_y + 397)), txt, font=font(36, True), fill=TEXT, anchor="mm")


def render():
    img = Image.new("RGB", (s(W), s(H)), BG)
    draw = ImageDraw.Draw(img)

    for i, card in enumerate(CARDS):
        x = MARGIN_X + i * (CARD_W + 16)
        y = MARGIN_Y
        accent = card["accent"]
        draw.rounded_rectangle(
            (s(x), s(y), s(x + CARD_W), s(y + CARD_H)),
            radius=s(20), fill=CARD, outline=CARD_EDGE, width=s(2),
        )
        # Accent tab at the top of the card.
        draw.rounded_rectangle(
            (s(x + 20), s(y + 12), s(x + 86), s(y + 16)),
            radius=s(2), fill=accent,
        )
        # Chinese title and unit.
        draw.text((s(x + 26), s(y + 24)), card["title"],
                  font=font(34, True), fill=TEXT, anchor="lt")
        draw.text((s(x + 28), s(y + 68)), card["unit"],
                  font=font(18), fill=MUTED, anchor="lt")
        # Status lamp in the top-right corner.
        status_color = card.get("status_color", GOOD)
        status_text = card.get("status_text", "正常")
        draw.ellipse((s(x + CARD_W - 94), s(y + 34),
                      s(x + CARD_W - 78), s(y + 50)), fill=status_color)
        draw.text((s(x + CARD_W - 70), s(y + 42)), status_text,
                  font=font(15), fill=MUTED, anchor="lm")
        draw_gauge(draw, x, y, card, card["value"])

    # Subtle outer frame.
    draw.rounded_rectangle((s(4), s(4), s(W - 4), s(H - 4)),
                           radius=s(8), outline=(27, 42, 65), width=s(1))
    return img.resize((W, H), Image.Resampling.LANCZOS)


def make_native(landscape):
    native = Image.new("RGB", (544, 1920), (0, 0, 0))
    native.paste(landscape.rotate(90, expand=True), (0, 0))
    return native


def main():
    out_dir = BASE_DIR / "out"
    out_dir.mkdir(parents=True, exist_ok=True)
    img = render()
    img.save(out_dir / "car_dashboard_mock.png")
    native = make_native(img)
    jpg = io.BytesIO()
    native.save(jpg, "JPEG", quality=92, subsampling=0)
    (out_dir / "car_dashboard_mock_native.jpg").write_bytes(jpg.getvalue())
    print("preview:", out_dir / "car_dashboard_mock.png")
    print("native:", out_dir / "car_dashboard_mock_native.jpg", len(jpg.getvalue()), "bytes")

    if "--send" in sys.argv:
        sys.path.insert(0, str(REPO_ROOT / "host"))
        from trofeo.open_protocol import OpenTrofeoDevice
        with OpenTrofeoDevice() as dev:
            dev.send_jpeg_frame(jpg.getvalue(), hold=True)
        print("sent to display")


if __name__ == "__main__":
    main()
