# Grafik- und Videoanbindung neuer Hardware – Spezifikation

Stand: 23.11.2026 · Status: freigegeben · Umsetzung direkt nach Schritt 4d
(vorgezogener Teil von 4f „Ersatzgrafiken“)

## Ziel

Jede Hardware – auch neue, die im Originalspiel nicht existiert – bekommt ihre Grafiken und
Videos über **Dateinamen im Hardware-Katalog**. Fehlt eine Datei, erscheint ein neutrales
**Platzhalterbild** bzw. ein **Ersatzclip**. Eigene Dateien legt der Besitzer im Custom-Ordner ab
(`doc/fork/eigene-grafiken.md`), ohne Codeänderung.

## Bildarten

| Feld in `images` | Größe | Transparenz | Verwendung | heute |
|---|---|---|---|---|
| `rd` | 104×77 | nein | Forschung, Kauf | Dateiname ✔ |
| `liftoff` | 100×80 | ja | Startrampe, Missionsanzeige | Dateiname ✔ |
| `vab` | wie Sprite-Tabelle (`vtable.json`) | ja | Montagehalle | Index → Dateiname |
| `aprog` | 80×50 | ja | Astronautenkomplex | Index → Dateiname |
| `patch` | ca. 25×25 | ja | Missionsbericht, Museum | Index → Dateiname |
| `mhist` | klein | ja | Hardware-Historie | Index → Dateiname |
| `intel` | 157×100 | ja | Geheimdienst | Sprite-Koordinaten → Dateiname |

- Klassische Einträge verweisen auf die vorhandenen Dateien bzw. ausgeschnittene Einzelbilder –
  das Aussehen bleibt identisch.
- Fehlende Datei: Platzhalter je Bildart (`images/placeholder/<art>.png`, neutral, mit Kategorie-Symbol).

## Videos

- Videoschlüssel heute: Kategoriebuchstabe + eine Ziffer (`R0`, `C2` …), höchstens 10 je Kategorie,
  Teil von `Mev.Name` (10 Zeichen) und der Schlüssel in `seq.json`/`fseq.json`/`fails.json`.
- Neu: Katalogfeld `anim_id` darf eine **neue Kennung** sein; zusätzliches Feld `anim_fallback`
  (vorhandene Kennung, deren Clips verwendet werden, solange es keine eigenen gibt).
- Eigene Clips: neue Einträge in `seq.json`/`fseq.json` mit der neuen Kennung, Videodateien im Custom-Ordner.
- Die Längenbegrenzung von `Mev.Name` wird geprüft und bei Bedarf erweitert.

## Bedarfsliste für den Besitzer

Werkzeug `tools/media/grafik_bedarf.py` erzeugt `doc/fork/grafik-bedarf.xlsx`:
je Katalogeintrag und Bildart eine Zeile mit Zieldateiname, Größe, Transparenz,
Status (Original / Platzhalter / eigene Datei vorhanden) und einem Prompt-Vorschlag
nach dem Stilblock aus `eigene-grafiken.md`.

## Abnahme

- Klassisches Szenario sieht identisch aus (Bildnamen-Tests aus 4a angepasst, gleiche Pixel).
- Testszenario mit Zusatzrakete: alle Bildarten zeigen Platzhalter; eine Datei im Custom-Ordner ersetzt den Platzhalter.
- Autoplay-Matrix sauber.

## Umsetzungsstand (Schritt 4f)

**Dateinamen je Bildart.** Jede Bildart eines Katalogeintrags steht als Dateiname im Block `images`
von `data/gamedata/hardware.json` und wird über die virtuelle Dateisystem-Suche geladen
(Custom-Ordner vor Datenordner, siehe `eigene-grafiken.md`). Klassische Einträge zeigen auf die
vorhandenen Dateien; die Montagehallen-Sprites sind als Einzelbilder aus den Sprite-Tabellen
`vab.img.0/1.png` ausgeschnitten (`data/images/hw/classic/vab/`, Skript `tools/media/klassische_bilder.py`,
Pixel identisch, durch einen Test geprüft).

| Feld | Bedeutung | klassisches Beispiel (Apollo) |
|---|---|---|
| `rd`, `liftoff` | wie bisher | `images/rd/rdfull.but.18.png` |
| `vab`, `vab_boosters` | Montagehalle (nur Raketen haben `vab_boosters`) | `images/hw/classic/vab/US_15.png` |
| `aprog` | Astronautenkomplex | `images/aprog/aprog.0.3.png` |
| `patch` | Abzeichen-Vorlage, `{n}` = laufende Nummer 0–4, `{n+K}` = n plus K | `images/patches/patches.but.{n+20}.png` |
| `mhist` | Missionschronik-Symbol | `images/mhist/mhist.but.9.png` |
| `intel` | Geheimdienst-Bild | `images/intel/intel.but.17.png` |

Die alten Positionsfelder (`vab_sprite`, `vab_sprite_boosters`, `patch_base`, jetzt `mhist_slot`) bleiben
für die klassischen Programme erhalten (Lage im Sprite-Bogen, Abzeichenreihen, Chronik-Platz).

**Namensschema für neue Hardware** (Beispiel neue US-Rakete `US.ARES`, alle Dateien im Custom-Ordner):

```
images/hw/ares/rd.png          104x77, ohne Transparenz     (Feld rd)
images/hw/ares/liftoff.png     100x80, Index 224 transparent (Feld liftoff)
images/hw/ares/vab.png         freie Größe, Index 0 transparent (Feld vab)
images/hw/ares/vab_boosters.png                              (Feld vab_boosters, optional)
images/hw/ares/mhist.png       9x7                           (Feld mhist)
images/hw/ares/intel.png       157x100, Index 0 transparent  (Feld intel)
```

Die Namen stehen frei im Katalog; Konvention für Testeinträge ist
`images/hw/test/<Katalog-ID>.<Bildart>.png` (z. B. `images/hw/test/US.TEST_ROCKET.rd.png`).
Kapseln haben zusätzlich `aprog` (80x50) und `patch` mit Vorlage, z. B.
`images/hw/ares/patch.{n}.png` (fünf Dateien 30x31, `patch.0.png` … `patch.4.png`).
Ein VAB-Bild von neuer Hardware wird beim Laden der Montagehalle unter den Sprite-Bogen gehängt
(Kennung ab 28); bei klassischer Hardware ersetzt eine gleich große eigene Datei den Ausschnitt.

**Platzhalter.** Fehlt die Datei (weder Custom- noch Datenordner), erscheint
`images/placeholder/<Bildart>_<Kategorie>.png` (Kategorie `probe`, `rocket`, `manned`, `misc`),
ersatzweise `images/placeholder/<Bildart>.png`: neutral graues Bild mit Rahmen und Kategorie-Symbol,
Palette passend zur Bildart. Erzeugt mit `tools/media/platzhalter_erzeugen.py`. Im Log steht
einmal je Datei „image … missing, using placeholder …“. Klassische Programme ohne Originalbilder
(Kicker C, Fotoaufklärung) zeigen ebenfalls Platzhalter.

**HD-Konvention `@4x`.** Zu `name.png` darf `name@4x.png` im selben Ordner liegen (vierfache
Auflösung, später für die Echtfarben-Ebene). Das Spiel merkt sich die Datei (`ImageLookup::hdFile`)
und protokolliert sie, zeichnet aber noch immer das 1x-Bild. Fehlt das 1x-Bild, bleibt es beim
Platzhalter.

**Videos.** `anim_id` darf eine neue Kennung sein (Kategoriebuchstabe + Ziffer, z. B. `R9`; die
10 Zeichen von `Mev.Name` genügen, die Kennung bleibt zwei Zeichen lang). Das Katalogfeld `anim_fallback`
nennt die vorhandene Kennung (z. B. `R0`), deren Clips gelten, solange `seq.json`/`fseq.json` keinen
Schlüssel mit der neuen Kennung enthalten (Schlüsselformat `<3 Ziffern><Schrittbuchstabe><U|S><Kennung>…`).
Die Entscheidung fällt beim Anlegen des Programms (`Equipment::ID`, neues Spiel). Die Testprogramme
von `test_extra` nutzen `R9`/`P9`/`C9` mit Fallback `R0`/`P0`/`C0`.

**Bedarfsliste.** `python3 tools/media/grafik_bedarf.py` schreibt `doc/fork/grafik-bedarf-auto.xlsx`
(je Eintrag und Bildart Zieldatei, Größe, Transparenz, Status). Die Handliste `grafik-bedarf.xlsx`
bleibt unberührt.
