#!/usr/bin/env python3
"""Genera el panel de Metcha Vitra (res/MetchaVitra.svg), los componentes propios
(res/components/*.svg) y las posiciones (src/VitraLayout.hpp) desde una sola
tabla, para que panel y código coincidan siempre.

Las letras se dibujan con trazos propios (sin fuentes), así que no hace falta
nada más que Python 3.

Uso:  python3 tools/make_vitra_panel.py              -> panel + componentes + layout
      python3 tools/make_vitra_panel.py --preview F  -> además un SVG de vista previa
                                                         con knobs y jacks dibujados
"""
import math, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

W, H = 81.28, 128.5            # 16 HP
WHITE, BG, DIM = "#f4f1ea", "#10141c", "#8a8278"

# ------------------------------------------------------------------ layout (mm)
# name: (kind, x, y)   kind: knobL / knobM / knobS / in / inBox / inRing / out / pad / bar / led
LAYOUT = {
    "IN_L_INPUT":      ("in",     9.1, 14.9),
    "IN_R_INPUT":      ("in",    23.0, 14.9),
    "OUT_L_OUTPUT":    ("out",   60.4, 14.9),
    "OUT_R_OUTPUT":    ("out",   74.5, 14.9),
    "MIX_PARAM":       ("knobM", 41.2, 16.7),
    "MIX_INPUT":       ("inBox", 74.8, 26.6),
    "LEVEL_PARAM":     ("knobM",  8.9, 32.9),
    "SIZE_PARAM":      ("knobL", 50.0, 40.7),
    "DIFFUSE_INPUT":   ("inBox", 74.8, 38.0),
    "DIFFUSE_PARAM":   ("knobS", 70.3, 54.3),
    "COUPLE_INPUT":    ("inBox",  6.3, 60.4),
    "COUPLE_PARAM":    ("knobS", 29.7, 53.7),
    "SIZE_ATT_PARAM":  ("knobS", 50.3, 66.3),
    "SIZE_INPUT":      ("inBox", 53.7, 85.4),
    "PLEXUS_PARAM":    ("knobM",  8.9, 77.8),
    "DECAY_PARAM":     ("knobM", 29.7, 77.8),
    "COLOR_PARAM":     ("knobM", 70.9, 77.8),
    "PLEXUS_ATT_PARAM":("knobS",  8.9, 97.4),
    "DECAY_ATT_PARAM": ("knobS", 29.7, 97.4),
    "COLOR_ATT_PARAM": ("knobS", 70.9, 97.4),
    "SEND_INPUT":      ("inRing", 53.7, 97.6),
    "PLEXUS_INPUT":    ("inBox",  6.3, 113.2),
    "DECAY_INPUT":     ("inBox", 24.0, 113.2),
    "COLOR_INPUT":     ("inBox", 75.0, 113.2),
    "CV_OUTPUT":       ("out",   40.6, 113.2),
    "SKEW_PARAM":      ("pad",   54.9, 112.6),
    "ENV_LIGHT":       ("led",   44.7, 104.3),
    "SKEW_LIGHT":      ("led",   61.9, 104.3),
}
for i in range(4):
    LAYOUT[f"SIZE_LIGHT_{i}"] = ("bar", 31.1, 32.0 + i * 3.1)

KNOB_D = {"knobL": 16.6, "knobM": 11.6, "knobS": 10.0}   # diámetro total (faldón)
BAR_W, BAR_H, LED_W, LED_H = 11.4, 1.6, 1.6, 3.4
PAD_D = 10.4

# ------------------------------------------------------------------ letras de trazo
G = {
 "A": (0.5, [[(0,1),(0.25,0),(0.5,1)], [(0.1,0.62),(0.4,0.62)]]),
 "C": (0.48, [[(0.48,0.1),(0.38,0),(0.1,0),(0,0.14),(0,0.86),(0.1,1),(0.38,1),(0.48,0.9)]]),
 "D": (0.48, [[(0,0),(0,1),(0.28,1),(0.48,0.74),(0.48,0.26),(0.28,0),(0,0)]]),
 "E": (0.42, [[(0.42,0),(0,0),(0,1),(0.42,1)], [(0,0.5),(0.32,0.5)]]),
 "F": (0.42, [[(0.42,0),(0,0),(0,1)], [(0,0.5),(0.32,0.5)]]),
 "I": (0.06, [[(0.03,0),(0.03,1)]]),
 "K": (0.45, [[(0,0),(0,1)], [(0.45,0),(0,0.58)], [(0.13,0.43),(0.45,1)]]),
 "L": (0.4, [[(0,0),(0,1),(0.4,1)]]),
 "M": (0.56, [[(0,1),(0,0),(0.28,0.62),(0.56,0),(0.56,1)]]),
 "N": (0.46, [[(0,1),(0,0),(0.46,1),(0.46,0)]]),
 "O": (0.48, [[(0.1,0),(0.38,0),(0.48,0.13),(0.48,0.87),(0.38,1),(0.1,1),(0,0.87),(0,0.13),(0.1,0)]]),
 "P": (0.46, [[(0,1),(0,0),(0.38,0),(0.46,0.1),(0.46,0.4),(0.38,0.5),(0,0.5)]]),
 "R": (0.46, [[(0,1),(0,0),(0.38,0),(0.46,0.1),(0.46,0.4),(0.38,0.5),(0,0.5)], [(0.18,0.5),(0.46,1)]]),
 "S": (0.46, [[(0.46,0.1),(0.38,0),(0.08,0),(0,0.1),(0,0.38),(0.46,0.62),(0.46,0.9),(0.38,1),(0.08,1),(0,0.9)]]),
 "T": (0.5, [[(0,0),(0.5,0)], [(0.25,0),(0.25,1)]]),
 "U": (0.46, [[(0,0),(0,0.86),(0.1,1),(0.36,1),(0.46,0.86),(0.46,0)]]),
 "V": (0.5, [[(0,0),(0.25,1),(0.5,0)]]),
 "W": (0.62, [[(0,0),(0.15,1),(0.31,0.35),(0.47,1),(0.62,0)]]),
 "X": (0.46, [[(0,0),(0.46,1)], [(0.46,0),(0,1)]]),
 "Y": (0.5, [[(0,0),(0.25,0.5),(0.5,0)], [(0.25,0.5),(0.25,1)]]),
 "Z": (0.46, [[(0,0),(0.46,0),(0,1),(0.46,1)]]),
 "[": (0.18, [[(0.18,0),(0,0),(0,1),(0.18,1)]]),
 "]": (0.18, [[(0,0),(0.18,0),(0.18,1),(0,1)]]),
 "/": (0.35, [[(0,1),(0.35,0)]]),
 " ": (0.3, []),
}
WF = 0.72

out = []

def text(s, x, y, size, anchor="middle", rot=0, fill=WHITE, track=0.0, weight=1.0):
    """Texto con trazos rectos y uniformes. (x, y) = línea base."""
    h = size * 0.72
    gap = 0.16 * h + track
    total = sum(G[c][0] * h * WF for c in s) + gap * (len(s) - 1)
    cx = {"middle": -total / 2, "start": 0, "end": -total}[anchor]
    ca, sa = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    d = []
    for c in s:
        w, strokes = G[c]
        for st in strokes:
            pts = []
            for px, py in st:
                lx, ly = cx + px * WF * h, (py - 1) * h
                pts.append((x + lx * ca - ly * sa, y + lx * sa + ly * ca))
            d.append("M" + " L".join(f"{p:.3f},{q:.3f}" for p, q in pts))
        cx += w * WF * h + gap
    sw = max(0.28, 0.075 * h) * weight
    out.append(f'<path fill="none" stroke="{fill}" stroke-width="{sw:.3f}" stroke-linecap="square" '
               f'stroke-linejoin="miter" d="{" ".join(d)}"/>')

def line(pts, w=0.45, col=WHITE):
    d = "M" + " L".join(f"{a:.2f},{b:.2f}" for a, b in pts)
    out.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linejoin="miter"/>')

def dashed(x, y0, y1, dash=2.2, gap=1.2, w=0.45, col=WHITE):
    y = y0
    while y < y1:
        line([(x, y), (x, min(y + dash, y1))], w, col)
        y += dash + gap

def arrow(x1, y1, x2, y2, col=DIM, w=0.35):
    a = math.atan2(y2 - y1, x2 - x1); h = 1.0
    line([(x1, y1), (x2, y2)], w, col)
    for s in (1, -1):
        line([(x2, y2), (x2 - h * math.cos(a + s * 0.6), y2 - h * math.sin(a + s * 0.6))], w, col)

def text_arrows(s, x, y, size, rot, track=0.0, gap=0.6, length=1.4):
    """Flechas en los dos extremos del texto, alineadas con su eje."""
    h = size * 0.72
    total = sum(G[c][0] * h * WF for c in s) + (0.16 * h + track) * (len(s) - 1)
    ux, uy = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    cx, cy = x + uy * h / 2, y - ux * h / 2          # centro del texto (mitad de la altura)
    d0 = total / 2 + gap
    sx, sy = cx - ux * d0, cy - uy * d0
    ex, ey = cx + ux * d0, cy + uy * d0
    arrow(sx, sy, sx - ux * length, sy - uy * length)
    arrow(ex, ey, ex + ux * length, ey + uy * length)

def pm(x, y):
    for dx, plus in ((-4.4, False), (4.4, True)):
        out.append(f'<circle cx="{x+dx}" cy="{y}" r="1.55" fill="none" stroke="{WHITE}" stroke-width="0.35"/>')
        line([(x + dx - 0.85, y), (x + dx + 0.85, y)], 0.35)
        if plus:
            line([(x + dx, y - 0.85), (x + dx, y + 0.85)], 0.35)

def P(name):
    return LAYOUT[name][1], LAYOUT[name][2]

# ------------------------------------------------------------------ panel
def build_panel():
    out.append(f'<rect width="{W}" height="{H}" fill="{BG}"/>')
    text("VITRA", W / 2, 8.2, 7.6, track=0.7, weight=1.3)

    # conexiones
    line([(9.1, 14.9), (9.1, 22.0), (23.0, 22.0), (23.0, 14.9)])
    line([(10.4, 22.0), (10.4, 27.5)])
    line([(46.5, 19.0), (52.0, 19.0), (52.0, 25.0), (59.0, 25.0), (59.0, 27.2), (70.0, 27.2)])
    line([(67.0, 46.2), (67.0, 47.0), (70.3, 47.0), (70.3, 49.5)])
    line([(10.9, 61.5), (20.0, 61.5), (20.0, 55.0), (25.0, 55.0)])
    out.append(f'<path d="M 47.5 31.0 A 12 12 0 0 0 50.3 54.5 L 50.3 56.0" fill="none" stroke="{WHITE}" stroke-width="0.45"/>')
    dashed(50.3, 57.2, 59.4)
    for x in (8.9, 29.7, 70.9):
        dashed(x, 83.6, 92.4)
    line([(50.3, 71.5), (50.3, 80.8)])
    line([(29.7, 102.4), (29.7, 105.0), (27.5, 107.3)])

    # ventana de SIZE (las barras son luces)
    line([(24.6, 31.0), (24.6, 44.2), (36.8, 44.2)], 0.3, DIM)
    line([(23.6, 31.0), (23.6, 45.2), (36.8, 45.2)], 0.3, DIM)
    for i in range(5):
        x = 27.0 + i * 2.25
        y = 30.0
        while y < 43.0:
            line([(x, y), (x, min(y + 1.0, 43.0))], 0.35)
            y += 1.6

    # etiquetas
    text("L[M]", 14.8, 11.0, 4.2); text("R", 26.8, 11.0, 4.2)
    text("L[M]", 66.2, 11.0, 4.2); text("R", 78.0, 11.0, 4.2)
    for i, c in enumerate("MIX"):
        text(c, 33.3, 12.4 + i * 3.6, 4.4)
    text("DRY/", 33.6, 24.3, 3.2); text("WET", 49.4, 24.6, 3.2)
    text("LEVEL", 20.3, 28.2, 5.0)
    text("SIZE", 43.4, 29.4, 7.0, rot=-30)
    text_arrows("SIZE", 43.4, 29.4, 7.0, -30)
    text("DIFFUSE", 65.6, 38.0, 4.0, rot=90)
    text("COUPLE", 6.3, 54.0, 4.6)
    text("PLEXUS", 16.2, 71.6, 5.0, rot=40)
    text_arrows("PLEXUS", 16.2, 71.6, 5.0, 40)
    text("DECAY", 34.6, 68.0, 5.0, rot=55)
    out.append(f'<path d="M 37.9 74.5 Q 39.3 78.5 37.3 80.5" fill="none" stroke="{DIM}" stroke-width="0.35"/>')
    arrow(37.9, 80.0, 37.3, 80.6)
    out.append(f'<path d="M 35.9 83.3 c 0 -0.9 1.6 -0.9 1.6 0 c 0 0.9 1.6 0.9 1.6 0 c 0 -0.9 -1.6 -0.9 -1.6 0 '
               f'c 0 0.9 -1.6 0.9 -1.6 0 z" fill="none" stroke="{DIM}" stroke-width="0.4"/>')
    text("COLOR", 65.0, 72.0, 5.0, rot=-40)
    text_arrows("COLOR", 65.0, 72.0, 5.0, -40)
    pm(50.3, 58.6)
    for x in (8.9, 29.7, 70.9):
        pm(x, 88.4)
    text("SIZE", 53.7, 79.1, 4.6)
    text("SEND", 59.8, 94.0, 4.0, rot=55)
    text("PLEXUS", 6.3, 107.0, 4.6); text("DCY", 24.0, 107.0, 4.6)
    text("CV", 34.2, 106.0, 3.8, rot=-20); text("OUT", 36.6, 108.4, 3.2, rot=-20)
    text("COLOR", 75.0, 107.0, 4.6)
    text("SKEW", 63.0, 121.2, 5.0, rot=-55)
    arrow(50.4, 117.2, 47.6, 120.0, DIM, 0.45); text("L", 50.6, 121.0, 2.6, fill=DIM)
    arrow(60.6, 109.4, 63.8, 106.4, DIM, 0.45); text("R", 65.6, 109.4, 2.6, fill=DIM)
    line([(42.9, 102.2), (41.9, 102.2), (41.9, 106.4), (42.9, 106.4)], 0.35)
    line([(60.1, 102.2), (59.1, 102.2), (59.1, 106.4), (60.1, 106.4)], 0.35)

    # marcos de los jacks de CV y aros
    for name, (kind, x, y) in LAYOUT.items():
        if kind == "inBox":
            out.append(f'<rect x="{x-4.6:.2f}" y="{y-4.6:.2f}" width="9.2" height="9.2" rx="0.3" fill="{WHITE}"/>')
        elif kind == "inRing":
            out.append(f'<circle cx="{x}" cy="{y}" r="5.0" fill="none" stroke="{WHITE}" stroke-width="0.5"/>')
        elif kind == "pad":
            out.append(f'<circle cx="{x}" cy="{y}" r="{PAD_D/2+1.1:.2f}" fill="none" stroke="{WHITE}" stroke-width="0.55"/>')
        elif kind in ("bar", "led"):
            w, h = (BAR_W, BAR_H) if kind == "bar" else (LED_W, LED_H)
            out.append(f'<rect x="{x-w/2:.2f}" y="{y-h/2:.2f}" width="{w}" height="{h}" rx="{min(w,h)/2}" fill="#1b222c"/>')

def svg_doc(body, w, h):
    return (f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" '
            f'width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">\n{body}\n</svg>\n')

# ------------------------------------------------------------------ componentes
def knob_svgs(D):
    r = D / 2
    cap = D / 2.76
    c = r
    fg = (f'<defs><radialGradient id="g" cx="0.4" cy="0.35" r="0.7"><stop offset="0" stop-color="#ffffff"/>'
          f'<stop offset="0.8" stop-color="#ece8df"/><stop offset="1" stop-color="#cfc9bd"/></radialGradient></defs>'
          f'<rect x="{c-cap*0.22:.3f}" y="{c-cap*1.32:.3f}" width="{cap*0.44:.3f}" height="{cap*1.32:.3f}" fill="{WHITE}"/>'
          f'<circle cx="{c}" cy="{c}" r="{cap:.3f}" fill="url(#g)"/>')
    bg = [f'<circle cx="{c}" cy="{c}" r="{r-0.05:.3f}" fill="#06080c" stroke="#1c222c" stroke-width="0.1"/>']
    for i in range(18):
        a = math.radians(i * 20)
        bg.append(f'<line x1="{c+math.cos(a)*cap*1.15:.3f}" y1="{c+math.sin(a)*cap*1.15:.3f}" '
                  f'x2="{c+math.cos(a)*(r-0.2):.3f}" y2="{c+math.sin(a)*(r-0.2):.3f}" stroke="#222a35" stroke-width="0.35"/>')
    return svg_doc(fg, D, D), svg_doc("".join(bg), D, D)

def pad_svgs():
    D = PAD_D; c = D / 2
    frames = []
    for top, bot in (("#1d222b", "#05070a"), ("#3a4352", "#10141a")):
        frames.append(svg_doc(
            f'<defs><radialGradient id="p" cx="0.5" cy="0.4" r="0.7"><stop offset="0" stop-color="{top}"/>'
            f'<stop offset="1" stop-color="{bot}"/></radialGradient></defs>'
            f'<circle cx="{c}" cy="{c}" r="{c-0.05}" fill="url(#p)"/>', D, D))
    return frames

def write(path, s):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write(s)
    print("escrito", os.path.relpath(path, ROOT))

def main():
    build_panel()
    panel_body = "\n".join(out)
    write(os.path.join(ROOT, "res", "MetchaVitra.svg"), svg_doc(panel_body, W, H))

    comp = os.path.join(ROOT, "res", "components")
    knobs = {}
    for kind, D in KNOB_D.items():
        name = {"knobL": "VitraKnobLarge", "knobM": "VitraKnobMedium", "knobS": "VitraKnobSmall"}[kind]
        fg, bg = knob_svgs(D)
        write(os.path.join(comp, name + ".svg"), fg)
        write(os.path.join(comp, name + "_bg.svg"), bg)
        knobs[kind] = (fg, bg, D)
    p0, p1 = pad_svgs()
    write(os.path.join(comp, "VitraPad_0.svg"), p0)
    write(os.path.join(comp, "VitraPad_1.svg"), p1)

    hpp = ["// Generado por tools/make_vitra_panel.py: no editar a mano.", "#pragma once",
           "#include <rack.hpp>", "", "namespace vitra_layout {", ""]
    for name, (kind, x, y) in LAYOUT.items():
        hpp.append(f"static const rack::math::Vec {name} = rack::mm2px(rack::math::Vec({x:.3f}f, {y:.3f}f));")
    hpp += ["", f"static const rack::math::Vec BAR_SIZE = rack::mm2px(rack::math::Vec({BAR_W}f, {BAR_H}f));",
            f"static const rack::math::Vec LED_SIZE = rack::mm2px(rack::math::Vec({LED_W}f, {LED_H}f));",
            "", "} // namespace vitra_layout", ""]
    write(os.path.join(ROOT, "src", "VitraLayout.hpp"), "\n".join(hpp))

    if "--preview" in sys.argv:
        dst = sys.argv[sys.argv.index("--preview") + 1]
        prev = [panel_body]
        import re
        def inner(doc):
            return re.sub(r'^.*?<svg[^>]*>|</svg>\s*$', "", doc, flags=re.S)
        demo_angle = {"MIX_PARAM": 130, "SIZE_ATT_PARAM": 0, "PLEXUS_ATT_PARAM": 0,
                      "DECAY_ATT_PARAM": 0, "COLOR_ATT_PARAM": 0}
        colors = ["#5ff2e6", "#5ff2e6", "#5ff2e6", "#2a6e6a"]
        for name, (kind, x, y) in LAYOUT.items():
            if kind in knobs:
                fg, bg, D = knobs[kind]
                ang = demo_angle.get(name, -110)
                fgi = inner(fg).replace('id="g"', 'id="g_%s"' % name).replace("url(#g)", "url(#g_%s)" % name)
                prev.append(f'<g transform="translate({x-D/2:.3f},{y-D/2:.3f})">{inner(bg)}'
                            f'<g transform="rotate({ang} {D/2} {D/2})">{fgi}</g></g>')
            elif kind in ("in", "inBox", "inRing", "out"):
                hexp = " ".join(f"{x+3.9*math.cos(math.radians(30+60*i)):.2f},{y+3.9*math.sin(math.radians(30+60*i)):.2f}" for i in range(6))
                prev.append(f'<polygon points="{hexp}" fill="#b9bcc0" stroke="#555" stroke-width="0.15"/>'
                            f'<circle cx="{x}" cy="{y}" r="2.9" fill="#8e9196"/><circle cx="{x}" cy="{y}" r="1.85" fill="#030405"/>')
            elif kind == "pad":
                pdi = inner(p0).replace('id="p"', 'id="pp"').replace("url(#p)", "url(#pp)")
                prev.append(f'<g transform="translate({x-PAD_D/2},{y-PAD_D/2})">{pdi}</g>')
            elif kind == "bar":
                i = int(name[-1])
                prev.append(f'<rect x="{x-BAR_W/2:.2f}" y="{y-BAR_H/2:.2f}" width="{BAR_W}" height="{BAR_H}" rx="{BAR_H/2}" fill="{colors[i]}"/>')
            elif kind == "led":
                col = "#ff3b30" if name == "ENV_LIGHT" else "#ffd714"
                prev.append(f'<rect x="{x-LED_W/2:.2f}" y="{y-LED_H/2:.2f}" width="{LED_W}" height="{LED_H}" rx="{LED_W/2}" fill="{col}"/>')
        write(dst, svg_doc("\n".join(prev), W, H))

if __name__ == "__main__":
    main()
