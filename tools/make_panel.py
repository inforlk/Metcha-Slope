#!/usr/bin/env python3
"""Genera el panel SVG (res/MetchaSlope.svg) y las posiciones de los componentes
(src/layout.hpp) a partir de una única tabla de layout, para que panel y código
coincidan siempre.

Requisito: pip install fonttools
Uso:      python3 tools/make_panel.py [ruta/a/fuente.ttf|otf]
El texto se convierte en trazados (paths) porque VCV Rack no renderiza <text> en SVG.
"""
import os, sys
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

W, H = 101.6, 128.5          # 20 HP
def m(x): return round(W - x, 3)  # espejo para el canal 4

# ---------------------------------------------------------------- layout (mm)
Y_TOP, Y_RISE, Y_FALL, Y_CV, Y_GATE, Y_OUT, Y_BUS = 18.0, 35.5, 56.5, 76.0, 90.0, 106.0, 119.5
X_A, X_B, X_C = 8.5, 20.0, 31.5          # columnas de jacks del canal 1
X_KNOB, X_SIDE = 13.0, 31.5              # rise/fall y curva/cycle del canal 1
XC = W / 2

layout = {
    # name: (kind, x, y, label, label_pos)
    "TRIG1_INPUT":  ("in",  X_A, Y_TOP, "TRIG", "above"),
    "SIG1_INPUT":   ("in",  X_B + 2, Y_TOP, "IN", "above"),
    "CYCLE1_PARAM": ("btn", X_SIDE, 27.5, "CYCLE", "below"),
    "RISE1_PARAM":  ("big", X_KNOB, Y_RISE, "RISE", "above"),
    "FALL1_PARAM":  ("big", X_KNOB, Y_FALL, "FALL", "above"),
    "CURVE1_PARAM": ("med", X_SIDE, 47.0, "CURVE", "below"),
    "RISE1_INPUT":  ("in",  X_A, Y_CV, "RISE", "above"),
    "BOTH1_INPUT":  ("in",  X_B, Y_CV, "BOTH", "above"),
    "FALL1_INPUT":  ("in",  X_C, Y_CV, "FALL", "above"),
    "CYCLE1_INPUT": ("in",  X_A, Y_GATE, "CYCLE", "above"),
    "EOR_OUTPUT":   ("out", X_B, Y_GATE, "EOR", "above"),
    "UNITY1_OUTPUT":("out", X_C, Y_GATE, "UNITY", "above"),

    "TRIG4_INPUT":  ("in",  m(X_A), Y_TOP, "TRIG", "above"),
    "SIG4_INPUT":   ("in",  m(X_B + 2), Y_TOP, "IN", "above"),
    "CYCLE4_PARAM": ("btn", m(X_SIDE), 27.5, "CYCLE", "below"),
    "RISE4_PARAM":  ("big", m(X_KNOB), Y_RISE, "RISE", "above"),
    "FALL4_PARAM":  ("big", m(X_KNOB), Y_FALL, "FALL", "above"),
    "CURVE4_PARAM": ("med", m(X_SIDE), 47.0, "CURVE", "below"),
    "RISE4_INPUT":  ("in",  m(X_A), Y_CV, "RISE", "above"),
    "BOTH4_INPUT":  ("in",  m(X_B), Y_CV, "BOTH", "above"),
    "FALL4_INPUT":  ("in",  m(X_C), Y_CV, "FALL", "above"),
    "CYCLE4_INPUT": ("in",  m(X_A), Y_GATE, "CYCLE", "above"),
    "EOC_OUTPUT":   ("out", m(X_B), Y_GATE, "EOC", "above"),
    "UNITY4_OUTPUT":("out", m(X_C), Y_GATE, "UNITY", "above"),

    "SIG2_INPUT":   ("in",  XC - 6.5, Y_TOP, "IN 2", "above"),
    "SIG3_INPUT":   ("in",  XC + 6.5, Y_TOP, "IN 3", "above"),
    "ATT1_PARAM":   ("med", XC, 32.0, "1", "left"),
    "ATT2_PARAM":   ("med", XC, 46.0, "2", "left"),
    "ATT3_PARAM":   ("med", XC, 60.0, "3", "left"),
    "ATT4_PARAM":   ("med", XC, 74.0, "4", "left"),

    "OUT1_OUTPUT":  ("out", 14.0, Y_OUT, "OUT 1", "above"),
    "OUT2_OUTPUT":  ("out", 38.0, Y_OUT, "OUT 2", "above"),
    "OUT3_OUTPUT":  ("out", m(38.0), Y_OUT, "OUT 3", "above"),
    "OUT4_OUTPUT":  ("out", m(14.0), Y_OUT, "OUT 4", "above"),
    "OR_OUTPUT":    ("out", 28.0, Y_BUS, "OR", "above"),
    "SUM_OUTPUT":   ("out", XC, Y_BUS, "SUM", "above"),
    "INV_OUTPUT":   ("out", m(28.0), Y_BUS, "INV", "above"),

    # luces (sin etiqueta)
    "OUT1_LIGHT":   ("led", 14.0 + 6.2, Y_OUT - 3.6, None, None),
    "OUT2_LIGHT":   ("led", 38.0 + 6.2, Y_OUT - 3.6, None, None),
    "OUT3_LIGHT":   ("led", m(38.0) + 6.2, Y_OUT - 3.6, None, None),
    "OUT4_LIGHT":   ("led", m(14.0) + 6.2, Y_OUT - 3.6, None, None),
    "EOR_LIGHT":    ("led", X_B + 5.6, Y_GATE - 6.2, None, None),
    "EOC_LIGHT":    ("led", m(X_B) + 5.6, Y_GATE - 6.2, None, None),
    "UNITY1_LIGHT": ("led", X_C + 5.6, Y_GATE - 6.2, None, None),
    "UNITY4_LIGHT": ("led", m(X_C) + 5.6, Y_GATE - 6.2, None, None),
    "SUM_LIGHT":    ("led", XC + 6.2, Y_BUS - 3.6, None, None),
}

# ---------------------------------------------------------------- texto -> paths
FONT_CANDIDATES = [
    sys.argv[1] if len(sys.argv) > 1 else None,
    "/usr/share/fonts/opentype/inter/Inter-Bold.otf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
]
font_path = next(p for p in FONT_CANDIDATES if p and os.path.exists(p))
font = TTFont(font_path)
gs = font.getGlyphSet()
cmap = font.getBestCmap()
upm = font["head"].unitsPerEm

def text_path(s, x, y, size, anchor="middle", spacing=0.06):
    """Devuelve un <path> con el texto centrado en x, con la línea base en y (mm)."""
    scale = size / upm
    widths = []
    for ch in s:
        g = gs[cmap[ord(ch)]]
        widths.append(g.width * scale + spacing * size)
    total = sum(widths) - spacing * size
    cx = {"middle": x - total / 2, "start": x, "end": x - total}[anchor]
    d = []
    for ch, w in zip(s, widths):
        pen = SVGPathPen(gs)
        tp = TransformPen(pen, (scale, 0, 0, -scale, cx, y))
        gs[cmap[ord(ch)]].draw(tp)
        d.append(pen.getCommands())
        cx += w
    return " ".join(c for c in d if c)

# ---------------------------------------------------------------- temas
# Se pueden elegir desde el menú contextual del módulo (clic derecho > Panel theme).
THEMES = [
    # (archivo, colores). El orden coincide con el menú: 0 = Black (por defecto), 1 = White, 2 = Gray.
    ("MetchaSlope.svg", dict(        # Black (por defecto)
        BG="#050505", PANEL2="#0d0d0d", OUTBG="#000000", INK="#f0f0f0",
        ACCENT1="#c8c8c8", ACCENT2="#8c8c8c", DIM="#8a8a8a")),
    ("MetchaSlope-White.svg", dict( # White
        BG="#f2f2f0", PANEL2="#fbfbfa", OUTBG="#dcdcd9", INK="#141414",
        ACCENT1="#c2491b", ACCENT2="#1d756b", DIM="#666666")),
    ("MetchaSlope-Gray.svg", dict(   # Gray
        BG="#6d7075", PANEL2="#787b80", OUTBG="#4a4c50", INK="#f5f5f5",
        ACCENT1="#ffb070", ACCENT2="#8ee6da", DIM="#d4d6da")),
]

def render(filename, BG, PANEL2, OUTBG, INK, ACCENT1, ACCENT2, DIM):
    svg = []
    add = svg.append
    add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">')
    add(f'<rect width="{W}" height="{H}" fill="{BG}"/>')

    # zonas
    def zone(x, y, w, h, stroke, fill=PANEL2, r=2.2):
        add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{stroke}" stroke-width="0.45"/>')
    zone(2.2, 9.0, 36.2, 86.6, ACCENT1)
    zone(W - 2.2 - 36.2, 9.0, 36.2, 86.6, ACCENT1)
    zone(40.6, 9.0, 20.4, 73.0, ACCENT2)
    zone(2.2, 96.8, W - 4.4, 29.4, ACCENT2, fill=OUTBG)

    # título
    add(f'<path fill="{INK}" d="{text_path("SLOPE", XC, 6.4, 4.2, spacing=0.22)}"/>')

    # números de canal
    add(f'<path fill="{ACCENT1}" d="{text_path("1", 35.0, 14.0, 3.0)}"/>')
    add(f'<path fill="{ACCENT1}" d="{text_path("4", W - 35.0, 14.0, 3.0)}"/>')

    # indicadores de rango del knob de curva
    for key in ("CURVE1_PARAM", "CURVE4_PARAM"):
        _, x, y, _, _ = layout[key]
        add(f'<path fill="{DIM}" d="{text_path("LOG", x - 4.4, y + 7.0, 1.7)}"/>')
        add(f'<path fill="{DIM}" d="{text_path("EXP", x + 4.4, y + 7.0, 1.7)}"/>')
        add(f'<path fill="{DIM}" d="{text_path("LIN", x, y - 6.0, 1.7)}"/>')

    # signo -/+ de los atenuverters
    for i in range(1, 5):
        _, x, y, _, _ = layout[f"ATT{i}_PARAM"]
        add(f'<path fill="{DIM}" d="{text_path("-", x - 6.6, y + 4.6, 2.2)}"/>')
        add(f'<path fill="{DIM}" d="{text_path("+", x + 6.6, y + 4.6, 2.2)}"/>')

    # subrayados "CV" sobre la fila de CV
    for x0 in (X_A, m(X_C)):
        add(f'<line x1="{x0 - 3.5}" y1="{Y_CV - 9.3}" x2="{x0 + 23 + 3.5}" y2="{Y_CV - 9.3}" stroke="{DIM}" stroke-width="0.3"/>')
    for xc in (XC - 11.5 - 1.5, ):
        pass
    add(f'<path fill="{DIM}" d="{text_path("CV", X_B, Y_CV - 10.3, 1.9)}"/>')
    add(f'<path fill="{DIM}" d="{text_path("CV", m(X_B), Y_CV - 10.3, 1.9)}"/>')

    # fondos claros para las salidas (las salidas se distinguen de las entradas)
    for k, (kind, x, y, label, pos) in layout.items():
        if kind == "out":
            add(f'<rect x="{x - 5.2}" y="{y - 8.8}" width="10.4" height="13.8" rx="1.6" fill="{INK}" fill-opacity="0.13"/>')

    # etiquetas
    for k, (kind, x, y, label, pos) in layout.items():
        if not label:
            continue
        color = ACCENT1 if kind in ("big", "btn") or (kind == "med" and k.startswith("CURVE")) else INK
        size = 2.4 if kind in ("big",) else 2.1
        if pos == "above":
            off = {"big": -8.4, "med": -6.4, "in": -6.0, "out": -6.0, "btn": -6.0}[kind]
            add(f'<path fill="{color}" d="{text_path(label, x, y + off, size)}"/>')
        elif pos == "below":
            off = {"med": 10.6, "btn": 8.0}[kind]
            add(f'<path fill="{color}" d="{text_path(label, x, y + off, size)}"/>')
        elif pos == "left":
            add(f'<path fill="{ACCENT2}" d="{text_path(label, x - 8.4, y + 1.1, 2.8)}"/>')

    add("</svg>")
    os.makedirs(os.path.join(ROOT, "res"), exist_ok=True)
    with open(os.path.join(ROOT, "res", filename), "w") as f:
        f.write("\n".join(svg) + "\n")


for fn, colors in THEMES:
    render(fn, **colors)

# ---------------------------------------------------------------- layout.hpp
lines = ["// Generado por tools/make_panel.py. No editar a mano.",
         "#pragma once", "#include <rack.hpp>", "", "namespace layout {"]
for k, (kind, x, y, *_ ) in layout.items():
    lines.append(f"static const rack::math::Vec {k} = rack::window::mm2px(rack::math::Vec({x:.3f}f, {y:.3f}f));")
lines.append("} // namespace layout")
with open(os.path.join(ROOT, "src", "layout.hpp"), "w") as f:
    f.write("\n".join(lines) + "\n")
print("OK:", font_path)
