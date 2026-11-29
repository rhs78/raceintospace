#!/usr/bin/env python3
"""Create the placeholder images data/images/placeholder/<kind>[_<category>].png.

A placeholder is shown when a hardware catalog entry names an image file that
does not exist (see doc/fork/grafik-anbindung.md).  Each kind has the size and
transparency index of the real images; the grey frame carries a symbol of the
hardware category (probe, rocket, manned, misc).  The palettes are compatible
with the real images: kinds that export only a part of the palette get grey
entries inside that range, kinds that export the whole palette reuse the
palette of a real image and use its greyest entries.

Usage:  python3 tools/media/platzhalter_erzeugen.py
"""
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
IMG = os.path.join(ROOT, "data", "images")
OUT = os.path.join(IMG, "placeholder")

CATEGORIES = ("probe", "rocket", "manned", "misc")

# kind: (reference image, size, transparent index or None,
#        first palette index overridden with greys or None for "whole palette")
KINDS = {
    "rd": ("rd/rdfull.but.0.png", (104, 77), None, 32),
    "liftoff": ("liftoff.abz.USP0.png", (100, 80), 224, 32),
    "aprog": ("aprog/aprog.0.1.png", (80, 50), 0, None),
    "patch": ("patches/patches.but.0.png", (30, 31), 32, 32),
    "mhist": ("mhist/mhist.but.7.png", (9, 7), 64, 64),
    "intel": ("intel/intel.but.1.png", (157, 100), 0, None),
    # the VAB sprites differ in size per category
    "vab": ("vab.img.0.png", (24, 60), 0, None),
}

VAB_SIZES = {"probe": (18, 24), "rocket": (24, 70), "manned": (24, 30),
             "misc": (18, 18)}


def greyest(palette, count=3):
    """Indices of a dark, a mid and a light grey of a palette (not index 0)."""
    cands = []
    for i in range(1, 256):
        r, g, b = palette[i * 3:i * 3 + 3]
        spread = max(r, g, b) - min(r, g, b)
        cands.append((spread, i, (r + g + b) // 3))
    cands.sort()
    best = [c for c in cands if c[0] <= cands[0][0] + 8]

    def pick(target):
        return min(best, key=lambda c: abs(c[2] - target))[1]

    return pick(60), pick(130), pick(200)


def symbol(draw, cat, w, h, ink):
    """Draw a simple category symbol into the area (0,0)-(w-1,h-1)."""
    cx, cy = w // 2, h // 2
    s = max(2, min(w, h) // 3)

    if cat == "probe":        # satellite: body with two panels
        draw.rectangle([cx - s // 2, cy - s // 2, cx + s // 2, cy + s // 2],
                       fill=ink)
        draw.rectangle([cx - s - s // 2, cy - 1, cx - s // 2 - 1, cy + 1],
                       fill=ink)
        draw.rectangle([cx + s // 2 + 1, cy - 1, cx + s + s // 2, cy + 1],
                       fill=ink)
    elif cat == "rocket":     # rocket: body, nose, fins
        bw = max(2, s // 2)
        draw.rectangle([cx - bw, cy - s, cx + bw, cy + s], fill=ink)
        draw.polygon([(cx - bw, cy - s), (cx + bw, cy - s), (cx, cy - s - bw * 2)],
                     fill=ink)
        draw.polygon([(cx - bw, cy + s), (cx - bw * 2, cy + s + bw),
                      (cx - bw, cy + s - bw)], fill=ink)
        draw.polygon([(cx + bw, cy + s), (cx + bw * 2, cy + s + bw),
                      (cx + bw, cy + s - bw)], fill=ink)
    elif cat == "manned":     # capsule: trapezoid
        draw.polygon([(cx - s // 2, cy - s), (cx + s // 2, cy - s),
                      (cx + s, cy + s), (cx - s, cy + s)], fill=ink)
    else:                     # misc: small module with a ring
        draw.rectangle([cx - s, cy - s // 2, cx + s, cy + s // 2], fill=ink)
        draw.rectangle([cx - 1, cy - s, cx + 1, cy + s], fill=ink)


def make(kind, cat):
    ref, size, trans, first = KINDS[kind]
    if kind == "vab":
        size = VAB_SIZES[cat]
    base = Image.open(os.path.join(IMG, ref))
    palette = list(base.getpalette())
    palette += [0] * (768 - len(palette))

    if first is not None:
        # entries first+1 .. first+3 become greys (first is the background /
        # transparent index of the kind)
        for k, v in enumerate((56, 130, 210)):
            i = first + 1 + k
            palette[i * 3:i * 3 + 3] = [v, v, v]
        dark, mid, light = first + 1, first + 2, first + 3
        bg = trans if trans is not None else first
        if trans is None:
            palette[first * 3:first * 3 + 3] = [92, 92, 92]
    else:
        dark, mid, light = greyest(palette)
        bg = trans if trans is not None else mid

    w, h = size
    im = Image.new("P", size, bg)
    im.putpalette(palette)
    d = ImageDraw.Draw(im)
    if w >= 6 and h >= 6:
        if trans is None:
            d.rectangle([0, 0, w - 1, h - 1], fill=mid)
        d.rectangle([0, 0, w - 1, h - 1], outline=dark)
        sym = Image.new("P", size, 0)
        sd = ImageDraw.Draw(sym)
        symbol(sd, cat, w, h, 1)
        for y in range(h):
            for x in range(w):
                if sym.getpixel((x, y)):
                    im.putpixel((x, y), light)
    else:
        # tiny images (mhist): a filled grey block
        d.rectangle([0, 0, w - 1, h - 1], fill=mid)
    if trans is not None:
        im.info["transparency"] = trans
        return im, trans
    return im, None


def main():
    os.makedirs(OUT, exist_ok=True)
    for kind in KINDS:
        for cat in CATEGORIES + (None,):
            if cat is None and kind == "vab":
                cat_draw, name = "rocket", "vab.png"
            elif cat is None:
                cat_draw, name = "misc", kind + ".png"
            else:
                cat_draw, name = cat, "%s_%s.png" % (kind, cat)
            im, trans = make(kind, cat_draw)
            path = os.path.join(OUT, name)
            if trans is not None:
                im.save(path, transparency=trans, optimize=True)
            else:
                im.save(path, optimize=True)
            print("wrote", os.path.relpath(path, ROOT), im.size)


if __name__ == "__main__":
    sys.exit(main())
