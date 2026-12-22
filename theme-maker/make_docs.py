#!/usr/bin/env python3
"""[RA] New file. The README's picture of the loading screen, docs/loading.png,
drawn from the loader's own pictures and font at StartUpProcess.cpp's places.
The pictures of the themes there are preview.py's.

    python3 theme-maker/make_docs.py"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
DATA = os.path.join(ROOT, "data")
version = open(os.path.join(ROOT, "version-ra.txt")).read().strip()
rev = open(os.path.join(ROOT, "version.txt")).read().strip()

im = Image.open(os.path.join(DATA, "images", "startup_bg.png")).convert("RGBA")
art = Image.open(os.path.join(DATA, "images", "startup_art.png")).convert("RGBA")
im.alpha_composite(art, (320 - art.width // 2, 240 - 34 - art.height // 2))
d = ImageDraw.Draw(im)


def text(x, y, s, size, color, anchor):
    d.text((x, y), s, font=ImageFont.truetype(os.path.join(DATA, "fonts", "font.ttf"), size), fill=color, anchor=anchor)


text(320, 240 + 95, "Loading...", 24, (255, 223, 148), "mm")
text(23, 480 - 20, f"USB Loader GX RA  {version}   based on v4.0 Rev. {rev} / Unofficial", 18, (170, 185, 205), "lb")
os.makedirs(os.path.join(ROOT, "docs"), exist_ok=True)
im.convert("RGB").save(os.path.join(ROOT, "docs", "loading.png"))
