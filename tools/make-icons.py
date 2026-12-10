#!/usr/bin/env python3
"""Regenerates every icon from resources/icon.svg.

Needs:  pip install cairosvg pillow
Writes: resources/icons/*.png, resources/icon.png, packaging/windows/ronto.ico,
        android-app/assets/icon-*.png (Android adaptive icon sources) and android-app/www/logo.png
"""
import io
import os
import re

import cairosvg
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
svg = open(os.path.join(ROOT, "resources/icon.svg"), encoding="utf-8").read()


def render(source, size):
    png = cairosvg.svg2png(bytestring=source.encode("utf-8"), output_width=size, output_height=size)
    return Image.open(io.BytesIO(png)).convert("RGBA")


def out(*parts):
    path = os.path.join(ROOT, *parts)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    return path


# plain PNG sizes (Linux hicolor theme, window icon, in-app logo)
for n in (16, 32, 48, 64, 128, 256, 512):
    render(svg, n).save(out("resources/icons", f"{n}x{n}.png"))
render(svg, 256).save(out("resources/icon.png"))
render(svg, 128).save(out("android-app/www/logo.png"))

# Windows .ico
render(svg, 512).save(out("packaging/windows/ronto.ico"),
                      sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])

# Android adaptive icon: background = the gradient square, foreground = everything else, scaled into the safe zone
bg = re.search(r'<rect\s+width="512"\s+height="512".*?id="rect2".*?/>', svg, re.S)
assert bg, "background rect (id=rect2) not found in icon.svg"
rest = svg.replace(bg.group(0), "")
i = rest.rfind("</defs>") + len("</defs>")   # content starts after the last <defs> block
fg = rest[:i] + '<g transform="translate(256 256) scale(.62) translate(-256 -231)">' + rest[i:].replace("</svg>", "</g></svg>")
gradient = '<linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#7c3aed"/><stop offset="1" stop-color="#f97316"/></linearGradient>'
bg_svg = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><defs>{gradient}</defs><rect width="512" height="512" fill="url(#g)"/></svg>'
render(svg, 1024).save(out("android-app/assets/icon-only.png"))
render(fg, 1024).save(out("android-app/assets/icon-foreground.png"))
render(bg_svg, 1024).save(out("android-app/assets/icon-background.png"))
print("icons written")
