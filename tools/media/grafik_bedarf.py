#!/usr/bin/env python3
"""Erzeugt doc/fork/grafik-bedarf-auto.xlsx aus dem Hardware-Katalog.

Je Katalogeintrag und Bildart eine Zeile: Zieldateiname, Groesse,
Transparenz und Status (Original / Platzhalter / eigene Datei vorhanden).
Die handgepflegte Liste doc/fork/grafik-bedarf.xlsx wird nicht angefasst.

Aufruf:  python3 tools/media/grafik_bedarf.py [--daten data] [--custom ORDNER]
                                              [--mit-tests] [--ausgabe DATEI]

Ein Bild zaehlt als "eigene Datei vorhanden", wenn es im Custom-Ordner liegt
($BARIS_CUSTOM, --custom oder data/custom), als "Original", wenn es nur im
Datenordner liegt, sonst als "Platzhalter".
"""
import argparse
import json
import os
import sys

try:
    from openpyxl import Workbook
    from openpyxl.styles import Alignment, Font, PatternFill
    from openpyxl.utils import get_column_letter
    from PIL import Image
except ImportError:
    sys.exit("Fehlende Pakete. Bitte installieren: pip install pillow openpyxl")

HIER = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HIER, "..", ".."))

# Bildarten: Feld im Katalog -> (Beschriftung, Standardgroesse, Transparenz)
ARTEN = [
    ("rd", "Forschung/Kauf (rd)", (104, 77), "nein"),
    ("liftoff", "Startrampe (liftoff)", (100, 80), "ja"),
    ("vab", "Montagehalle (vab)", None, "ja"),
    ("vab_boosters", "Montagehalle mit Boostern (vab_boosters)", None, "ja"),
    ("aprog", "Astronautenkomplex (aprog)", (80, 50), "ja"),
    ("patch", "Missionsabzeichen (patch, 5 Stueck: {n} = 0..4)", (30, 31), "ja"),
    ("mhist", "Missionschronik (mhist)", (9, 7), "ja"),
    ("intel", "Geheimdienst (intel)", (157, 100), "ja"),
]
VAB_GROESSE = {"probe": (18, 24), "rocket": (24, 70), "manned": (24, 30),
               "misc": (18, 18)}
STATUS_FARBE = {"Original": "E2EFDA", "Platzhalter": "FCE4D6",
                "eigene Datei vorhanden": "DDEBF7"}


def custom_ordner(args):
    ordner = []
    if args.custom:
        ordner.append(args.custom)
    if os.environ.get("BARIS_CUSTOM"):
        ordner.append(os.environ["BARIS_CUSTOM"])
    ordner.append(os.path.join(args.daten, "custom"))
    return [o for o in ordner if os.path.isdir(o)]


def zielname(bild, art, n=0):
    name = bild.get(art, "")
    if not name:
        return ""
    # Vorlagen: {n} und {n+K}
    import re
    return re.sub(r"\{n(?:\+(\d+))?\}",
                  lambda m: str(n + int(m.group(1) or 0)), name)


def pruefe(daten, customs, name):
    """Status und (falls vorhanden) die Groesse der Datei."""
    if not name:
        return "Platzhalter", None
    for ordner in customs:
        pfad = os.path.join(ordner, name)
        if os.path.isfile(pfad):
            return "eigene Datei vorhanden", Image.open(pfad).size
    pfad = os.path.join(daten, name)
    if os.path.isfile(pfad):
        return "Original", Image.open(pfad).size
    return "Platzhalter", None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--daten", default=os.path.join(REPO, "data"))
    ap.add_argument("--custom", help="zusaetzlicher Custom-Ordner")
    ap.add_argument("--mit-tests", action="store_true",
                    help="auch Eintraege mit test_only aufnehmen")
    ap.add_argument("--ausgabe",
                    default=os.path.join(REPO, "doc", "fork",
                                         "grafik-bedarf-auto.xlsx"))
    args = ap.parse_args()

    with open(os.path.join(args.daten, "gamedata", "hardware.json"),
              encoding="utf-8") as f:
        katalog = json.load(f)["hardware"]
    customs = custom_ordner(args)

    wb = Workbook()
    ws = wb.active
    ws.title = "Bedarf"
    kopf = ["Seite", "Katalog-ID", "Name", "Kategorie", "Bildart",
            "Zieldateiname", "Groesse (BxH)", "Transparenz", "Status"]
    ws.append(kopf)
    for c in ws[1]:
        c.font = Font(bold=True, color="FFFFFF")
        c.fill = PatternFill("solid", fgColor="305496")

    zaehler = {"Original": 0, "Platzhalter": 0, "eigene Datei vorhanden": 0}
    for e in katalog:
        if e.get("test_only") and not args.mit_tests:
            continue
        bild = e.get("images", {})
        for art, titel, groesse, transp in ARTEN:
            if art in ("vab_boosters",) and not bild.get(art):
                continue
            if art in ("aprog", "patch") and e["category"] != "manned":
                continue
            if art == "patch" and e.get("role") not in ("capsule",
                                                        "minishuttle",
                                                        "spaceplane"):
                continue
            name = zielname(bild, art, 0)
            status, ist = pruefe(args.daten, customs, name)
            if art == "patch" and name:
                # alle fuenf Abzeichen pruefen
                st = [pruefe(args.daten, customs, zielname(bild, art, k))[0]
                      for k in range(5)]
                status = ("eigene Datei vorhanden" if "eigene Datei vorhanden"
                          in st else "Original" if "Original" in st
                          else "Platzhalter")
                name = name.replace("0.png", "{n}.png") if "{n" not in \
                    bild.get(art, "") else bild.get(art)
            if art.startswith("vab"):
                groesse = ist or VAB_GROESSE.get(e["category"], (24, 60))
            else:
                groesse = ist or groesse
            if not name:
                name = "(kein Dateiname im Katalog)"
            ws.append([e["side"], e["id"], e.get("name", ""), e["category"],
                       titel, name, "%dx%d" % tuple(groesse), transp, status])
            zaehler[status] += 1
            ws.cell(ws.max_row, 9).fill = PatternFill(
                "solid", fgColor=STATUS_FARBE[status])

    for i, breite in enumerate([7, 18, 16, 10, 40, 58, 12, 12, 24], 1):
        ws.column_dimensions[get_column_letter(i)].width = breite
    ws.freeze_panes = "A2"
    ws.auto_filter.ref = ws.dimensions
    for row in ws.iter_rows(min_row=2):
        for c in row:
            c.alignment = Alignment(vertical="top")

    zs = wb.create_sheet("Zusammenfassung")
    zs.append(["Status", "Anzahl"])
    for k, v in zaehler.items():
        zs.append([k, v])
    zs.append([])
    zs.append(["Quelle", "data/gamedata/hardware.json (automatisch erzeugt, "
               "nicht von Hand aendern)"])
    zs.append(["Handliste", "doc/fork/grafik-bedarf.xlsx"])
    zs.column_dimensions["A"].width = 26
    zs.column_dimensions["B"].width = 60

    os.makedirs(os.path.dirname(args.ausgabe), exist_ok=True)
    wb.save(args.ausgabe)
    print("geschrieben:", os.path.relpath(args.ausgabe, REPO),
          "- Zeilen:", ws.max_row - 1, zaehler)


if __name__ == "__main__":
    main()
