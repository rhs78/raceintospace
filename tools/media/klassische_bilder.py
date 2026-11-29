#!/usr/bin/env python3
"""Bind the classic hardware catalog entries to image files (stage 4f).

1. Cuts the VAB sprites used by the classic entries out of the sprite sheets
   data/images/vab.img.<0|1>.png (rectangles from data/gamedata/vtable.json)
   into single files data/images/hw/classic/vab/<US|SV>_<nn>.png.  The pixels
   (palette indices) are identical to the sheet.
2. Writes the new image fields into the "images" blocks of
   data/gamedata/hardware.json: vab, vab_boosters, patch, mhist, intel.
   The old fields (vab_sprite, patch_base, mhist as number) stay: they keep the
   classic sprite positions, the file names are what the game loads.

Entries flagged test_only get file names that do not exist (so that the game
shows the placeholders); the test scenario "test_extra" uses them.

Run from the repository root:  python3 tools/media/klassische_bilder.py
The script is idempotent.
"""
import json
import os
import re
import sys

from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DATA = os.path.join(ROOT, "data")
HW = os.path.join(DATA, "gamedata", "hardware.json")
VTABLE = os.path.join(DATA, "gamedata", "vtable.json")
CLASSIC_VAB = "images/hw/classic/vab"


def side_tag(side):
    return "US" if side == "US" else "SV"


def cut_sprite(player, idx, rect, path):
    sheet = Image.open(os.path.join(DATA, "images", "vab.img.%d.png" % player))
    x1, y1, x2, y2 = rect
    crop = sheet.crop((x1, y1, x2 + 1, y2 + 1))
    crop.putpalette(sheet.getpalette())
    os.makedirs(os.path.dirname(path), exist_ok=True)
    crop.save(path)


def images_for(entry, rects):
    """Return the new image fields of an entry as an ordered list of pairs."""
    img = entry["images"]
    player = 0 if entry["side"] == "US" else 1
    tag = side_tag(entry["side"])
    out = []
    test_only = entry.get("test_only", False)
    ident = entry["id"].split(".", 1)[1]

    def vab_name(sprite):
        return "%s/%s_%02d.png" % (CLASSIC_VAB, tag, sprite)

    if test_only:
        base = "images/hw/test/%s" % entry["id"]
        out.append(("vab", "%s.vab.png" % base))
        if entry["category"] == "rocket":
            out.append(("vab_boosters", "%s.vab_boosters.png" % base))
        if entry["category"] == "manned":
            out.append(("aprog", "%s.aprog.png" % base))
            out.append(("patch", "%s.patch.{n}.png" % base))
        out.append(("mhist", "%s.mhist.png" % base))
        out.append(("intel", "%s.intel.png" % base))
        return out

    if img.get("vab_sprite") is not None:
        s = img["vab_sprite"]
        out.append(("vab", vab_name(s)))
        cut_sprite(player, s, rects[player * 28 + s],
                   os.path.join(DATA, vab_name(s)))
    if img.get("vab_sprite_boosters") is not None:
        s = img["vab_sprite_boosters"]
        out.append(("vab_boosters", vab_name(s)))
        cut_sprite(player, s, rects[player * 28 + s],
                   os.path.join(DATA, vab_name(s)))
    if img.get("patch_base") is not None:
        out.append(("patch", "images/patches/patches.but.{n+%d}.png"
                    % img["patch_base"]))
    slot = img.get("mhist_slot")
    if slot is None and isinstance(img.get("mhist"), int):
        slot = img["mhist"]
    if slot is not None:
        out.append(("mhist", "images/mhist/mhist.but.%d.png" % slot))
    elif entry["role"] in ("orbital_probe", "interplanetary_probe",
                           "lunar_probe"):
        slot = {"orbital_probe": 5, "interplanetary_probe": 6,
                "lunar_probe": 7}[entry["role"]]
        out.append(("mhist", "images/mhist/mhist.but.%d.png"
                    % (7 + 8 * player + slot)))
    legacy = entry.get("legacy")
    if legacy and legacy["idx"] < 7:
        n = legacy["cat"] * 7 + legacy["idx"] + 28 * player + 1
        out.append(("intel", "images/intel/intel.but.%d.png" % n))
    return out


def main():
    with open(VTABLE) as f:
        vt = json.load(f)["value0"]
    rects = [(r["x1"], r["y1"], r["x2"], r["y2"]) for r in vt]
    with open(HW) as f:
        text = f.read()
    entries = json.loads(text)["hardware"]

    blocks = list(re.finditer(r'"images": \{(.*?)\n      \}', text, re.S))
    if len(blocks) != len(entries):
        sys.exit("block count %d != entries %d" % (len(blocks), len(entries)))

    pieces = []
    last = 0
    for entry, m in zip(entries, blocks):
        pieces.append(text[last:m.start()])
        body = m.group(1)
        # drop earlier results of this script (idempotent)
        lines = [l for l in body.split("\n")
                 if not re.match(r'\s*"(vab|vab_boosters|patch|intel)":', l)
                 and not re.match(r'\s*"mhist":\s*"', l)]
        # the numeric slot of the mission history image is "mhist_slot";
        # "mhist" is the file name
        lines = [re.sub(r'"mhist":(\s*\d)', r'"mhist_slot":\1', l)
                 for l in lines]
        # last line before the closing brace must not carry a comma
        lines = [l.rstrip(",") if i == len(lines) - 1 else l
                 for i, l in enumerate(lines)]
        if entry.get("test_only"):
            # test entries own no old-style positions, only (missing) files
            lines = [l for l in lines
                     if re.match(r'\s*"(rd|liftoff)":', l)]
            tag = side_tag(entry["side"])
            base = "images/hw/test/" + entry["id"]
            lines = ['', '        "rd": "%s.rd.png",' % base,
                     '        "liftoff": "%s.liftoff.png"' % base]
        for key, val in images_for(entry, rects):
            lines[-1] = lines[-1].rstrip(",") + ","
            lines.append('        "%s": "%s"' % (key, val))
        pieces.append('"images": {' + "\n".join(lines) + "\n      }")
        last = m.end()
    pieces.append(text[last:])
    new = "".join(pieces)
    json.loads(new)  # must stay valid
    with open(HW, "w") as f:
        f.write(new)
    print("updated", os.path.relpath(HW, ROOT))


if __name__ == "__main__":
    main()
