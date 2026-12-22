#!/usr/bin/env python3
"""[RA] New file. HBC/icon.png for USB Loader GX RA: the original icon (from git) with a
trophy where the drive was, in the same sticker outline.

  make_icon.py ORIGINAL OUT"""
import sys
from PIL import Image, ImageDraw, ImageFilter

S = 16                                  # drawn this much bigger
W, H = 40, 48                           # the part of the 128x48 icon it takes


def layer(draw):
    im = Image.new("L", (W * S, H * S), 0)
    draw(ImageDraw.Draw(im), lambda *v: [x * S for x in v])
    return im


def body(d, p):                         # cup, stem and foot
    d.polygon(p(11.5, 7, 30.5, 7, 30, 17, 27.5, 22.5, 23.2, 25.5, 18.8, 25.5, 14.5, 22.5, 12, 17), 255)
    d.rectangle(p(19, 25, 23, 33), 255)
    d.rounded_rectangle(p(15.5, 32, 26.5, 35.5), S, 255)
    d.rounded_rectangle(p(12.5, 35, 29.5, 41), S, 255)


def handles(d, p):
    d.ellipse(p(5.5, 8.5, 17.5, 20.5), 255); d.ellipse(p(24.5, 8.5, 36.5, 20.5), 255)
    d.ellipse(p(8.7, 11.7, 14.3, 17.3), 0); d.ellipse(p(27.7, 11.7, 33.3, 17.3), 0)


def grow(mask, r):                      # by r icon pixels, round
    n = int(r * S)
    big = mask.filter(ImageFilter.GaussianBlur(n * .5))
    return big.point(lambda v: 255 if v > 8 else 0).filter(ImageFilter.GaussianBlur(S * .25))


def paint(im, mask, colour):
    im.paste(Image.new("RGBA", im.size, colour), (0, 0), mask)


cup, ears = layer(body), layer(handles)
shape = Image.composite(Image.new("L", cup.size, 255), cup, ears)
solid = Image.composite(Image.new("L", cup.size, 255), shape, layer(lambda d, p: (d.ellipse(p(5.5, 8.5, 17.5, 20.5), 255), d.ellipse(p(24.5, 8.5, 36.5, 20.5), 255))))
im = Image.new("RGBA", cup.size, (0, 0, 0, 0))
halo = grow(solid, 2.4)
im = Image.merge("RGBA", [Image.new("L", cup.size, v) for v in (200, 200, 200)] + [halo])
paint(im, grow(solid, 1.1), (74, 60, 34, 255))              # dark line
paint(im, ears, (214, 150, 28, 255))
paint(im, layer(lambda d, p: (d.ellipse(p(8.7, 11.7, 14.3, 17.3), 255), d.ellipse(p(27.7, 11.7, 33.3, 17.3), 255))), (74, 60, 34, 255))
paint(im, cup, (242, 179, 61, 255))
paint(im, layer(lambda d, p: d.polygon(p(24.5, 9, 30.5, 9, 30, 17, 27.5, 22.5, 23.2, 25.5, 22, 25.5, 24.5, 20), 255)), (214, 150, 28, 255))
paint(im, layer(lambda d, p: d.rectangle(p(11.5, 7, 30.5, 9.6), 255)), (255, 223, 148, 255))   # rim
paint(im, layer(lambda d, p: d.rounded_rectangle(p(14.2, 11.5, 16.6, 19), S, 255)), (255, 236, 184, 255))   # shine
paint(im, layer(lambda d, p: d.rectangle(p(12.5, 38.5, 29.5, 41), 255)), (190, 126, 20, 255))
trophy = im.resize((W, H), Image.LANCZOS)

icon = Image.open(sys.argv[1]).convert("RGBA")
icon.paste((0, 0, 0, 0), (0, 0, 39, 48))
icon.alpha_composite(trophy, (0, 0))
icon.save(sys.argv[2])
