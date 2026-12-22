#!/usr/bin/env python3
"""[RA] New file. Our three USB Loader GX themes, made from the loader's own pictures
(data/images) by recolouring them, with backgrounds of our own:

  Trophy Night  navy and gold, as on the PS2, N64 and Dreamcast
  Shelf         charcoal and mint, as on the PS2
  Gold Rush     cream and gold, as on the N64 and Dreamcast

  make_themes.py OUT FONTS    OUT/<Name>.them and OUT/<Name>/*.png, a
                              preview OUT/preview_<Name>.jpg, OUT/<Name>.zip

Some text is always black in the loader (buttons, tooltips, the game's
information), so what is behind it stays light in the dark themes too."""
import glob, math, os, random, re, shutil, sys, zipfile
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "data", "images")


def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (1, 3, 5))


THEMES = {
    "TrophyNight": dict(
        title="Trophy Night", dark=True, font="ChakraPetch-SemiBold.ttf", licence="ChakraPetch-OFL.txt",
        bg="#0D1324", panel="#141C33", panel2="#1D2947", line="#33446F", text="#E8ECF6", muted="#8F9AB8",
        accent="#F2B33D", accent_hi="#FFDF94", accent_lo="#8A5E12", sel="#2A3B70", over="#F2B33D", count="#F2B33D",
        name="#E8ECF6", light="#FFE9B8", light_lo="#D9A440"),
    "Shelf": dict(
        title="Shelf", dark=True, font="Barlow-Medium.ttf", licence="Barlow-OFL.txt",
        bg="#161616", panel="#1F1F1E", panel2="#2B2B2A", line="#454543", text="#F2F2F0", muted="#A3A39E",
        accent="#5FD3B0", accent_hi="#B4F2DF", accent_lo="#22705A", sel="#25584A", over="#FFFFFF", count="#5FD3B0",
        name="#F2F2F0", light="#D5F5EB", light_lo="#74C9AE"),
    "GoldRush": dict(
        title="Gold Rush", dark=False, font="ChakraPetch-SemiBold.ttf", licence="ChakraPetch-OFL.txt",
        bg="#F7F1E4", panel="#FFFCF4", panel2="#F3E9D2", line="#D9C79C", text="#28221A", muted="#7C6D52",
        accent="#D6961C", accent_hi="#F6CB6B", accent_lo="#7A5208", sel="#E9B949", over="#28221A", count="#A86E05",
        name="#5A3F0C", light="#FFF6DD", light_lo="#EBCB82"),
}

# What is a picture of a thing, not of the loader: left as it is
KEEP = re.compile(r"^(cero_|esrb_|pegi_|norating|player|rplayer|wiimote\d?\.|nunchuk|classic|gcncont|guitar|drums|dancepad|"
                  r"balance|wheel|zapper|wiispeak|microphone|motionplus|nintendods|wifi\d|boxBorder|nocover|nodisc|gxlogo|"
                  r"credits_bg|gc_|icon_folder|battery|little_star|one\.|favorite\.|not_favorite\.)")
# Black text goes on these, whatever the theme
LIGHT = re.compile(r"^(button_dialogue_box|settings_title|credits_button|tooltip_|gameinfo|addressbar|closebutton|exit_button|"
                   r"pageindicator|theme_box)")


# Round buttons with a grey sign in the middle that must stay readable
SIGN = re.compile(r"^(menu_button|settings_button|arrange|wiimote_poweroff|loader_mode|sdcard|wifi_btn|channel_btn)")


def ramp(x, stops):
    """x (0-255 array) through [(at, colour)]."""
    at = [s[0] for s in stops]
    return np.stack([np.interp(x, at, [s[1][c] for s in stops]) for c in range(3)], -1)


def recolour(im, t, light=False, stops=None):
    a = np.asarray(im.convert("RGBA")).astype(float)
    r, g, b, al = a[..., 0], a[..., 1], a[..., 2], a[..., 3]
    mx, mn = a[..., :3].max(-1), a[..., :3].min(-1)
    lum = .299 * r + .587 * g + .114 * b
    sat = np.where(mx > 0, (mx - mn) / np.maximum(mx, 1), 0)
    C = {k: rgb(v) for k, v in t.items() if isinstance(v, str) and v.startswith("#")}
    if stops:
        grey = ramp(lum, stops)
    elif light:                                     # a light thing with dark lettering
        grey = ramp(lum, [(0, (0, 0, 0)), (90, C["accent_lo"]), (170, C["light_lo"]), (225, C["light"]), (255, C["light"])])
    elif t["dark"]:                                 # light surfaces go dark, dark glyphs light
        grey = ramp(lum, [(0, (0, 0, 0)), (45, (0, 0, 0)), (95, C["text"]), (150, C["muted"]), (178, C["line"]),
                          (205, C["panel"]), (235, C["panel"]), (255, C["panel2"])])
    else:
        grey = ramp(lum, [(0, (0, 0, 0)), (90, C["text"]), (150, C["muted"]), (185, C["line"]), (215, C["panel2"]),
                          (240, C["panel"]), (255, C["panel"])])
    tint = ramp(lum, [(0, C["accent_lo"]), (90, C["accent_lo"]), (165, C["accent"]), (235, C["accent_hi"]), (255, C["accent_hi"])])
    blue = (b >= r) & (b >= g * .92)
    k = np.clip((sat - .10) / .25, 0, 1) * blue
    out = grey * (1 - k[..., None]) + tint * k[..., None]
    warm = (np.clip((sat - .35) / .25, 0, 1) * ~blue * (mx > 60))[..., None]      # red, yellow: they mean something
    out = out * (1 - warm) + a[..., :3] * warm
    return Image.fromarray(np.dstack([out, al]).clip(0, 255).astype("uint8"), "RGBA")


def rounded(size, r, fill, line=None, w=2):
    s = 4
    im = Image.new("RGBA", (size[0] * s, size[1] * s), (0, 0, 0, 0))
    ImageDraw.Draw(im).rounded_rectangle((0, 0, size[0] * s - 1, size[1] * s - 1), r * s, fill, line, w * s)
    return im.resize(size, Image.LANCZOS)


def trophy(size, colour):
    s = 4; n = size * s
    im = Image.new("L", (n, n), 0); d = ImageDraw.Draw(im)
    u = n / 100
    d.polygon([(26 * u, 10 * u), (74 * u, 10 * u), (70 * u, 46 * u), (58 * u, 62 * u), (42 * u, 62 * u), (30 * u, 46 * u)], 255)
    d.arc((8 * u, 14 * u, 40 * u, 48 * u), 80, 290, 255, int(7 * u)); d.arc((60 * u, 14 * u, 92 * u, 48 * u), 250, 100, 255, int(7 * u))
    d.rectangle((46 * u, 60 * u, 54 * u, 78 * u), 255); d.rectangle((32 * u, 76 * u, 68 * u, 84 * u), 255)
    d.rectangle((26 * u, 84 * u, 74 * u, 92 * u), 255)
    m = im.resize((size, size), Image.LANCZOS)
    out = Image.new("RGBA", (size, size), colour[:3] + (0,)); out.putalpha(m.point(lambda v: v * colour[3] // 255))
    return out


def scenery(name, t, wide):
    """The picture behind everything, 640x480; on a wide screen the Wii
    stretches it, so round things are drawn narrower for that one."""
    S = 2; W, H = 640 * S, 480 * S; kx = .75 if wide else 1
    C = {k: rgb(v) for k, v in t.items() if isinstance(v, str) and v.startswith("#")}
    im = Image.new("RGBA", (W, H), C["bg"] + (255,)); d = ImageDraw.Draw(im, "RGBA"); rnd = random.Random(5)
    if name == "TrophyNight":
        for cx, cy, r in ((560, 40, 190), (610, 60, 290), (70, 350, 150)):
            d.ellipse(((cx - r * kx) * S, (cy - r) * S, (cx + r * kx) * S, (cy + r) * S), None, C["line"] + (120,), 2)
        for _ in range(46):
            x, y, r = rnd.uniform(0, 640), rnd.uniform(0, 330), rnd.choice((.8, 1, 1.4))
            c = C["accent"] if rnd.random() < .35 else C["muted"]
            d.ellipse(((x - r * kx) * S, (y - r) * S, (x + r * kx) * S, (y + r) * S), c + (rnd.randint(70, 170),))
    elif name == "GoldRush":
        lay = Image.new("RGBA", (W, H), (0, 0, 0, 0)); q = ImageDraw.Draw(lay)
        ox, oy = 560 * S, 400 * S
        for i in range(0, 36, 2):
            a, b = math.radians(i * 10), math.radians(i * 10 + 10)
            q.polygon([(ox, oy), (ox + 1800 * math.cos(a) * kx, oy + 1800 * math.sin(a)), (ox + 1800 * math.cos(b) * kx, oy + 1800 * math.sin(b))],
                      C["accent_hi"] + (52,))
        im.alpha_composite(lay)
    else:
        d.rectangle((0, 40 * S, W, 292 * S), C["panel"] + (255,))
        d.line((0, 292 * S, W, 292 * S), C["line"] + (255,), S); d.line((0, 40 * S, W, 40 * S), C["panel2"] + (255,), S)
    return im.resize((640, 480), Image.LANCZOS)


def background(name, t, wide):
    src = Image.open(os.path.join(SRC, "wbackground.png" if wide else "background.png")).convert("RGBA")
    bar = recolour(src, t); a = np.asarray(src.convert("L")).astype(float)
    # the sky is the flat light part above the bar's blue edge
    rgbs = np.asarray(src.convert("RGB")).astype(int)
    blue = (rgbs[..., 2] - rgbs[..., 0]) > 40
    mask = np.zeros(a.shape, "uint8")
    for x in range(640):
        ys = np.nonzero(blue[300:, x])[0]
        mask[:300 + (ys[0] if len(ys) else 45), x] = 255
    m = Image.fromarray(mask)
    out = Image.composite(scenery(name, t, wide), bar, m)
    return out.convert("RGB")


def selection(t, size):
    C = {k: rgb(v) for k, v in t.items() if isinstance(v, str) and v.startswith("#")}
    im = rounded(size, 4, C["sel"] + (235,))
    s = 4; ar = Image.new("RGBA", (14 * s, 16 * s), (0, 0, 0, 0))
    ImageDraw.Draw(ar).polygon([(0, 0), (12 * s, 8 * s), (0, 16 * s)], (C["accent"] if t["dark"] else C["accent_lo"]) + (255,))
    im.alpha_composite(ar.resize((14, 16), Image.LANCZOS), (5, size[1] // 2 - 8))
    return im


def settings_bg(name, t):
    src = Image.open(os.path.join(SRC, "settings_background.png")).convert("RGBA")
    C = {k: rgb(v) for k, v in t.items() if isinstance(v, str) and v.startswith("#")}
    base = C["bg"]; up = C["panel"] if t["dark"] else C["panel2"]
    im = recolour(src, t, stops=[(0, base), (12, base), (40, up), (120, C["line"]), (200, C["accent"]), (255, C["accent"])])
    ImageDraw.Draw(im).rectangle((530, 0, 640, 66), base + (255,))     # a mark of ours for the wordmark
    im.alpha_composite(trophy(40, C["accent"] + (255,)), (574, 24))
    return im.convert("RGB")


def colours(t):
    """Every colour the loader lets a theme set."""
    def c(h): return "r=%d g=%d b=%d a=255" % rgb(h)
    seen = {}
    for f in glob.glob(os.path.join(HERE, "..", "source", "**", "*.c*"), recursive=True):
        for m in re.finditer(r'thColor\("([^"]*)"\)', open(f, encoding="latin-1").read()):
            seen[m.group(1)] = 1
    out = {}
    for key in sorted(seen):
        k = key.split(" - ", 1)[1]
        if "banner icon highlite" in k: v = c(t["accent"])
        elif "banner icon frame color" in k: v = c(t["panel2"])
        elif "banner icon frame" in k: continue
        elif "RetroAchievements count" in k: v = c(t["count"])
        elif "carousel game name" in k: v = c(t["name"])
        elif "banner window playcount" in k: v = c("#28221A")      # on the Wii's own light grey, in every theme
        elif k == "clock color": v = c(t["muted"])[:-3] + "240"
        elif "list text color over" in k: v = c(t["over"])
        elif k in ("prompt windows button text color", "game window details button text color"): v = c("#1A1408" if t["dark"] else t["text"])
        elif "details button over" in k: v = c(t["accent_lo"])
        elif "settings title text" in k: v = c("#1A1408")
        elif k in ("hdd info color", "game count color"): v = c(t["muted"])
        elif k in ("game id text color", "region info text color"): v = c(t["accent"] if t["dark"] else t["count"])
        else: v = c(t["text"])
        out[key] = v
    return out


def make(name, t, out, fonts):
    d = os.path.join(out, name); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in sorted(glob.glob(os.path.join(SRC, "*.png"))):
        b = os.path.basename(f)
        if KEEP.match(b) or "background" in b: continue
        im = Image.open(f)
        stops = None
        if SIGN.match(b):
            C = {k: rgb(t[k]) for k in ("text", "muted", "panel", "panel2")}
            stops = [(0, (0, 0, 0)), (60, (0, 0, 0) if t["dark"] else C["text"]), (95, C["text"]), (165, C["text"] if t["dark"] else C["muted"]),
                     (184, C["muted"]), (203, C["panel2"]), (222, C["panel"] if t["dark"] else C["panel2"]), (255, C["panel2"] if t["dark"] else C["panel"])]
        recolour(im, t, light=bool(LIGHT.match(b)), stops=stops).save(os.path.join(d, b))
    for b in ("favorite.png", "not_favorite.png"):      # version 1 had its own, to be written over
        shutil.copyfile(os.path.join(SRC, b), os.path.join(d, b))
    background(name, t, False).save(os.path.join(d, "background.png"))
    background(name, t, True).save(os.path.join(d, "wbackground.png"))
    settings_bg(name, t).save(os.path.join(d, "settings_background.png"))
    for b in ("bg_options_entry.png", "bg_browser_selection.png", "checkBoxSelection.png"):
        selection(t, Image.open(os.path.join(SRC, b)).size).save(os.path.join(d, b))
    shutil.copyfile(os.path.join(fonts, t["font"]), os.path.join(d, "font.ttf"))
    shutil.copyfile(os.path.join(fonts, t["licence"]), os.path.join(d, t["licence"]))
    with open(os.path.join(out, name + ".them"), "w", newline="\n") as f:
        f.write('# USB Loader GX theme: %s, by croissantpigbear. Made by theme-maker/make_themes.py\n'
                'msgid ""\nmsgstr ""\n"Theme-Title: %s\\n"\n"Theme-Team: croissantpigbear\\n"\n"Theme-Version: 2\\n"\n'
                '"Theme-Layout: 2\\n"\n"Image-Folder: %s\\n"\n\n' % (t["title"], t["title"], name))
        for k, v in colours(t).items():
            f.write('msgid "%s"\nmsgstr "%s"\n\n' % (k, v))


if __name__ == "__main__":
    out, fonts = sys.argv[1:3]
    os.makedirs(out, exist_ok=True)
    sys.path.insert(0, HERE)
    from preview import preview
    for name, t in THEMES.items():
        make(name, t, out, fonts)
        preview(name, t, os.path.join(out, name), SRC).save(os.path.join(out, f"preview_{name}.jpg"), quality=90)
        with zipfile.ZipFile(os.path.join(out, name + ".zip"), "w", zipfile.ZIP_DEFLATED) as z:
            z.write(os.path.join(out, name + ".them"), name + ".them")
            for f in sorted(os.listdir(os.path.join(out, name))): z.write(os.path.join(out, name, f), f"{name}/{f}")
        print(name, os.path.getsize(os.path.join(out, name + ".zip")) // 1024, "KB")
