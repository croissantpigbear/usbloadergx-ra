#!/usr/bin/env python3
"""[RA] New file. The pictures of the loading screen of USB Loader GX RA (StartUpProcess.cpp).

  make_startup.py        writes data/images/startup_bg.png and startup_art.png

startup_bg.png is the whole 640x480 screen and is stretched on a wide one.
startup_art.png is the trophy, the original logo and the gold line; it is see
through, so that the loader can keep its shape on a wide screen."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
IMAGES = os.path.join(ROOT, "data", "images")
GOLD = (242, 179, 61)


def trophy(w, h):
    """The one make_icon.py draws, larger and without its grey halo."""
    src = open(os.path.join(ROOT, "theme-maker", "make_icon.py")).read()
    ns = {}
    exec(src.split("icon = Image.open")[0].replace("S = 16", "S = 40"), ns)
    a = np.array(ns["im"])
    a[(a[..., :3] == 200).all(-1), 3] = 0
    return Image.fromarray(a).resize((w, h), Image.LANCZOS)


# background: blue to near black, with a gold glow behind the trophy
t = np.arange(480)[:, None, None] / 480
bg = np.repeat(np.array([18, 34, 58]) - t * np.array([10, 22, 36]), 640, 1)
g = Image.new("L", (640, 480), 0)
ImageDraw.Draw(g).ellipse((200, 10, 440, 250), fill=255)
g = np.asarray(g.filter(ImageFilter.GaussianBlur(45)), float)[..., None] / 255 * .31
bg = bg * (1 - g) + np.array(GOLD) * g
noise = np.random.default_rng(1).random((480, 640, 1))      # hides the steps
Image.fromarray(np.floor(bg + noise).clip(0, 255).astype("uint8")).save(os.path.join(IMAGES, "startup_bg.png"))

# art: 400x340, its left top corner at 120,36 of the screen
art = Image.new("RGBA", (400, 340), (0, 0, 0, 0))
logo = Image.open(os.path.join(IMAGES, "gxlogo.png")).convert("RGB").resize((400, 238), Image.LANCZOS)
c = np.asarray(logo, float)
a = c.max(-1, keepdims=True)                                # its black becomes see through
rgb = np.where(a > 0, c * 255 / np.maximum(a, 1), 0)
art.alpha_composite(Image.fromarray(np.concatenate([rgb, a], -1).round().astype("uint8"), "RGBA"), (0, 99))
art.alpha_composite(trophy(135, 162), (132, 2))
line = Image.new("RGBA", (400 * 4, 340 * 4), GOLD + (0,))
ImageDraw.Draw(line).rounded_rectangle((140 * 4, 276 * 4, 260 * 4, 279 * 4), 6, fill=GOLD + (255,))
art.alpha_composite(line.resize((400, 340), Image.LANCZOS))
art.save(os.path.join(IMAGES, "startup_art.png"))
