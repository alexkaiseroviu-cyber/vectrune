"""Generates the Vectrune logo as SVG and a PNG preview from one geometry definition.

Concept: two wishbone arms form a V (chassis geometry), and a horizontal
balance bar with a slider knob represents the tune-balance control.
"""
from PIL import Image, ImageDraw
import math, pathlib

BG = "#0B0B0D"          # near-black OLED background
ARM = "#F4F4F5"         # off-white chassis arms
ACCENT = "#FF7A1A"      # signal orange: balance bar and knob
SIZE = 512

LEFT = ((136, 128), (256, 372))
RIGHT = ((376, 128), (256, 372))
BAR = ((150, 250), (362, 250))
KNOB = (300, 250)
ARM_W, BAR_W, KNOB_R, RADIUS = 40, 14, 28, 112

def write_svg(path):
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE}" height="{SIZE}" viewBox="0 0 {SIZE} {SIZE}">
  <rect width="{SIZE}" height="{SIZE}" rx="{RADIUS}" fill="{BG}"/>
  <g stroke="{ARM}" stroke-width="{ARM_W}" stroke-linecap="round" fill="none">
    <line x1="{LEFT[0][0]}" y1="{LEFT[0][1]}" x2="{LEFT[1][0]}" y2="{LEFT[1][1]}"/>
    <line x1="{RIGHT[0][0]}" y1="{RIGHT[0][1]}" x2="{RIGHT[1][0]}" y2="{RIGHT[1][1]}"/>
  </g>
  <line x1="{BAR[0][0]}" y1="{BAR[0][1]}" x2="{BAR[1][0]}" y2="{BAR[1][1]}" stroke="{ACCENT}" stroke-width="{BAR_W}" stroke-linecap="round"/>
  <circle cx="{KNOB[0]}" cy="{KNOB[1]}" r="{KNOB_R}" fill="{ACCENT}" stroke="{BG}" stroke-width="10"/>
</svg>
'''
    pathlib.Path(path).write_text(svg)

def write_png(path, out=1024, ss=4):
    S = SIZE * ss
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([0, 0, S - 1, S - 1], radius=RADIUS * ss, fill=BG)

    def thick_line(p0, p1, w, color):
        (x0, y0), (x1, y1) = [(x * ss, y * ss) for x, y in (p0, p1)]
        r = w * ss / 2
        d.line([(x0, y0), (x1, y1)], fill=color, width=int(w * ss))
        d.ellipse([x0 - r, y0 - r, x0 + r, y0 + r], fill=color)
        d.ellipse([x1 - r, y1 - r, x1 + r, y1 + r], fill=color)

    thick_line(*LEFT, ARM_W, ARM)
    thick_line(*RIGHT, ARM_W, ARM)
    thick_line(*BAR, BAR_W, ACCENT)
    kx, ky = KNOB[0] * ss, KNOB[1] * ss
    kr = KNOB_R * ss
    d.ellipse([kx - kr - 10 * ss, ky - kr - 10 * ss, kx + kr + 10 * ss, ky + kr + 10 * ss], fill=BG)
    d.ellipse([kx - kr, ky - kr, kx + kr, ky + kr], fill=ACCENT)

    img.resize((out, out), Image.LANCZOS).save(path)

if __name__ == "__main__":
    here = pathlib.Path(__file__).parent
    write_svg(here / "vectrune-logo.svg")
    write_png(here / "vectrune-logo-1024.png")
    print("wrote", here / "vectrune-logo.svg", "and", here / "vectrune-logo-1024.png")
