#!/usr/bin/env python3
"""Store art for M3 Expressive: 720x320 banner + 144/80 px icons.

Uses real emulator screenshots from store/screenshots_emery/ and the
watchface's own Antonio font. Drawn at 2x, downsampled for clean edges.

Usage: python3 tools/make_store_art.py
"""
import math, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHOTS = os.path.join(ROOT, "store", "screenshots_emery")
OUT = os.path.join(ROOT, "store")
FONT = lambda w, s: ImageFont.truetype(os.path.join(ROOT, "resources", "fonts", f"Antonio-{w}.ttf"), s)

# Default Green theme as the Pebble Time 2 display renders it
CONTAINER = (199, 240, 200)
ON_CONTAINER = (43, 74, 44)
MID = (156, 214, 160)       # tonal step between the two, for shapes
SOFT = (178, 228, 181)
X = 2                       # supersampling


def cookie(cx, cy, r, lobes=9, depth=0.07, rot=0.0, steps=720):
    """M3 Expressive 'cookie' shape: a circle with soft scalloped edge."""
    pts = []
    for i in range(steps):
        t = 2 * math.pi * i / steps
        rr = r * (1 + depth * math.cos(lobes * (t + rot)))
        pts.append((cx + rr * math.cos(t), cy + rr * math.sin(t)))
    return pts


def fit_text(text, font, w, h, fill):
    """Render text, crop to its ink and stretch it into a w x h box,
    the same way the watch's condensed digit bitmaps are made."""
    l, t, r, b = font.getbbox(text)
    im = Image.new("L", (r - l + 20, b - t + 20), 0)
    ImageDraw.Draw(im).text((10 - l, 10 - t), text, font=font, fill=255)
    im = im.crop(im.getbbox()).resize((int(w), int(h)), Image.LANCZOS)
    out = Image.new("RGBA", im.size, fill + (0,))
    out.putalpha(im)
    return out


def watch(shot, scale):
    """A screenshot in a simple rounded black bezel (banner only; the
    store screenshots themselves stay unframed as required)."""
    im = Image.open(os.path.join(SHOTS, shot)).convert("RGB")
    sw, sh = round(im.size[0] * scale), round(im.size[1] * scale)
    big = im.resize((im.size[0] * 4, im.size[1] * 4), Image.NEAREST)  # keep pixels crisp
    im = big.resize((sw, sh), Image.LANCZOS)
    b = 14 * X
    w, h = sw + 2 * b, sh + 2 * b
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(out)
    d.rounded_rectangle((0, 0, w - 1, h - 1), radius=34 * X, fill=(24, 24, 24, 255))
    mask = Image.new("L", (sw, sh), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, sw - 1, sh - 1), radius=12 * X, fill=255)
    out.paste(im, (b, b), mask)
    return out


def shadow_paste(canvas, img, xy, blur=18 * X, offset=(0, 10 * X), alpha=70):
    sh = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    a = img.split()[3].point(lambda v: alpha if v else 0)
    blk = Image.new("RGBA", img.size, (0, 0, 0, 255))
    blk.putalpha(a)
    sh.paste(blk, (xy[0] + offset[0], xy[1] + offset[1]), blk)
    canvas.alpha_composite(sh.filter(ImageFilter.GaussianBlur(blur)))
    canvas.alpha_composite(img, xy)


def chip(d, x, y, text, font, fill, fg, padx=14 * X, h=34 * X):
    w = d.textlength(text, font=font)
    d.rounded_rectangle((x, y, x + w + 2 * padx, y + h), radius=h // 2, fill=fill)
    l, t, r, b = d.textbbox((0, 0), text, font=font)
    d.text((x + padx, y + (h - (b - t)) / 2 - t), text, font=font, fill=fg)
    return x + w + 2 * padx


def banner():
    W, H = 720 * X, 320 * X
    c = Image.new("RGBA", (W, H), CONTAINER + (255,))
    d = ImageDraw.Draw(c)
    # Expressive shapes: big cookie behind the watches, a pill and a dot
    d.polygon(cookie(540 * X, 160 * X, 165 * X, lobes=10, depth=0.06, rot=0.1), fill=MID)
    d.rounded_rectangle((-60 * X, 262 * X, 250 * X, 352 * X), radius=45 * X, fill=SOFT)
    d.ellipse((330 * X, -40 * X, 410 * X, 40 * X), fill=SOFT)

    # Three watches, fanned: purple dark, orange, green in front
    k = 0.74 * X
    back1 = watch("2_purple_dark_weather.png", k).rotate(9, resample=Image.BICUBIC, expand=True)
    back2 = watch("4_orange_sunset.png", k).rotate(-9, resample=Image.BICUBIC, expand=True)
    front = watch("1_green_sunrise.png", k)
    shadow_paste(c, back1, (402 * X, 62 * X))
    shadow_paste(c, back2, (504 * X, 62 * X))
    shadow_paste(c, front, (452 * X, 44 * X), alpha=90)

    # Title block
    title = FONT(700, 74 * X)
    sub = FONT(400, 25 * X)
    small = FONT(700, 17 * X)
    d.text((36 * X, 34 * X), "M3", font=title, fill=ON_CONTAINER)
    d.text((36 * X, 108 * X), "EXPRESSIVE", font=title, fill=ON_CONTAINER)
    d.text((38 * X, 196 * X), "Material 3 watchface for Pebble Time 2", font=sub, fill=ON_CONTAINER)
    x = 36 * X
    x = chip(d, x, 238 * X, "6 THEMES · LIGHT & DARK", small, ON_CONTAINER, CONTAINER) + 8 * X
    chip(d, x, 238 * X, "SUN · STEPS · WEATHER", small, (255, 255, 255), ON_CONTAINER)

    c.convert("RGB").resize((720, 320), Image.LANCZOS).save(os.path.join(OUT, "banner_720x320.png"))


def icon(size):
    S = 144 * X
    c = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(c)
    d.polygon(cookie(S / 2, S / 2, S * 0.455, lobes=9, depth=0.055, rot=0.17), fill=CONTAINER)
    # Mini face with the watch's proportions: hour digits 44x150,
    # minute digits 32x114 (top-aligned), pill under the minutes.
    k = S * 0.50 / 150
    hw, hh, mw, mh = 44 * k, 150 * k, 32 * k, 114 * k
    gap_d, gap_hm = 4 * k, 9 * k
    total = 2 * hw + gap_d + gap_hm + 2 * mw + 3 * k
    x = (S - total) / 2
    y = (S - hh) / 2
    f = FONT(300, 400)
    for ch in "07":
        g = fit_text(ch, f, hw, hh, ON_CONTAINER); c.alpha_composite(g, (round(x), round(y))); x += hw + gap_d
    x += gap_hm - gap_d
    mx = x
    for ch in "15":
        g = fit_text(ch, f, mw, mh, ON_CONTAINER); c.alpha_composite(g, (round(x), round(y))); x += mw + 3 * k
    pw = 2 * mw + 3 * k
    ph = pw * 26 / 64
    d.rounded_rectangle((mx, y + hh - ph, mx + pw, y + hh), radius=ph / 2, fill=ON_CONTAINER)
    c.resize((size, size), Image.LANCZOS).save(os.path.join(OUT, f"icon_{size}x{size}.png"))


if __name__ == "__main__":
    banner()
    icon(144)
    icon(80)
    print("ok")
