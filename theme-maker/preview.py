"""[RA] New file. A theme's picture for Retro Shelf: the list and the covers, drawn from the
theme's own files at the loader's own places (layout 2, wide screen)."""
import os, re
from PIL import Image, ImageDraw, ImageFont

GAMES = [("Attic Detective", ""), ("Bramble Kart", ""), ("Castle Lantern III", "RA 0/52"), ("Donut Kingdom", ""),
         ("Galaxy Runner 2", "RA 41/150"), ("Island Racer", "RA 12/98"), ("Moonlit Garden", "RA 3/60"), ("Paper Heroes", ""),
         ("Star Farmer", "RA 60/60")]
COV = ["#2F5D8C", "#7A3B3B", "#4B6B3C", "#C07B2C", "#5A4A8C", "#2C7A78", "#8C4A6E"]


def preview(name, t, d, src):
    def img(n): return Image.open(os.path.join(d, n) if os.path.exists(os.path.join(d, n)) else os.path.join(src, n)).convert("RGBA")
    f = lambda s: ImageFont.truetype(os.path.join(d, "font.ttf"), s)
    clock = ImageFont.truetype(os.path.join(src, "..", "fonts", "clock.ttf"), 38)
    X = 853 / 640
    pages = []
    for view in ("list", "covers"):
        im = img("wbackground.png").resize((853, 480), Image.LANCZOS); q = ImageDraw.Draw(im)
        def put(n, x, y, w=.8, s=1):
            i = img(n); i = i.resize((int(i.width * w * X * s), int(i.height * s)), Image.LANCZOS)
            im.alpha_composite(i, (int(x * X + img(n).width * X * (1 - w * s) / 2), int(y + img(n).height * (1 - s) / 2)))
        put("settings_button.png", 56, 360); put("menu_button.png", 492, 360); put("wiimote_poweroff.png", 156, 403)
        put("sdcard.png", 20, 369); put("loader_mode.png", 586, 369)
        put("arrangeCarousel.png" if view == "list" else "arrangeBannerGrid.png", 432, 403)
        for n, x in (("searchIcon.png", 203), ("abcIcon.png", 240), ("favIcon.png", 268), ("category_gray.png", 295), ("lock_gray.png", 322), ("browser.png", 349), ("button_install.png", 376), ("dvd_gray.png", 402)):
            put(n, x, 367)
        def txt(x, y, s, size, col, anchor="lm"): q.text((x * X, y), s, font=f(size), fill=col, anchor=anchor)
        txt(320, 422, "61.4GB of 232.8GB free", 17, t["muted"], "mm"); txt(320, 445, "Games: 84", 17, t["muted"], "mm")
        q.text((320 * X, 334), "20:26", font=clock, fill=t["muted"], anchor="mm")
        if view == "list":
            txt(38, 38, "NTSC-U", 19, t["accent"] if t["dark"] else t["count"])
            cover(im, 34 * X, 60, 150, 212, COV[4], f(20), "Galaxy\nRunner 2")
            put("bg_options.png", 218, 29, 1); put("scrollbar_arrowup.png", 575, 40, 1); put("scrollbar_arrowdown.png", 575, 282, 1); put("scrollbar_box.png", 575, 100, 1)
            for i, (g, c) in enumerate(GAMES):
                y = 29 + 4 + 30 * i
                if i == 4: put("bg_options_entry.png", 223, y + 1, 1)
                txt(247, y + 15, g, 19, t["over"] if i == 4 else t["text"])
                if c: txt(562, y + 15, c, 17, t["count"] if not (i == 4 and not t["dark"]) else t["accent_lo"], "rm")
        else:
            for k in (0, 6, 1, 5, 2, 4, 3):
                dx = k - 3; w, h = (150, 212) if k != 3 else (172, 244)
                c = Image.new("RGBA", (w + 40, h + 40), (0, 0, 0, 0)); cover(c, 20, 20, w, h, COV[k], f(19), GAMES[k + 1][0].replace(" ", "\n", 1))
                c = c.rotate(-dx * 7, Image.BICUBIC, True)
                im.alpha_composite(c, (max(-0, int(426 + dx * 136 - c.width / 2)), int(150 + abs(dx) ** 1.7 * 11 - c.height / 2))) if 0 <= 426 + dx * 136 - c.width / 2 else \
                    im.alpha_composite(c.crop((int(c.width / 2 - 426 - dx * 136), 0, c.width, c.height)), (0, int(150 + abs(dx) ** 1.7 * 11 - c.height / 2)))
            put("startgame_arrow_left.png", 20, 21); put("startgame_arrow_right.png", 568, 21)
            q = ImageDraw.Draw(im); n, c = "Galaxy Runner 2", "RA 41/150"; F = f(18)
            wn, wc = q.textlength(n, F), q.textlength(c, F); x = (853 - wn - wc - 18) / 2
            q.text((x, 296), n, font=F, fill=t["name"], anchor="lm"); q.text((x + wn + 18, 296), c, font=F, fill=t["count"], anchor="lm")
        pages.append(im.convert("RGB"))
    # both on one 4:3 picture, the way Retro Shelf's cards show it
    bg = tuple(int(int(t["bg"][k:k + 2], 16) * (.55 if t["dark"] else .9)) for k in (1, 3, 5))
    out = Image.new("RGB", (1200, 900), bg); q = ImageDraw.Draw(out)
    for p, x, y in ((pages[0], 30, 30), (pages[1], 1200 - 853 - 30, 900 - 480 - 30)):
        q.rectangle((x - 3, y - 3, x + 855, y + 482), t["accent"] if t["dark"] else t["accent_lo"]); out.paste(p, (x, y))
    return out


def cover(im, x, y, w, h, col, font, label):
    d = ImageDraw.Draw(im, "RGBA")
    d.rounded_rectangle((x, y, x + w, y + h), 5, col, (240, 240, 240, 255), 3)
    c = tuple(int(int(col[k:k + 2], 16) * .6 + 255 * .4) for k in (1, 3, 5)) + (255,)
    d.ellipse((x + w * .2, y + h * .36, x + w * .8, y + h * .36 + w * .6), None, c, 5)
    d.multiline_text((x + w / 2, y + h * .16), label, font=font, fill=(255, 255, 255, 235), anchor="mm", align="center", spacing=2)
