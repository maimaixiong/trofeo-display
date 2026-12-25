# Trofeo car dashboard mock

Host-side Photoshop/JPEG mock of a 4-card automotive instrument panel for the
Trofeo Vision 9.16″ display.

The current Pro default is the **asymmetric 2-large + 2-small layout**. The
original four equal cards are still available with `--layout quad`.

| Preview |
|---|
| ![mock](assets/car_dashboard_mock.png) |

## Pro pointer-gauge design

![Pro dashboard](assets/car_dashboard_pro.png)

The Pro variant adds:

- dark carbon/glass dashboard with a blurred ambient glow
- chrome gauge bezels, deep radial faces and neon outer rings
- gradient active arcs, redline arcs and glowing tapered needles
- Rajdhani numerals and units, Noto Sans CJK SC Chinese titles
- a static base cache, so animated updates only redraw the moving parts
- a startup self-test sweep (all needles to maximum, then back) with a
  temporary background colour wash
- configurable warning rhythms: smooth pulse, blink, or double flash
- four theme palettes: `cyber`, `amber`, `ice`, `violet`
- optional automatic theme cycling and repeating animation cycles
- switchable `asym` (2 large + 2 small, default) and `quad` (4 equal cards)
  layouts

Warning state with the pulse at full strength:

![Pro warning state](assets/car_dashboard_pro_warning_960.png)

Themes (top-left cyber, top-right amber, bottom-left ice, bottom-right violet):

![Pro themes](assets/car_dashboard_pro_themes.png)

The original equal-card layout is still available:

![Pro quad layout](assets/car_dashboard_pro_quad_960.png)

> The screen's **built-in 4-card dashboard does not support pointer gauges or
> Chinese**. This mock is a custom UI that the host renders and sends as a JPEG
> frame (`FRAME_JPEG`). It is not the firmware's built-in dashboard API.

## What it draws

Four cards on a 1920×462 canvas:

- 转速 / RPM, 0–8000 with redline
- 车速 / KM/H, 0–180
- 水温 / °C, 40–130 with redline
- 电压 / V, 10–16 with low-voltage red

In the default `asym` layout, 水温 and 电压 are the two small side gauges while
转速 and 车速 are the two large central gauges. The `quad` layout uses four
equal cards.

Each card has a circular pointer gauge, a Chinese title, a digital value and a
status lamp. The status lamp changes to 警告 when RPM > 6500, coolant > 110 °C
or battery < 12.0 V.

## Requirements

- Python 3.10+
- Pillow (`pip install pillow`)
- Rajdhani fonts are bundled in `fonts/` (SIL Open Font License 1.1; see
  `fonts/OFL-Rajdhani.txt`).
- A Noto Sans CJK SC font. On Arch/Omarchy the default path is
  `/usr/share/fonts/noto-cjk/NotoSansCJK-VF.otf.ttc` at face indexes
  `262146` (Regular) and `393218` (Bold).
- For `--send` or the animation: the display connected on `0416:540F` and the
  host library from this repository (`host/`).

Override font selection if needed:

```bash
export TROFEO_CJK_FONT=/path/to/NotoSansCJK.ttc
export TROFEO_CJK_REGULAR_INDEX=262146
export TROFEO_CJK_BOLD_INDEX=393218
```

## Run

Generate the static preview:

```bash
python tools/car_dashboard/car_dashboard_mock.py
```

Generate and send the static frame (`hold=True` keeps it on screen):

```bash
python tools/car_dashboard/car_dashboard_mock.py --send
```

Run the random gauge animation:

```bash
python tools/car_dashboard/car_dashboard_animate.py --seconds 20 --fps 12
```

Generate/send the Pro static frame:

```bash
python tools/car_dashboard/car_dashboard_pro.py --send
```

Run the Pro random animation:

```bash
python tools/car_dashboard/car_dashboard_pro_animate.py --seconds 30 --fps 20
```

Loop with theme cycling, double-flash warnings and a startup sweep:

```bash
python tools/car_dashboard/car_dashboard_pro_animate.py \
  --loop --cycles 3 --seconds 10 --fps 20 \
  --theme-cycle 3 --rhythm double --startup 3
```

Useful options:

- `--startup 3` — 3 second needle sweep at startup; `0` disables it
- `--startup` also fades in a color wash over the whole background
- `--pulse-hz 1.5` — warning pulse/blink frequency
- `--rhythm pulse|blink|double` — smooth neon pulse, 50% blink, or double flash
- `--theme cyber|amber|ice|violet` — select a palette
- `--theme-cycle 3` — automatically rotate palettes every 3 seconds
- `--layout asym|quad` — 2-large/2-small asymmetric layout (default) or four
  equal cards
- `--loop` — repeat cycles; `--cycles 3` limits to three cycles, `0` runs forever

Generated files go to `tools/car_dashboard/out/`.

The animations render at native 1920×462 (the static mocks render at 2× and
downsample). They use full-screen JPEG frames; on the test host the maximum
measured rate was about 20 FPS, below the display's 48/60 Hz limits. The Pro
renderer caches the static background and reached 20 FPS with the random
animation. To go faster, several options exist:

- send only the changing needle/value rectangles (`RECT_RAW` / `RECT_JPEG`)
- cache the static dashboard background and only redraw the needles
- move gauge rendering into the display firmware so the ESP32 only sends values

## Relation to the ESP32-S3 car project

This directory is only the visual reference and host animation test. The real
system will have an ESP32-S3 read CAN (500 kbit/s) and send values over USB to
one or two displays. The display has only one USB OTG host port, so two screens
need a USB hub (and multi-device handling) or two ESP32-S3 boards.

## License

The mock scripts are part of this repository and follow its license. The
preview image uses the system Noto Sans CJK SC font; see the font's license
for redistribution of rendered output. The bundled Rajdhani fonts are under
the SIL Open Font License 1.1; see `fonts/OFL-Rajdhani.txt`.
