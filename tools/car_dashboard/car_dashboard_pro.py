#!/usr/bin/env python3
"""A more dramatic four-card pointer-gauge automotive UI mock.

Design goals:
- deep carbon/glass dashboard, chrome gauge bezels, neon arcs
- tapered illuminated needles and large Rajdhani digits
- Chinese titles (Noto Sans CJK SC), status lamps
- a cached static base so the animated version can update quickly

This is still a host-rendered mock; the display firmware's built-in dashboard
does not draw needles or Chinese text.
"""

from __future__ import annotations

import io
import math
import os
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 1920, 462
BASE_DIR = Path(__file__).resolve().parent
FONT_DIR = BASE_DIR / "fonts"
CJK = os.environ.get("TROFEO_CJK_FONT", "/usr/share/fonts/noto-cjk/NotoSansCJK-VF.otf.ttc")
CJK_REGULAR = int(os.environ.get("TROFEO_CJK_REGULAR_INDEX", "262146"))
CJK_BOLD = int(os.environ.get("TROFEO_CJK_BOLD_INDEX", "393218"))

BG_TOP = (3, 6, 12)
BG_BOTTOM = (7, 13, 24)
CARD = (9, 15, 27)
CARD_HI = (19, 31, 49)
CARD_EDGE = (52, 70, 97)
TEXT = (235, 242, 252)
MUTED = (140, 156, 180)
TRACK = (28, 40, 58)
RED = (255, 58, 68)
GOOD = (74, 224, 154)
WARN = (255, 180, 64)
CRIT = (255, 70, 74)

START_DEG = 150.0
SWEEP_DEG = 240.0
CARD_W, CARD_H = 460, 426
MARGIN_X, MARGIN_Y = 16, 18

THEMES = {
    "cyber": {
        "bg_top": (3, 6, 12), "bg_bottom": (7, 13, 24),
        "card": (9, 15, 27), "card_edge": (52, 70, 97), "card_inner": (19, 31, 49),
        "text": (235, 242, 252), "muted": (140, 156, 180), "track": (28, 40, 58),
        "face_edge": (26, 35, 52), "face_center": (2, 6, 12),
        "accents": [
            ((255, 108, 64), (255, 205, 104)),
            ((56, 188, 255), (130, 235, 255)),
            ((255, 170, 58), (255, 225, 118)),
            ((74, 222, 148), (150, 255, 190)),
        ],
    },
    "amber": {
        "bg_top": (8, 4, 2), "bg_bottom": (19, 10, 5),
        "card": (22, 14, 9), "card_edge": (98, 60, 34), "card_inner": (36, 23, 14),
        "text": (246, 236, 220), "muted": (176, 150, 119), "track": (70, 45, 28),
        "face_edge": (48, 30, 18), "face_center": (8, 4, 2),
        "accents": [
            ((255, 95, 45), (255, 190, 100)),
            ((255, 170, 60), (255, 225, 130)),
            ((255, 205, 100), (255, 238, 170)),
            ((190, 235, 90), (230, 255, 160)),
        ],
    },
    "ice": {
        "bg_top": (2, 7, 15), "bg_bottom": (5, 15, 28),
        "card": (7, 17, 30), "card_edge": (62, 100, 138), "card_inner": (14, 28, 45),
        "text": (232, 245, 255), "muted": (135, 165, 190), "track": (25, 50, 75),
        "face_edge": (20, 35, 55), "face_center": (1, 4, 10),
        "accents": [
            ((90, 180, 255), (180, 235, 255)),
            ((70, 235, 230), (160, 255, 250)),
            ((140, 160, 255), (210, 220, 255)),
            ((90, 245, 180), (180, 255, 220)),
        ],
    },
    "violet": {
        "bg_top": (7, 3, 16), "bg_bottom": (18, 7, 32),
        "card": (18, 10, 32), "card_edge": (95, 60, 130), "card_inner": (32, 20, 52),
        "text": (242, 232, 255), "muted": (170, 150, 195), "track": (65, 40, 90),
        "face_edge": (42, 26, 65), "face_center": (5, 2, 10),
        "accents": [
            ((255, 86, 200), (255, 170, 235)),
            ((160, 100, 255), (210, 170, 255)),
            ((255, 140, 110), (255, 200, 160)),
            ((80, 255, 200), (170, 255, 230)),
        ],
    },
}
THEME_NAMES = tuple(THEMES)

CARDS = [
    {
        "key": "rpm", "title": "转速", "unit": "RPM",
        "value": 2840, "min": 0, "max": 8000,
        "major": [0, 2000, 4000, 6000, 8000], "minor_step": 500,
        "red": (6500, 8000),
        "accent": (255, 108, 64), "accent2": (255, 205, 104),
    },
    {
        "key": "speed", "title": "车速", "unit": "KM/H",
        "value": 88, "min": 0, "max": 180,
        "major": [0, 45, 90, 135, 180], "minor_step": 15,
        "red": None,
        "accent": (56, 188, 255), "accent2": (130, 235, 255),
    },
    {
        "key": "coolant", "title": "水温", "unit": "°C",
        "value": 91, "min": 40, "max": 130,
        "major": [40, 60, 80, 100, 120], "minor_step": 5,
        "red": (110, 130),
        "accent": (255, 170, 58), "accent2": (255, 225, 118),
    },
    {
        "key": "battery", "title": "电压", "unit": "V",
        "value": 13.8, "min": 10, "max": 16,
        "major": [10, 12, 14, 16], "minor_step": 0.5,
        "red": (10, 12),
        "accent": (74, 222, 148), "accent2": (150, 255, 190),
    },
]


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def rgba(c, a):
    return (c[0], c[1], c[2], a)


def dim(c, k):
    return (max(0, int(c[0] * k)), max(0, int(c[1] * k)), max(0, int(c[2] * k)))


class ProDashboard:
    def __init__(self, scale: float = 1.0, theme: str = "cyber") -> None:
        self.scale = scale
        if theme not in THEMES:
            raise ValueError(f"Unknown theme {theme!r}; choose from {THEME_NAMES}")
        self.theme_name = theme
        self.theme = THEMES[theme]
        self.cards = []
        for i, base in enumerate(CARDS):
            card = base.copy()
            card["accent"], card["accent2"] = self.theme["accents"][i]
            self.cards.append(card)
        self.fonts = {}
        self.base = self._build_base()
        self.startup_tint = self._build_startup_tint()

    def s(self, v: float) -> int:
        return int(round(v * self.scale))

    def f_cjk(self, size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
        key = ("cjk", size, bold)
        if key not in self.fonts:
            self.fonts[key] = ImageFont.truetype(
                CJK, self.s(size), index=CJK_BOLD if bold else CJK_REGULAR
            )
        return self.fonts[key]

    def f_num(self, size: int, weight: str = "Bold") -> ImageFont.FreeTypeFont:
        key = ("num", size, weight)
        if key not in self.fonts:
            self.fonts[key] = ImageFont.truetype(
                FONT_DIR / f"Rajdhani-{weight}.ttf", self.s(size)
            )
        return self.fonts[key]

    @staticmethod
    def angle_for(value: float, lo: float, hi: float) -> float:
        f = max(0.0, min(1.0, (value - lo) / (hi - lo)))
        return START_DEG + SWEEP_DEG * f

    def arc_points(self, cx, cy, radius, start_deg, end_deg, steps=140):
        return [
            (self.s(cx + radius * math.cos(math.radians(start_deg +
             (end_deg - start_deg) * i / steps))),
             self.s(cy + radius * math.sin(math.radians(start_deg +
             (end_deg - start_deg) * i / steps))))
            for i in range(steps + 1)
        ]

    def draw_arc(self, draw, cx, cy, radius, start_deg, end_deg, color, width):
        if end_deg <= start_deg:
            return
        draw.line(self.arc_points(cx, cy, radius, start_deg, end_deg),
                  fill=color, width=self.s(width), joint="curve")

    def _text_shadow(self, draw, xy, text, font, fill, shadow=(0, 0, 0, 180)):
        x, y = xy
        draw.text((x + self.s(1.5), y + self.s(2)), text, font=font, fill=shadow, anchor="lt")
        draw.text((x, y), text, font=font, fill=fill, anchor="lt")

    def _build_background(self):
        w, h = self.s(W), self.s(H)
        img = Image.new("RGBA", (w, h), rgba(self.theme["bg_top"], 255))
        d = ImageDraw.Draw(img)
        for y in range(h):
            t = y / max(1, h - 1)
            d.line([(0, y), (w, y)],
                   fill=rgba(lerp(self.theme["bg_top"], self.theme["bg_bottom"], t), 255))

        # Fine diagonal carbon twill.
        carbon = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        cd = ImageDraw.Draw(carbon)
        for x in range(-h, w + h, self.s(14)):
            cd.line([(x, 0), (x + h, h)], fill=(145, 168, 204, 8), width=self.s(1))
            cd.line([(x + self.s(5), 0), (x + h + self.s(5), h)], fill=(0, 0, 0, 18), width=self.s(1))
        img = Image.alpha_composite(img, carbon)

        # Ambient color spill behind each gauge card.
        glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        gd = ImageDraw.Draw(glow)
        for i, card in enumerate(self.cards):
            x = MARGIN_X + i * (CARD_W + 16)
            cx, cy = x + CARD_W / 2, MARGIN_Y + 226
            c = card["accent"]
            gd.ellipse((self.s(cx - 250), self.s(cy - 250), self.s(cx + 250), self.s(cy + 250)),
                       fill=rgba(c, 20))
        glow = glow.filter(ImageFilter.GaussianBlur(self.s(65)))
        img = Image.alpha_composite(img, glow)
        return img

    def _build_startup_tint(self):
        w, h = self.s(W), self.s(H)
        img = Image.new("RGB", (w, h))
        d = ImageDraw.Draw(img)
        top = lerp(self.theme["bg_top"], self.cards[0]["accent"], 0.38)
        bottom = lerp(self.theme["bg_bottom"], self.cards[1]["accent"], 0.32)
        for y in range(h):
            t = y / max(1, h - 1)
            d.line([(0, y), (w, y)], fill=lerp(top, bottom, t))
        return img

    def _draw_title(self, d, x, y, card):
        acc = card["accent"]
        d.rounded_rectangle(
            (self.s(x + 14), self.s(y + 24), self.s(x + 17), self.s(y + 58)),
            radius=self.s(2), fill=rgba(acc, 255)
        )
        self._text_shadow(d, (self.s(x + 26), self.s(y + 16)), card["title"],
                          self.f_cjk(34, True), rgba(self.theme["text"], 255))
        d.text((self.s(x + 28), self.s(y + 60)), card["unit"],
               font=self.f_num(19, "SemiBold"), fill=rgba(acc, 255), anchor="lt")

    def _draw_gauge_base(self, d, cx, cy, card):
        acc = card["accent"]
        r_outer = 137
        r_face = 126
        r_track = 112

        # drop shadow and ambient ring glow
        d.ellipse((self.s(cx - r_outer - 4), self.s(cy - r_outer + 2),
                   self.s(cx + r_outer + 4), self.s(cy + r_outer + 8)),
                  fill=(0, 0, 0, 150))
        d.ellipse((self.s(cx - r_outer), self.s(cy - r_outer),
                   self.s(cx + r_outer), self.s(cy + r_outer)),
                  fill=(20, 28, 41, 255))
        d.ellipse((self.s(cx - r_outer + 2), self.s(cy - r_outer + 2),
                   self.s(cx + r_outer - 2), self.s(cy + r_outer - 2)),
                  outline=rgba(lerp(acc, (255, 255, 255), 0.15), 180), width=self.s(2))
        d.ellipse((self.s(cx - r_outer + 6), self.s(cy - r_outer + 6),
                   self.s(cx + r_outer - 6), self.s(cy + r_outer - 6)),
                  fill=(30, 40, 57, 255))
        d.ellipse((self.s(cx - r_face - 2), self.s(cy - r_face - 2),
                   self.s(cx + r_face + 2), self.s(cy + r_face + 2)),
                  fill=(2, 5, 10, 255))

        # deep radial face
        for i in range(26):
            t = i / 25
            rr = r_face * (1 - 0.94 * t)
            color = lerp(self.theme["face_edge"], self.theme["face_center"], t)
            d.ellipse((self.s(cx - rr), self.s(cy - rr),
                       self.s(cx + rr), self.s(cy + rr)), fill=rgba(color, 255))

        # subtle brushed radial texture
        for deg in range(0, 360, 6):
            rad = math.radians(deg)
            x0, y0 = cx + 38 * math.cos(rad), cy + 38 * math.sin(rad)
            x1, y1 = cx + (r_face - 8) * math.cos(rad), cy + (r_face - 8) * math.sin(rad)
            d.line([(self.s(x0), self.s(y0)), (self.s(x1), self.s(y1))],
                   fill=(52, 66, 88, 18), width=self.s(1))

        # thin inner rings
        d.ellipse((self.s(cx - r_face + 2), self.s(cy - r_face + 2),
                   self.s(cx + r_face - 2), self.s(cy + r_face - 2)),
                  outline=(85, 102, 130, 55), width=self.s(1))
        d.ellipse((self.s(cx - 74), self.s(cy - 74), self.s(cx + 74), self.s(cy + 74)),
                  outline=(48, 62, 85, 80), width=self.s(1))

        # Outer scale track.
        self.draw_arc(d, cx, cy, r_track, START_DEG, START_DEG + SWEEP_DEG, self.theme["track"], 9)
        self.draw_arc(d, cx, cy, r_track + 6, START_DEG, START_DEG + SWEEP_DEG,
                      (18, 27, 42), 1)

        # Ticks + labels.
        lo, hi = card["min"], card["max"]
        step = card["minor_step"]
        n = int(round((hi - lo) / step))
        majors = card["major"]
        for i in range(n + 1):
            v = lo + i * step
            deg = self.angle_for(v, lo, hi)
            rad = math.radians(deg)
            is_major = any(abs(v - m) < 1e-6 for m in majors)
            inner, outer = (100, 111) if is_major else (105, 111)
            d.line([(self.s(cx + inner * math.cos(rad)), self.s(cy + inner * math.sin(rad))),
                    (self.s(cx + outer * math.cos(rad)), self.s(cy + outer * math.sin(rad)))],
                   fill=rgba(self.theme["text"], 255) if is_major
                   else rgba(self.theme["muted"], 200),
                   width=self.s(2 if is_major else 1))
        for v in majors:
            deg = self.angle_for(v, lo, hi)
            rad = math.radians(deg)
            label = f"{v:g}"
            d.text((self.s(cx + 79 * math.cos(rad)), self.s(cy + 79 * math.sin(rad))),
                   label, font=self.f_num(16, "SemiBold"),
                   fill=rgba(self.theme["text"], 255), anchor="mm")

        # Specular edge highlight on the chrome bezel.
        self.draw_arc(d, cx, cy, r_outer - 4, 188, 250, (175, 190, 218, 170), 2)
        self.draw_arc(d, cx, cy, r_outer - 4, 18, 78, (10, 15, 23, 210), 2)

    def _draw_value_pill_base(self, d, cx, card):
        acc = card["accent"]
        px0, py0, px1, py1 = cx - 98, MARGIN_Y + 376, cx + 98, MARGIN_Y + 420
        d.rounded_rectangle((self.s(px0), self.s(py0), self.s(px1), self.s(py1)),
                            radius=self.s(14), fill=rgba(self.theme["face_center"], 235),
                            outline=rgba(acc, 210), width=self.s(2))
        d.rounded_rectangle((self.s(px0 + 5), self.s(py0 + 5), self.s(px1 - 5), self.s(py1 - 5)),
                            radius=self.s(10), outline=rgba(self.theme["card_inner"], 220),
                            width=self.s(1))

    def _build_base(self):
        img = self._build_background()
        d = ImageDraw.Draw(img)

        # Card shadows and an emissive rim.
        shadow = Image.new("RGBA", img.size, (0, 0, 0, 0))
        sd = ImageDraw.Draw(shadow)
        rim = Image.new("RGBA", img.size, (0, 0, 0, 0))
        rd = ImageDraw.Draw(rim)
        for i, card in enumerate(self.cards):
            x = MARGIN_X + i * (CARD_W + 16)
            y = MARGIN_Y
            sd.rounded_rectangle((self.s(x), self.s(y + 6), self.s(x + CARD_W), self.s(y + CARD_H + 8)),
                                 radius=self.s(22), fill=(0, 0, 0, 170))
            rd.rounded_rectangle((self.s(x - 2), self.s(y - 2), self.s(x + CARD_W + 2), self.s(y + CARD_H + 2)),
                                 radius=self.s(24), outline=rgba(card["accent"], 100), width=self.s(3))
        shadow = shadow.filter(ImageFilter.GaussianBlur(self.s(12)))
        rim = rim.filter(ImageFilter.GaussianBlur(self.s(7)))
        img = Image.alpha_composite(Image.alpha_composite(img, shadow), rim)
        d = ImageDraw.Draw(img)

        for i, card in enumerate(self.cards):
            x = MARGIN_X + i * (CARD_W + 16)
            y = MARGIN_Y
            d.rounded_rectangle((self.s(x), self.s(y), self.s(x + CARD_W), self.s(y + CARD_H)),
                                radius=self.s(20), fill=rgba(self.theme["card"], 246),
                                outline=rgba(self.theme["card_edge"], 255),
                                width=self.s(2))
            # inner top highlight
            d.rounded_rectangle((self.s(x + 4), self.s(y + 4), self.s(x + CARD_W - 4), self.s(y + CARD_H - 4)),
                                radius=self.s(16), outline=rgba(self.theme["card_inner"], 255),
                                width=self.s(1))
            d.line([(self.s(x + 24), self.s(y + 15)), (self.s(x + CARD_W - 24), self.s(y + 15))],
                   fill=rgba(card["accent"], 80), width=self.s(1))
            self._draw_title(d, x, y, card)
            cx, cy = x + CARD_W / 2, y + 226
            self._draw_gauge_base(d, cx, cy, card)
            self._draw_value_pill_base(d, cx, card)

        # A faint neon strip at the very bottom of the canvas.
        d.line([(0, self.s(H - 3)), (self.s(W), self.s(H - 3))],
               fill=rgba(self.theme["card_edge"], 180), width=self.s(2))
        return img

    @staticmethod
    def classify(card, value):
        key = card["key"]
        if key == "rpm":
            if value > 6500:
                return "警告", WARN
        elif key == "coolant":
            if value > 118:
                return "警告", CRIT
            if value > 110:
                return "警告", WARN
        elif key == "battery":
            if value < 11.0:
                return "警告", CRIT
            if value < 12.0:
                return "警告", WARN
        return "正常", GOOD

    def _draw_dynamic_gauge(self, img, x, card, value, status_text, status_color, pulse=0.0):
        d = ImageDraw.Draw(img)
        acc = card["accent"]
        acc2 = card["accent2"]
        lo, hi = card["min"], card["max"]
        frac = max(0.0, min(1.0, (value - lo) / (hi - lo)))
        cx, cy = x + CARD_W / 2, MARGIN_Y + 226

        # Active arc glow + gradient segments.
        if frac > 0:
            active_end = START_DEG + SWEEP_DEG * frac
            self.draw_arc(d, cx, cy, 112, START_DEG, active_end, dim(acc, 0.35), 15)
            segs = max(2, int(active_end - START_DEG))
            for i in range(segs):
                a0 = START_DEG + (active_end - START_DEG) * i / segs
                a1 = START_DEG + (active_end - START_DEG) * (i + 1) / segs
                t = i / max(1, segs - 1)
                color = lerp(acc, acc2, t * 0.75)
                if card["red"] and (lo + (hi - lo) * ((a0 - START_DEG) / SWEEP_DEG)) >= card["red"][0]:
                    color = lerp(RED, (255, 155, 115), t * 0.35)
                rad0, rad1 = math.radians(a0), math.radians(a1)
                d.line([(self.s(cx + 112 * math.cos(rad0)), self.s(cy + 112 * math.sin(rad0))),
                        (self.s(cx + 112 * math.cos(rad1)), self.s(cy + 112 * math.sin(rad1)))],
                       fill=color, width=self.s(9))
            # end cap
            rad = math.radians(active_end)
            ex, ey = cx + 112 * math.cos(rad), cy + 112 * math.sin(rad)
            d.ellipse((self.s(ex - 7), self.s(ey - 7), self.s(ex + 7), self.s(ey + 7)),
                      fill=rgba(lerp(acc, (255, 255, 255), 0.35), 255))

        # Redline arc above the active arc.
        if card["red"]:
            r0, r1 = card["red"]
            a0 = START_DEG + SWEEP_DEG * (r0 - lo) / (hi - lo)
            a1 = START_DEG + SWEEP_DEG * (r1 - lo) / (hi - lo)
            self.draw_arc(d, cx, cy, 112, a0, a1, dim(RED, 0.3), 15)
            self.draw_arc(d, cx, cy, 112, a0, a1, RED, 9)

        # Needle.
        deg = START_DEG + SWEEP_DEG * frac
        rad = math.radians(deg)
        dx, dy = math.cos(rad), math.sin(rad)
        px, py = -dy, dx
        tip = (cx + 99 * dx, cy + 99 * dy)
        tail = (cx - 18 * dx, cy - 18 * dy)
        left = (cx + 6 * px, cy + 6 * py)
        right = (cx - 6 * px, cy - 6 * py)
        needle_color = RED if (card["red"] and value >= card["red"][0]) else acc
        # glow
        d.line([(self.s(cx - 12 * dx), self.s(cy - 12 * dy)), (self.s(tip[0]), self.s(tip[1]))],
               fill=dim(needle_color, 0.35), width=self.s(17))
        # tapered body
        d.polygon([(self.s(tip[0]), self.s(tip[1])), (self.s(left[0]), self.s(left[1])),
                   (self.s(tail[0]), self.s(tail[1])), (self.s(right[0]), self.s(right[1]))],
                  fill=(238, 243, 252))
        # dark edge and accent spine
        d.line([(self.s(tip[0]), self.s(tip[1])), (self.s(tail[0]), self.s(tail[1]))],
               fill=(28, 38, 54), width=self.s(3))
        d.line([(self.s(cx + 4 * dx), self.s(cy + 4 * dy)), (self.s(tip[0]), self.s(tip[1]))],
               fill=needle_color, width=self.s(2))
        # hub
        d.ellipse((self.s(cx - 16), self.s(cy - 16), self.s(cx + 16), self.s(cy + 16)),
                  fill=(10, 16, 26), outline=(100, 116, 144), width=self.s(2))
        d.ellipse((self.s(cx - 9), self.s(cy - 9), self.s(cx + 9), self.s(cy + 9)),
                  fill=needle_color)
        d.ellipse((self.s(cx - 4), self.s(cy - 4), self.s(cx + 4), self.s(cy + 4)),
                  fill=(250, 252, 255))

        # Digital readout.
        txt = f"{value:.1f}" if isinstance(value, float) else str(value)
        f = self.f_num(44, "Bold")
        d.text((self.s(cx + 1), self.s(MARGIN_Y + 401)), txt, font=f,
               fill=(0, 0, 0, 220), anchor="mm")
        d.text((self.s(cx), self.s(MARGIN_Y + 398)), txt, font=f,
               fill=rgba(RED if status_text == "警告" else (248, 251, 255), 255), anchor="mm")

        # Status lamp + text.
        tx = x + CARD_W - 26
        d.ellipse((self.s(tx - 80), self.s(MARGIN_Y + 30), self.s(tx - 64), self.s(MARGIN_Y + 46)),
                  fill=dim(status_color, 0.35))
        d.ellipse((self.s(tx - 76), self.s(MARGIN_Y + 34), self.s(tx - 68), self.s(MARGIN_Y + 42)),
                  fill=rgba(status_color, 255))
        d.text((self.s(tx - 56), self.s(MARGIN_Y + 38)), status_text,
               font=self.f_cjk(15),
               fill=rgba(status_color if status_text == "警告" else self.theme["text"], 255),
               anchor="lm")

        # Warning pulse: a bright card rim and a brighter status label.
        if status_text == "警告":
            k = 0.35 + 0.65 * pulse
            glow = dim(status_color, 0.28 + 0.42 * k)
            d.rounded_rectangle(
                (self.s(x - 3), self.s(MARGIN_Y - 3),
                 self.s(x + CARD_W + 3), self.s(MARGIN_Y + CARD_H + 3)),
                radius=self.s(23), outline=glow, width=self.s(8),
            )
            edge = lerp(status_color, (255, 255, 255), 0.15 + 0.25 * k)
            d.rounded_rectangle(
                (self.s(x - 1), self.s(MARGIN_Y - 1),
                 self.s(x + CARD_W + 1), self.s(MARGIN_Y + CARD_H + 1)),
                radius=self.s(21), outline=edge, width=self.s(2),
            )

    def render(self, values=None, statuses=None, pulse=0.0, startup=0.0):
        values = values or {c["key"]: c["value"] for c in self.cards}
        img = self.base.copy()
        for i, card in enumerate(self.cards):
            x = MARGIN_X + i * (CARD_W + 16)
            value = values.get(card["key"], card["value"])
            if statuses and card["key"] in statuses:
                status_text, status_color = statuses[card["key"]]
            else:
                status_text, status_color = self.classify(card, value)
            self._draw_dynamic_gauge(img, x, card, value, status_text, status_color, pulse)
        if startup > 0:
            img = Image.blend(img.convert("RGB"), self.startup_tint,
                              0.32 * max(0.0, min(1.0, startup)))
        if self.scale != 1.0:
            img = img.resize((W, H), Image.Resampling.LANCZOS)
        return img.convert("RGB")


def make_native(landscape):
    native = Image.new("RGB", (544, 1920), (0, 0, 0))
    native.paste(landscape.rotate(90, expand=True), (0, 0))
    return native


def main():
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--send", action="store_true")
    ap.add_argument("--theme", choices=THEME_NAMES, default="cyber")
    args = ap.parse_args()
    pro = ProDashboard(scale=2.0, theme=args.theme)
    img = pro.render()
    out = BASE_DIR / "out"
    out.mkdir(parents=True, exist_ok=True)
    img.save(out / "car_dashboard_pro.png")
    jpg = io.BytesIO()
    make_native(img).save(jpg, "JPEG", quality=92, subsampling=0)
    (out / "car_dashboard_pro_native.jpg").write_bytes(jpg.getvalue())
    print(out / "car_dashboard_pro.png", len(jpg.getvalue()), "bytes native")
    if args.send:
        sys.path.insert(0, str(BASE_DIR.parents[1] / "host"))
        from trofeo.open_protocol import OpenTrofeoDevice
        with OpenTrofeoDevice() as dev:
            dev.send_jpeg_frame(jpg.getvalue(), hold=True)
        print("sent to display")


if __name__ == "__main__":
    main()
