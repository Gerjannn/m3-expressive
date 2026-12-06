#!/usr/bin/env python3
"""Render the big clock digits and AM/PM labels as 2-bit (4 grey level)
palettised PNGs for the Pebble resource pipeline.

Grey levels are coverage, not colour: 255 = background, 0 = full ink.
main.c reads each bitmap's palette at runtime and replaces it with a
blend between the theme's container and on-container colours, so a
single set of resources serves every theme.

Usage: python3 tools/gen_bitmaps.py   (run from the project root)
"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONTS = os.path.join(ROOT, "resources", "fonts")
OUT = os.path.join(ROOT, "resources", "images")

# Target boxes (must match layout constants in src/c/main.c)
HOUR_W, HOUR_H = 44, 150
MIN_W, MIN_H = 32, 114
AMPM_W, AMPM_H = 67, 26
PILL_W, PILL_H = 64, 26

SS = 4  # supersampling factor
GREYS = [255, 170, 85, 0]  # index k = ink level 0..3


def render_ink(text, font_path, size):
    """Return a supersampled L image (255 = ink) cropped to the ink box."""
    font = ImageFont.truetype(font_path, size)
    l, t, r, b = font.getbbox(text)
    img = Image.new("L", (r - l + 20, b - t + 20), 0)
    ImageDraw.Draw(img).text((10 - l, 10 - t), text, font=font, fill=255)
    return img.crop(img.getbbox())


def quantise(img):
    """Map ink coverage (0..255) to 4 grey levels and palettise."""
    pal_img = Image.new("P", img.size)
    pal = []
    for g in GREYS:
        pal += [g, g, g]
    pal_img.putpalette(pal + [0] * (768 - len(pal)))
    px = img.load()
    out = pal_img.load()
    for y in range(img.size[1]):
        for x in range(img.size[0]):
            out[x, y] = min(3, (px[x, y] * 3 + 127) // 255)
    return pal_img


def digit_set(prefix, font_file, box_w, box_h):
    path = os.path.join(FONTS, font_file)
    size = box_h * SS * 2
    inks = {d: render_ink(str(d), path, size) for d in range(10)}
    # Common vertical scale from the tallest digit, common horizontal
    # squash from the widest digit: keeps every digit the same height
    # and the stroke weight consistent across the set.
    max_h = max(i.size[1] for i in inks.values())
    max_w = max(i.size[0] for i in inks.values())
    sy = box_h * SS / max_h
    sx = min(sy, (box_w - 2) * SS / max_w)
    for d, ink in inks.items():
        w = max(1, round(ink.size[0] * sx))
        h = max(1, round(ink.size[1] * sy))
        glyph = ink.resize((w, h), Image.LANCZOS)
        canvas = Image.new("L", (box_w * SS, box_h * SS), 0)
        canvas.paste(glyph, ((box_w * SS - w) // 2, box_h * SS - h))
        small = canvas.resize((box_w, box_h), Image.BOX)
        quantise(small).save(os.path.join(OUT, f"{prefix}_{d}.png"))
    print(f"{prefix}: scale x={sx/SS:.3f} y={sy/SS:.3f}")


def label_set(font_file, box_w, box_h):
    path = os.path.join(FONTS, font_file)
    for text in ("AM", "PM"):
        ink = render_ink(text, path, box_h * SS * 2)
        sy = box_h * SS / ink.size[1]
        sx = min(box_w * SS / ink.size[0], sy * 1.6)
        w, h = round(ink.size[0] * sx), round(ink.size[1] * sy)
        glyph = ink.resize((w, h), Image.LANCZOS)
        canvas = Image.new("L", (box_w * SS, box_h * SS), 0)
        # right-aligned under the minutes, bottom-aligned
        canvas.paste(glyph, (box_w * SS - w, box_h * SS - h))
        small = canvas.resize((box_w, box_h), Image.BOX)
        quantise(small).save(os.path.join(OUT, f"label_{text.lower()}.png"))


def save_mask(draw_fn, w, h, name):
    """Render a shape at SS x resolution, box-filter down: exact anti-aliasing."""
    big = Image.new("L", (w * SS, h * SS), 0)
    draw_fn(ImageDraw.Draw(big))
    quantise(big.resize((w, h), Image.BOX)).save(os.path.join(OUT, name))


def shapes():
    # Capsule: semicircular ends of radius h/2, joined by straight edges.
    save_mask(lambda d: d.rounded_rectangle((0, 0, PILL_W * SS - 1, PILL_H * SS - 1),
                                            radius=PILL_H * SS // 2, fill=255),
              PILL_W, PILL_H, "pill.png")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    digit_set("hour", "Antonio-300.ttf", HOUR_W, HOUR_H)
    digit_set("min", "Antonio-300.ttf", MIN_W, MIN_H)
    label_set("Antonio-400.ttf", AMPM_W, AMPM_H)
    shapes()
