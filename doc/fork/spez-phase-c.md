# Spezifikation Phase C: SDL2, Echtfarben-Ebene, HD-Grafik, Kontrollzentren, Videopipeline

Stand: 01.12.2026 · Entwurf zur Freigabe · Grundlage: `fahrplan.md`, `architektur.md` Abschnitt 5 (Etappen 6–8), `grafik-anbindung.md`
Aufwand: S = bis 1 Tag, M = einige Tage, L = eine Woche und mehr. ⚠ = unsicher, vor Umsetzung prüfen.

## 1. Ziel und Abgrenzung

**Ziel.** Das Spiel läuft auf SDL2 (ohne `sdl12-compat`, ohne `SDLMain.m`), rendert intern in eine 1280x800-Echtfarbenfläche (Faktor 4 gegen die logischen 320x200) und zeigt Bilder, die als `<name>@4x.png` vorliegen, in voller Auflösung. Alte 1x-Bilder bleiben nutzbar (4x Pixelvervielfachung) und dürfen auf demselben Bildschirm mit HD-Bildern gemischt werden. Kontrollzentren sind epochenabhängig, Videos haben freie Größe und Bildrate.

**Entscheidungen des Besitzers (29.11.2026):** Stufe C (Echtfarben, 4x); kein Glättungsfilter (Stufe B entfällt); SDL2-Port zusammen mit der Echtfarben-Ebene; Testpunkte auf dem Mac.

**Nicht Teil von Phase C.**
- Keine Änderung der Spiellogik, der logischen 320x200-Koordinaten, der Speicherstände oder der ca. 2 200 Aufrufstellen für Text/Rechtecke (Abschnitt 2).
- Kein SDL3 (nur so geschnitten, dass ein späterer Wechsel auf eine Datei, `display/`, beschränkt bleibt).
- Kein Neuschreiben der UI in Auflösung > 320x200 (Layout bleibt logisch 320x200).
- Keine Erzeugung der HD-Bilder selbst (Besitzer/Gemini); Phase C liefert Laden, Anzeige und Konverter.

## 2. Ist-Analyse (Code-Stand dieses Repositorys)

### 2.1 Anzeigepfad heute

| Baustein | Datei | Befund |
|---|---|---|
| Logischer Bildschirm | `display/graphics.cpp`, `legacy_surface.*` | `LegacySurface(320,200)`: 8-Bit-`SDL_Surface` mit einer globalen 256er-Palette (`SDLPaletteWrapper` → `SDL_SetPalette`/`SDL_LOGPAL`). Alle Zeichenoperationen sind indexbasiert (`fillRect`, `setPixel`, `line`, `copyFrom/To`, `maskCopy`, `filter`, `scaleTo`, Farbschlüssel). |
| Skalierung | `sdlhelper.cpp:513–679` (`SDL_Scale2x/4x`, ca. 165 Zeilen), `Graphics::SCALE` (2 oder 4 je Option `want_4xscale`) | 8-Bit → 8-Bit-Surface 1280x800 (bzw. 640x400), Pixelvervielfachung auf der CPU. |
| Präsentation | `sdlhelper.cpp:726 av_sync()` | Skalieren → `transform_palette()` (Überblendfaktor je Palettenindex) → `SDL_SetColors` auf der skalierten Fläche → `SDL_BlitSurface` auf `SDL_SetVideoMode(1280x800, 24 bit)` → `SDL_DisplayYUVOverlay` für Video und Nachrichten → `SDL_UpdateRect`. Im Autoplay kehrt `av_sync` sofort zurück (keine Bildausgabe). |
| Überblenden | `pace.cpp:170 FadeIn/FadeOut` → `sdlhelper.cpp:804 av_set_fading` | Schleife über `av_sync()` + `SDL_Delay(10)`; wirkt auf Indexbereich `[from,to)`, Rest bleibt oder wird schwarz (`preserve`). Faktor je Index = `step/steps`. |
| Videoflächen | `Graphics::_video` (160x100), `_news` (312x106) | `SDL_CreateYUVOverlay(YV12)` mit fester Größe; Position/Größe in `videoRect()`/`newsRect()` (logische Pixel, mit `SCALE` multipliziert). |
| Fenster | `Graphics::create` | `SDL_SetVideoMode`, `SDL_WM_SetCaption`, Icon `SDL_WM_SetIcon` (nur wenn `SET_SDL_ICON`, auf macOS aus). |

### 2.2 Abhängigkeit des Spielcodes von Palette und Index (grep, `src/game/*.cpp`, Treffer / Dateien)

| Muster | Treffer | Dateien | Bedeutung für Phase C |
|---|---|---|---|
| `legacyScreen()` | 203 | 27 | direkter Zugriff auf die Indexfläche (Spitzen: `draw.cpp` 28, `mis_c.cpp` 20, `future.cpp` 19, `budget.cpp` 18, `mis_m.cpp` 13, `hardef.cpp` 12, `admin.cpp` 11) |
| `graphics.screen()` (Basisklasse) | 144 | 36 | `draw(Surface…)`, `clear()` |
| `setForegroundColor` | 853 | 34 | Farbe = Palettenindex (`char`) |
| `fill_rectangle` | 527 | 30 | Index |
| `ShBox/InBox/OutBox/IOBox/RectFill` | 1001 | 34 | Kästen aus Index-Rechtecken |
| `draw_string`/`draw_number`/`draw_heading` usw. | 1164 | 38 | Schrift siehe 2.3 |
| `FadeIn(`/`FadeOut(` | 73 / 86 | 31 / 33 | davon 149 Aufrufe mit `wh==2` (alle Farben), Rest Teilbereiche; nur 4 Stellen in 3 Dateien rufen `av_set_fading` direkt |
| `exportPalette()` | 36 | 20 | Bildpalette → Bildschirmpalette |
| `AutoPal` / `.pal[` (768-Byte-Zugriff) | 12 / 30 | 9 / 9 | direkte Palettenmanipulation (`mis_c`, `replay`, `port`, `place`, `intel`, `vab`, `bzanim`, `spot`, `future`) |
| `palette().copy_from` | 12 | 9 | Palettenübernahme bei Zwischenpuffern |
| `pixels()` (Rohzugriff) | 19 | 8 | `mis_c.cpp` 18, `hardef.cpp` 12, `port.cpp` 7, `replay.cpp` 6, `intel.cpp` 6 |
| `setPixel`/`getPixel` | 58 | 11 | davon Textstriche (`gr.cpp:grLineTo`) |
| `copyFrom`/`copyTo` | 72 | 18 | Bildschirmteile sichern/wiederherstellen (Pop-ups); `saveScreen` 14 Stellen in 2 Dateien |
| `LegacySurface`-Zwischenpuffer | 34 | 17 | eigene 8-Bit-Puffer mit eigener Palette |
| `maskCopy`/`filter`/`setTransparentColor` | 9 | 4 | Index-Vergleiche |
| `readImage(` / `.draw(` | 54 / 81 | – | Bildladen (`Filesystem::readImage`, `filesystem.cpp:232`, Zeilenlimit 1 MB) und Zeichnen |
| Maus (`av_mouse*`, `grGetMouse*`) | 467 | 37 | Koordinaten durch `graphics.SCALE` geteilt (`gr.cpp` 5 Stellen) |
| Tastatur (`keybuf`, `bioskey`, `av_block/step`) | 237 / 41 | 37 / 14 | Puffer in `sdlhelper.cpp` |

**Palettentricks im Detail (alle müssen in der Echtfarbenebene weiter funktionieren):**
1. **Palettenzyklus:** genau eine Stelle, `port.cpp:597 DoCycle()` (drei Bereiche mit `std::rotate` in der Raumhafen-Palette, Animation der Lichter/Wasser).
2. **Videoschirme der Kontrollzentrale:** `mis_c.cpp:604 DoPack()` und `replay.cpp:156` schreiben 16 Farben je Schirm in Palettenplätze `64 + kk*16` und 4-Bit-Daten (68x46, `BABYPICX.CDR`, 1612 Byte je Bild) mit Indexaufschlag.
3. **Port-Umriss:** `port.cpp:698–717` setzt Einzelpixel auf Index 11 (Gelb) und stellt sie wieder her.
4. **Textfarbe:** Index in `graphics.setForegroundColor`; `GuyDisp` u. a. verwenden Indizes 1, 6, 9, 12, 13 als Bedeutungsfarben.
5. **Palettenprüfung:** `LegacySurface::checkPaletteCompatibility` bricht per `assert` ab, wenn zwei Puffer verschiedene gültige Paletten haben.
6. **Überlauf:** `transform_palette()` rechnet Bildpalette `*4` (6-Bit-VGA); einige Bilder laufen dabei über Byte (Kommentar im Code) – Verhalten muss bit-genau erhalten bleiben (Referenztest).

### 2.3 Schrift, Eingabe, Video, Kontrollzentrum

- **Schrift:** keine Bitmap-Schrift. `draw.cpp:332 draw_character()` (ca. 545 Zeilen) zeichnet jedes Zeichen als Strichzug (`LR`/`MR` → `grLineRel/grMoveRel` → `grLineTo`, Bresenham-Variante in `gr.cpp:47`, die `display::graphics.SCALE` im Fehlerterm benutzt) mit 1-Pixel-Linien in `legacyScreen()->setPixel`. Breiten: `TextDisplayLength()` (`draw.cpp:877`, Tabelle). Folge: Die Schrift ist bereits strichbasiert und lässt sich in 4x sauber rendern, ohne Layout zu ändern. ⚠ Der Fehlerterm hängt an `SCALE` (4 oder 2 je Option `xscale`): Linienform ändert sich bei `xscale=0`; im Port auf feste 4 einfrieren (heutiger Standard), sonst weichen Referenzbilder ab.
- **Tastatur:** `sdlhelper.cpp:287 av_process_event()`: `SDL_KEYDOWN` mit `keysym.unicode` (SDL 1.2: `SDL_EnableUNICODE(1)`, `SDL_EnableKeyRepeat`); Pfeile/Pos1/Ende/Bild/F1–F3 per `sym`. Rückgabe in `keybuf` (Ring), gelesen über `bioskey()`.
- **Maus:** `SDL_MOUSEMOTION/BUTTON*` → `av_mouse_cur_x/y`, `av_mouse_pressed_*` in Fensterpixeln; `SDL_BUTTON_WHEELUP/DOWN` werden zu Pfeiltasten (Shift = links/rechts). Systemcursor, kein eigener.
- **Video:** `mmfile.cpp` nutzt die alte libtheora-API (`theora_decode_YUVout`) plus libvorbis; nur 4:2:0; schreibt Planes in ein `SDL_Overlay` (`draw_video_frame(SDL_Overlay&)`, Zeile 261, kappt Breite/Höhe auf Overlaygröße). Nutzer: `mis_c.cpp` `PlaySequence` (160x100 bei x=80, y=3+plr*10, Vollbildmodus MAX/2), `news.cpp` (312x106 bei 4,4; `LoadNewsAnim`), `replay.cpp` (3 Stellen). Zeitsteuerung nur `idle_loop_secs(1.0/fps)` (`mis_c.cpp:439`, `replay.cpp:145`), keine Zeitstempel. Ton kommt getrennt aus `Assets->sSeq/fSeq` (`play_audio`, `pace.cpp:381`), nicht aus der Videodatei. Bestand: `data/video` 30 MB (mission, news 12 Dateien, training 10).
- **Nachrichten:** Zeitung/Nachrichtensprecher in `news.cpp` (1104 Zeilen): Hintergrund 1x-Bilder `images/news/*` (230 PNG), Video in 312x106-Fenster.
- **Kontrollzentrum (hartkodiert):** `mc.cpp:94 DrawControl()` lädt `images/control.img.<plr>.png` (nur 2 Varianten, nach Spieler); in `mis_c.cpp`: vier Schirme 68x46 bei `x = 6 + 240*(kk/2)`, `y = 5 + 52*(kk%2)` (USA) bzw. `7 + 59*(kk%2)` (UdSSR), Videofenster `(80, 3 + plr*10, 160, 100)`, Uhr `Clock()` bei x = 147/157/168/178, y = 108 (USA) / 121 (UdSSR); Bildtabellen `BABYPICX/BABYCLIF/BABYNORM.CDR` mit Zahl-Indizes. Keine Epochenvariante.
- **Hardwarebilder:** `hardware_images.*` kennt `@4x` (`ImageLookup::hdFile`), protokolliert nur („HD variant … not used yet“, `hardware_images.cpp:158`). `data/images`: 1307 PNG, 9,8 MB.

### 2.4 Build

| Punkt | Stand |
|---|---|
| SDL-Suche | `src/display/CMakeLists.txt`: `find_package(SDL REQUIRED)`, Ziel `SDL::SDL` (SDL 1.2, FindSDL) |
| vcpkg | `vcpkg.json` `"sdl1"`; Overlay-Port `vcpkg-ports/sdl1`, in `CMakePresets.json` Zeilen 139 und 151 |
| macOS | `CMakeLists.txt:75–93`: `sdl12-compat` lädt SDL2 zur Laufzeit, `fixup_bundle` kopiert beide Bibliotheken; `platform_macosx/`: `SDLMain.m` (228 Zeilen), `SDLMain.h`, `SDLMain.nib`, `CopyNIB.cmake`, `utils.m` (12), `music_osx.cpp`; Info.plist.in; ⚠ kein `NSHighResolutionCapable` gefunden |
| Linux/Windows | `platform_misc/main.c`, `platform_windows/main.c`; Debian-Abhängigkeit `libsdl1.2debian` (`CMakeLists.txt:52`); CI installiert `libsdl1.2-dev` bzw. `brew install sdl` (`.github/workflows/CI.yaml:84,91`) |
| SDL-Dateien | `display/*` plus `sdlhelper.*`, `Buzz_inc.h`, `mmfile.*`, `vab.cpp:245` (`SDL_Surface*`-Zugriff), `options.cpp`, `crash.cpp` |
| Sandbox | Linux, `libSDL2-dev` vorhanden (SDL2 2.30), Tests unter `test/game/*`, Trockenlauf `SDL_VIDEODRIVER=dummy` laut `autoplay.md` |

## 3. Architekturvorschlag

### 3.1 Schichten

```
Spielcode (unverändert, 320x200, Index)         HD-Daten (Dateien name@4x.png)
        │                                                │
  LegacySurface (8 Bit, Palette, wie heute)  ◄──── HD-Schatten je LegacySurface
        │  Operationen kopieren/verwerfen Schatten │   (RGBA 4x + Index-Stempel)
        ▼                                          ▼
  Compositor::compose(RGBA 1280x800)  ← CPU, ohne Fenster, testbar
        │  + Palettenfaktor je Index (Fade), Zyklus, Schnitt
        ▼
  SDL_Texture (streaming, ARGB8888) ─► SDL_Renderer ─► Fenster (Retina, Letterbox)
        ▲
  Videotexturen (IYUV, freie Größe) werden vom Renderer obenauf gezeichnet
```

- **Logische Schicht bleibt:** `LegacySurface`, Palette, alle 2 200+ Aufrufstellen und alle Zwischenpuffer arbeiten unverändert. Das ist die Kompatibilitätsgarantie von Phase C.
- **Compositor** (neu, `display/compositor.{h,cpp}`) wandelt `legacyScreen()` + aktuelle Palette + Fade-Zustand in `uint32_t rgba[1280*800]`. Standard: jedes logische Pixel → 4x4-Block (Pixelvervielfachung, kein Filter). Reine CPU-Funktion; kein SDL-Fenster nötig (Voraussetzung für Screenshots und Tests).
- **HD-Schatten:** Jeder `LegacySurface` darf optional einen Schatten tragen: `RGBA[4w*4h]` plus je logischem Pixel einen **Index-Stempel** (der Wert, den die 1x-Fassung beim Einblenden dort schrieb). `Surface::draw(PalettizedSurface…)` mit zugehörigem `@4x`-Bild schreibt beides (1x-Bild in die Indexfläche wie bisher, HD-Pixel in den Schatten). Beim Compose gilt je logischem Pixel:
  - Schatten vorhanden, Alpha > 0 **und** aktueller Index == Stempel → die 16 HD-Pixel des Blocks.
  - sonst (Spielcode hat darüber gezeichnet, HD-Alpha = 0, Palettenbereich dynamisch) → Palettenfarbe des Index im 4x4-Block.
  - Regel „Index == Stempel“ macht Überzeichnen durch Text, Kästen, Cursorumrisse, `fillRect` usw. ohne Eingriff in diese Funktionen korrekt (kein Hook in `setPixel`/`line`/`fillRect` nötig, kein Mehraufwand im Heißpfad). ⚠ Schwäche: Überzeichnen mit exakt dem Index des darunter liegenden 1x-Pixels bleibt HD-sichtbar; im Zweifel gewünscht.
  - `copyFrom/copyTo/draw/scaleTo/maskCopy` zwischen LegacySurfaces kopieren Schattenblöcke mit (Pop-up sichern und zurückschreiben; Zwischenpuffer wie `saveScreen`, 14 Stellen). `clear/fillRect/setPixel/line` verwerfen nichts aktiv (Stempelvergleich genügt), `clear()` setzt Schatten komplett zurück.
  - Schatten sind lazy: erst bei der ersten HD-Operation angelegt (Zwischenpuffer ohne HD kosten nichts; 1280x800x4 B = 4 MB je voller Schicht).
- **Palettenwirkungen auf HD-Pixel:**

| Effekt | 1x-Pfad heute | Echtfarbenpfad |
|---|---|---|
| Fade (`FadeIn/Out`, 159 Aufrufe) | Faktor `step/steps` je Index in `[from,to)` | `f[i]` je Index berechnen (wie `transform_palette`); HD-Pixel: `rgb * f[Stempel]`; gleiche Teilbereichslogik, `preserve`, `force_black` |
| Palettenzyklus (`DoCycle`) | Palette rotiert | Indexpixel wie bisher; HD-Pixel mit Alpha 0 im HD-Bild fallen auf Indexdarstellung zurück → der Konverter setzt Alpha 0 für die Zyklusindizes (Bereiche aus Palette des Originals, `port` 3 Bereiche) |
| Videoschirme (Palettenplätze 64–127) | `DoPack` schreibt Index+Palette | Pixel bleiben Indexpixel (nie HD überdeckt, wenn HD-Kontrollzentrum Alpha 0 an den Schirmflächen hat) oder ersetzt durch Monitor-Slots aus JSON (3.4) |
| Port-Umriss (Index 11) | Einzelpixel setzen/zurück | Index ≠ Stempel → 4x4-Block Gelb (blockig, ⚠ optional später als 4x-Kontur) |
| `checkPaletteCompatibility` | assert bei ungleichen Paletten | unverändert (Index-Ebene) |
| Bildpalette `*4`-Überlauf | `char`-Überlauf bei bestimmten Bildern | im Compositor 1:1 nachbilden; Referenztest C0 deckt das ab |

- **Text:** Stufe 1 (C2): Pixelschrift wie heute (4x Blöcke). Stufe 2 (C3b, optional, Entscheidung 6.1): `grLineTo` zeichnet zusätzlich eine antialiaste Linie (Breite ca. 0,9 logische Pixel = 3–4 HD-Pixel) in den HD-Schatten der Zieloberfläche und stempelt den Index; die Indexfläche behält die 1-Pixel-Linie (Kompatibilität für Zwischenpuffer und Rückgriff `getPixel`). `TextDisplayLength` und Layouts bleiben unverändert, weil die Strichdaten (`draw_character`) dieselben sind. Der Fehlerterm in `grLineTo` friert auf `SCALE=4` ein.
- **Rechtecke/Kästen:** unverändert Indexpixel in 4x4-Blöcken (scharfe Kanten, passend zum Pixelstil).
- **Overlays Video/Nachrichten:** eigene Streaming-Texturen (IYUV, Größe = Clipgröße), vom Renderer **nach** der Compose-Textur in das logische Rechteck `videoRect()*4` gezeichnet (GPU-Skalierung, Bilinear nur hier; kein Eingriff in Indexebene). Kein YUV→RGB auf der CPU.
- **Fenster/Retina:** `SDL_CreateWindow(…, 1280x800 logisch, SDL_WINDOW_ALLOW_HIGHDPI | RESIZABLE)`, `SDL_CreateRenderer(ACCELERATED|PRESENTVSYNC)`, `SDL_RenderSetLogicalSize(1280,800)` mit Letterbox, `SDL_HINT_RENDER_SCALE_QUALITY`: Standard `nearest` bei ganzzahligem Faktor, sonst `linear` (Option `--scale-quality`, 6.2). Vollbild: `SDL_WINDOW_FULLSCREEN_DESKTOP` (kein Moduswechsel). Mausposition: `SDL_RenderWindowToLogical`-Äquivalent bzw. SDL-eigene Logical-Size-Umrechnung ⚠ (Version prüfen), dann `x/4` für logische Koordinaten; `graphics.SCALE` entfällt (bleibt als Konstante `HD_FACTOR=4`).

### 3.2 Bildsuche `@4x`

Eine zentrale Funktion `display::image::loadWithHd(path)` (in `Filesystem::readImage`-Nähe):
1. `<name>.png` laden wie bisher (Pflicht; fehlt es: Platzhalter wie heute, `hardware_images`).
2. Existiert `<name>@4x.png` (Custom-Ordner vor `data/`, wie `ImageLookup::hdFile`), laden. Erwartet: RGBA oder RGB, Größe **exakt 4x** der 1x-Datei (sonst Warnung, Datei ignoriert; ⚠ Alternativ: auf 4x skalieren, nicht empfohlen). Alpha 0 = „Indexdarstellung verwenden“ (Zyklen, Schirme, Transparenz).
3. Fehlt `@4x`: kein Schatten, 1x-Bild wird 4x vervielfacht (altes und neues gemischt).
4. Palettenbild als Ausgangsbasis bleibt unverändert; der Index-Stempel des Schattens kommt aus der 1x-Datei. Transparenz des 1x-Bildes (Farbschlüssel) gilt für beide.
5. Verzeichnis `data/images/**` bleibt unverändert; HD-Dateien liegen daneben (Bestand 1307 PNG → HD-Bestand wächst; bei 4x grob 16-fache Pixelzahl, ⚠ Größenabschätzung 150–400 MB bei vollständigem Satz → Paket außerhalb Git, wie Videos).
6. `ImageLookup::hdFile` aus `hardware_images.*` wird nicht mehr nur protokolliert, sondern an `loadWithHd` durchgereicht (Anschluss in C3).

### 3.3 Skalierungsqualität

Standard: Pixelvervielfachung (nearest) für Indexpixel (entspricht Entscheidung „kein Filter“); HD-Bilder erscheinen 1:1. Letzter Schritt Compose-Textur → Fenster: ganzzahlig, wenn möglich (Retina 2x, 1280x800-Monitor 1x), sonst linear gegen Moiré (Besitzer-Monitor 5120x1440: 1440/800 = 1,8, nicht ganzzahlig). Entscheidung 6.2.

### 3.4 Kontrollzentren je Epoche

Neu: `data/gamedata/control_centers.json` (⚠ Name vorläufig).

```json
{ "centers": [
  { "id": "mercury_cape", "side": "US", "from_year": 1955, "to_year": 1964,
    "background": "images/mcc/mercury.png",
    "video_window": [80, 3, 160, 100],
    "monitors": [ {"id":"m0","rect":[6,5,68,46]}, {"id":"m1","rect":[6,57,68,46]},
                  {"id":"m2","rect":[246,5,68,46]}, {"id":"m3","rect":[246,57,68,46]} ],
    "clock": { "y": 108, "x": [147,157,168,178] } },
  { "id": "mcc_houston", "side": "US", "from_year": 1965, "to_year": 9999 }
] }
```

- Auswahl über Jahr (`Year`) und Seite; Rückfall auf bisherige Werte (`control.img.<plr>.png`, Positionen aus `mis_c.cpp`) wenn Datei fehlt oder JSON ungültig. Monitor-Inhalte (Babypics) bleiben zunächst die vorhandenen 68x46-Daten; neue Slots dürfen größere Rechtecke angeben (Quelle: Standbild/PNG oder Videotextur), Abbildung wie `DoPack`, aber mit `rect` aus JSON.
- Hartkodierte Stellen, die auf das JSON umgestellt werden: `mc.cpp:94` (Hintergrund), `mis_c.cpp` DoPack-Koordinaten, Video- und Uhr-Positionen (`PlaySequence`, `Clock`).
- HD: `images/mcc/<id>@4x.png`, Alpha 0 über den Monitorflächen, wenn dort weiter Palettenbilder laufen sollen.

## 4. Schritte

Reihenfolge: **C0** (Referenz, neu) → C1 → C2 → C3 → C4 → C5. C4 und C5 sind nach C2 unabhängig voneinander.

### C0 Referenz-Screenshots mit altem Code (S)

Ziel: Vergleichsbasis, bevor etwas umgebaut wird.
- `sdlhelper.cpp`: Option `--shots DIR` (und Testschalter `--script FILE`): in `av_sync()` (auch bei Autoplay-Ersatz, siehe unten) schreibt eine Funktion `shot(name)` die logische Indexfläche mit Palette und aktuellem Fade-Faktor als 320x200-RGB-PNG (`display/image.cpp` bekommt `writePNG`, libpng ist vorhanden).
- Skript-Format (Zeilen): `key N`, `click x y`, `wait N` (Syncs), `shot name`, `seed n`; Eingaben als `SDL_Event` in die bestehende Schlange. ⚠ Autoplay überspringt `av_sync`; das Skriptprogramm läuft daher **ohne** `--autoplay` unter `SDL_VIDEODRIVER=dummy`, mit festem `--seed`, `BARIS_SAVE` auf Wegwerfordner und Golden-Spielständen (`test/data/golden`).
- Szenenliste (ca. 25 Bildschirme): Hauptmenü, Optionen, Raumhafen (mit Zyklus-Frame 0 und 5), Budget, R&D, VAB, Kapsel-/Raketenauswahl (inkl. Platzhalterbild), Astronautenkomplex, Geheimdienst, Missionsplanung, Mission Control (USA/UdSSR) mit Videoschirm-Standbild, Nachrichten (s/w, Farbe), Endbildschirm, Fade-Mitte (step/steps = 1/2), Pop-up mit Wiederherstellung, Text mit allen Zeichen (`TextDisplayLength`-Testseite).
- Ablage: `test/data/shots/ref/*.png` (klein, 320x200 PNG, ⚠ ca. 25 x 15 KB), Vergleich `tools/media/shots_vergleichen.py` (Pillow; Modus `--exakt` / `--toleranz MAD`).
- Abnahme: zweimaliger Lauf liefert identische PNG (Determinismus); Ausgabe unter Linux und auf dem Mac gleich.
- Tests auf dem Mac (Besitzer): Skriptlauf starten, Abgleich Mac gegen Linux (Referenzen sind plattformneutral, da nur Indexfläche).

### C1 SDL2-Port (M)

Änderungen:

| Datei/Modul | Änderung |
|---|---|
| `src/display/CMakeLists.txt`, `CMakeLists.txt` | `find_package(SDL2 CONFIG REQUIRED)`, Ziel `SDL2::SDL2` (+ `SDL2::SDL2main` unter Windows); `CPACK_DEBIAN_PACKAGE_DEPENDS`: `libsdl2-2.0-0`; Zeilen 75–93 (sdl12-compat, `fixup_bundle`) entfallen |
| `vcpkg.json`, `CMakePresets.json:139,151`, `vcpkg-ports/sdl1` | `"sdl2"`; Overlay-Port und Preset-Verweise entfernen |
| `.github/workflows/CI.yaml:84,91` | `brew install sdl2`, `libsdl2-dev` |
| `display/graphics.{h,cpp}` | `SDL_Window*`, `SDL_Renderer*`, `SDL_Texture* _present` (Streaming, 1280x800 ARGB8888); `_video`/`_news` als `SDL_Texture*` (IYUV) mit `resizeVideo(w,h)`; `SCALE`/`updateScale` entfallen (Konstante 4) |
| `display/palette.cpp`, `palettized_surface.cpp`, `legacy_surface.cpp`, `surface.cpp`, `image.cpp` | `SDL_SetPalette`→`SDL_SetPaletteColors`; Farbschlüssel `SDL_SetColorKey(…, SDL_TRUE, key)`; `SDL_CreateRGBSurface(0,…)`; ggf. `SDL_FillRect/BlitSurface` bleiben |
| `game/sdlhelper.cpp` | `av_sync` neu (Compose + `SDL_UpdateTexture` + `RenderCopy` + Video + `RenderPresent`); `SDL_Scale2x/4x` (513–679) löschen; Events: `SDL_KEYDOWN`/`SDL_TEXTINPUT`, `SDL_MOUSEWHEEL`, `SDL_WINDOWEVENT`; `SDL_ACTIVEEVENT`, `SDL_EnableUNICODE/KeyRepeat` entfallen; `SDL_WM_*` → `SDL_SetWindowTitle/Icon`; Audio (`SDL_OpenAudio`) bleibt (⚠ in SDL2 „legacy“, funktioniert) |
| Tastatur | Sondertasten aus `keysym.sym` (Pfeile, Pos1/Ende/Bild, F1–F3 wie heute **plus** Return 13, Backspace 8, Tab 9, Esc 27, Keypad-Enter 13, Entf), Textzeichen aus `SDL_TEXTINPUT` (UTF-8; nur ASCII 32–126 an `keybuf`, ⚠ Umlaute verwerfen wie unter SDL 1.2), Strg/Alt-Kombinationen nicht doppelt zählen (nur eine Quelle je Taste) |
| `game/mmfile.{h,cpp}` | `draw_video_frame(SDL_Overlay&)` → `draw_video_frame(SDL_Texture*)` mit `SDL_UpdateYUVTexture`; Größe aus Clip (kein Kappen auf 160x100) |
| `game/Buzz_inc.h`, `vab.cpp:245`, `options.cpp`, `crash.cpp`, `platform_*` | Header/Typen anpassen (`SDLMod`/`SDLKey` → `SDL_Keymod`/`SDL_Keycode`; `SDL_getenv` → `getenv`) |
| `platform_macosx` | `SDLMain.m/.h`, `SDLMain.nib`, `CopyNIB.cmake` löschen (SDL2 legt Menü/Event-Loop selbst an; ⚠ Menüleiste „Beenden“ prüfen); `Info.plist.in`: `NSHighResolutionCapable=true`; `platform.cmake` entsprechend |
| `game/options.cpp:115,485,614,719` | Option `xscale` akzeptieren und ignorieren (Konfigdateien alter Spieler) |
| `game/gr.cpp` | Maus `/SCALE` → Fensterlogik (logische Koordinaten); `grLineTo` Fehlerterm fest `4` |

In C1 bleibt die Darstellung inhaltlich identisch zu heute (Compositor = reine 4x-Vervielfachung, 8-Bit-Palette → RGBA).
- Tests: C0-Skript, jede Szene exakt gleich (Heruntersampeln des 4x-Ergebnisses auf 320x200 durch Blockmitte = Referenz, 0 Abweichung); `ctest` komplett; Autoplay-Smoke (`tools/autoplay.sh`) ohne Absturz; Tastatur-Testliste (Name eingeben, Ziffernblock, Pfeile, F1–F3, Esc, Return, Umschalt-Mausrad).
- Abnahme: gleiche Referenzbilder; `otool -L` im App-Bundle zeigt `libSDL2` und **kein** `libSDL-1.2`/`sdl12-compat`; Fenster scharf auf Retina; Fade und Videos laufen wie vorher (Auge).
- Aufwand M. Tests auf dem Mac: Start, Menü, Neues Spiel, Eingabe Name, Raumhafen-Animation, Mission mit Video, Nachrichten, Vollbild und Fensterwechsel, Wechsel zwischen Monitoren (Retina/Dell U4919DW).

### C2 Echtfarbenebene und Faktor 4 (M)

| Datei/Modul | Änderung |
|---|---|
| neu `display/compositor.{h,cpp}` | `compose(const LegacySurface&, const FadeState&, uint32_t* out)`; Palettenfaktor je Index (aus `transform_palette` herausgelöst, bit-genau); Schnittstelle `FadeState{from,to,step,steps,force_black}` |
| neu `display/hd_shadow.{h,cpp}` | Schattenspeicher (RGBA4x + Stempel), Blockkopie für `copyFrom/copyTo/draw`, `clear` |
| `display/legacy_surface.*`, `surface.*` | optionaler Zeiger auf Schatten; Kopieroperationen propagieren (nur wenn Quelle oder Ziel Schatten hat) |
| `game/sdlhelper.cpp` | `transform_palette`/`fade_info` an den Compositor übergeben; `av_set_fading` unverändert in der Außenschnittstelle |
| `game/gr.cpp` | Stempel/Text unverändert (Stufe 1) |
| `display/image.cpp` | `readRGBAPNG` (für `@4x`; RGB und RGBA; heutiger Satz „we can't handle true-color PNGs“ entfällt für `@4x`) |

- Tests: Unit-Tests `test/display/compositor_test.cpp` (neu, GoogleTest-Muster wie `test/game/*`): (a) Palette → RGBA 4x4-Block, (b) Fade-Faktoren inkl. `preserve`/`force_black` und Überlaufbild, (c) Schatten: Stempel gleich/ungleich, Kopie in Zwischenpuffer, (d) Zyklus (Alpha 0). C0-Vergleich wie C1 weiter exakt.
- Abnahme: ohne `@4x`-Dateien keine Abweichung gegen C0/C1; Compose eines Vollbilds < 4 ms auf M-Chip ⚠ (CPU-Pfad 1,02 Mio. Pixel, Messung vor Freigabe), sonst Compose pro geänderter Zeile/Rechteck („dirty“) oder GPU-Palette (Shader) prüfen.
- Aufwand M.

### C3 HD-Bilder, Konverter, Schriftschärfe (M–L)

| Datei/Modul | Änderung |
|---|---|
| `game/filesystem.cpp:232 readImage` | `loadWithHd` (3.2); Rückgabe `PalettizedSurface` mit optionalem `hd()`-Anhang; Custom-Ordner-Vorrang wie bisher |
| `display/surface.cpp draw()` | HD-Block + Stempel in den Schatten des Ziels schreiben; Teilrechteck (Sprite-Bögen, `srcX/srcY`) mitschneiden |
| `game/hardware_images.cpp:158` | `hdFile` ans Laden durchreichen (Platzhalter bekommen `@4x` mit `tools/media/platzhalter_erzeugen.py --hd`) |
| `tools/media/bild_konvertieren.py` | neue Option `--hd`: Eingabe bleibt Master (z. B. 1280x800); schreibt `<name>.png` (1x, Palette des Originals, wie heute) **und** `<name>@4x.png` (RGBA, exakt 4x, Alpha 0 auf Zyklus-/Schirmindizes und Transparenz); `--hd-nur`; Ausgabeprotokoll „1x-Index == Stempel“-Prüfung |
| `tools/media/` | `hd_pruefen.py`: prüft Größe 4x, Alpha, Zyklusindizes, listet Bilder ohne `@4x` |
| Stufe 2 Text (optional, siehe 6.1) | `gr.cpp:grLineTo` schreibt zusätzlich antialiaste Linie in den Schatten (`HdStroke`), gesteuert über Option `--hd-text` |
| `doc/fork/eigene-grafiken.md`, `grafik-anbindung.md` | `@4x` wird nicht mehr „vorgemerkt“, sondern angezeigt; Abschnitt HD-Konvention aktualisieren |

- Tests: Unit-Test `hd_lookup_test`: `@4x` vorhanden/fehlt/falsche Größe; Misch-Test (ein HD-Bild + 1x-Bild auf einem Bildschirm); Screenshot-Vergleich nach C0-Methode **mit** HD-Testsatz `test/data/hd/` (vier Beispielbilder, künstlich erzeugt per Skript): Pixel außerhalb der HD-Rechtecke 0 Abweichung, innerhalb exakt gleich der `@4x`-Datei (Fade-Faktor 1), Pop-up-Test (HD-Bild + Kasten darüber, danach Wiederherstellung = Ausgangsbild).
- Abnahme: Beispielbild wird scharf angezeigt; Fade-Mitte stimmt mit Index-Fade überein (HD-Pixel = `rgb*f`); Text über HD-Bild korrekt; ein alter Spielstand läuft ohne HD-Dateien unverändert.
- Aufwand M (ohne Text-Stufe 2), L mit Stufe 2.
- Tests auf dem Mac: drei bis fünf echte `@4x`-Bilder (z. B. Hauptmenü, Rakete im R&D, Kontrollzentrum) im Custom-Ordner ablegen; Sichtprüfung auf Retina und Ultrawide.

### C4 Kontrollzentren je Epoche (M)

| Datei/Modul | Änderung |
|---|---|
| neu `data/gamedata/control_centers.json` | Schema 3.4; Basiseintrag reproduziert die jetzigen Werte exakt |
| neu `game/control_center.{h,cpp}` | Laden, Auswahl nach Jahr/Seite, Fallback, Validierung (Rechtecke im Bildschirm, Pflichtfelder) |
| `game/mc.cpp:94 DrawControl` | Hintergrund und optional `@4x` aus Eintrag |
| `game/mis_c.cpp` (`DoPack`, `Clock`, `PlaySequence`) | Positionen/Größen aus dem Eintrag, Monitor-Slots statt `6+240*(kk/2)`; Palettenplätze bleiben `64+kk*16` für klassische Slots |
| `game/replay.cpp` | gleiche Quelle wie `mis_c` (Schirme 156–182) |
| `tools/media/` | Beispielkontrollzentrum aus Platzhalter (`mcc_beispiel.json` + Bild) |

- Tests: Unit-Test `control_center_test` (JSON laden, Jahr→Eintrag, Fallback bei fehlender Datei, Positionsprüfung); Screenshot-Szene Mission Control (USA/UdSSR) = C0-Referenz bei Basiseintrag; zweiter Eintrag mit anderen Slots wird in Szene erkannt (Differenz nur in den Slots).
- Abnahme: klassisch identisch; Epochenwechsel (Mercury → Houston bei `from_year`) zeigt anderen Hintergrund und andere Slots; defekte JSON → Log-Warnung, Rückfall.
- Aufwand M. Tests auf dem Mac: Mission 1961 und 1967 ansehen.

### C5 Videopipeline (M)

| Datei/Modul | Änderung |
|---|---|
| `game/mmfile.{h,cpp}` | Dekodierte Größe und Bildrate je Clip (`w()/h()/fps()` wie bisher genutzt); Zeitstempel (Granulepos) je Frame; optionaler Ton aus derselben Ogg-Datei (Vorbis-Strang), Zeitbasis = Audiouhr; Unterstützung für Nicht-4:2:0 ⚠ nicht in C5 (nur 4:2:0, `OC_PF_420`) |
| `game/mis_c.cpp`, `news.cpp`, `replay.cpp` | `idle_loop_secs(1/fps)` durch Zeitplanung nach Zeitstempeln ersetzen (Frame überspringen, wenn spät); Videorechteck aus Clipgröße (Seitenverhältnis erhalten, Rechteck aus Kontrollzentrum-JSON); Textur bei Größenwechsel neu anlegen |
| `display/graphics.cpp` | `resizeVideo`/`resizeNews` |
| `game/filesystem` / Suchpfad | optionales Paket `data/video-hd/` (gleiche Unterordner und Namen wie `data/video/`); Vorrang, wenn vorhanden und Option `--hd-video` (Standard an), sonst Rückfall auf `data/video/` |
| `tools/media/video_konvertieren.py` | `--hd` (z. B. 1280x800, ⚠ Codec siehe 6.5), `--schneiden START DAUER`, Ton einbetten (`--ton-einbetten`) oder wie heute getrennt; schreibt in `video-hd/` bzw. Custom-Ordner |
| `data/video-hd/README` | Paketstruktur; Hinweis: nicht im Git |

- Tests: Unit-Test `mmfile_timing_test` (synthetische Ogg-Datei per `ffmpeg` im Test erzeugen, falls vorhanden; sonst überspringen): Frames/Zeit stimmen; Szene „Missionsvideo“ im Screenshot-Skript (Standbild Frame 10 der Testdatei `test/data/video/test.ogg`); Last-Test: 30 s 1280x800-Clip ohne Aussetzer (Auge).
- Abnahme: klassische Clips unverändert (Referenzbild); neue Clips beliebiger Größe/Rate laufen synchron mit Ton; fehlendes `video-hd/` ist kein Fehler.
- Aufwand M. Tests auf dem Mac: ein klassischer und ein HD-Clip, Nachrichtenfilm, Vollbildmodus.

### Reihenfolge, Abhängigkeiten, Gesamtaufwand

| Schritt | Aufwand | hängt ab von | Ergebnis |
|---|---|---|---|
| C0 | S | – | Referenzen + Skriptlauf |
| C1 | M | C0 | SDL2, Retina, ohne `sdl12-compat` |
| C2 | M | C1 | Echtfarbenebene, Faktor 4, Compositor |
| C3 | M–L | C2 | HD-Bilder, Konverter, (optional) HD-Text |
| C4 | M | C2 (C3 für HD-Hintergründe) | Epochenkontrollzentren |
| C5 | M | C1 | freie Clips, Ton, HD-Videopaket |

Testpunkte für den Besitzer: nach C1, nach C3, nach C5.

## 5. Risiken und Gegenmaßnahmen

| Risiko | Wirkung | Gegenmaßnahme |
|---|---|---|
| Palettenverhalten weicht ab (Überlauf `*4`, Fade-Randfälle) | Farbstich oder Sprung bei Fades | Compositor übernimmt `transform_palette` unverändert; Fade-Szenen 1/4, 1/2, 3/4 in C0 |
| `SCALE` im Linienalgorithmus (2 vs. 4) | andere Textform | auf 4 einfrieren, Option `xscale` ignorieren |
| Schatten-Kopie verpasst eine Pfad (`pixels()`-Rohzugriff 19 Stellen, `maskCopy`, `filter`) | HD-Pixel ersetzt falsch oder bleibt stehen | Stempelregel (Index muss passen) fängt die meisten Fälle; Liste der 19+9 Stellen im Reviewbogen, je Stelle prüfen; Szenen mit Pop-ups in C0 |
| Bildschirm-Wiederherstellung (`saveScreen`, 14 Stellen) erfasst HD nicht | HD-Hintergrund nach Pop-up verschwindet | Schatten ist Teil von `LegacySurface`; Kopieroperationen propagieren (3.1); Test (c) in C2 |
| Tastatur: SDL2 trennt Taste und Text | verlorene oder doppelte Zeichen, falsche Tasten (Return/Backspace) | feste Zuordnungstabelle, Testliste in C1; Texteingabe nur über `SDL_TEXTINPUT` |
| Mauskoordinaten Retina/Letterbox | Klicks daneben | Logical Size + Tests mit Fenster verkleinert/vergrößert/Vollbild |
| Compose-Kosten (1,02 Mio. Pixel je Sync, Fade-Schleife 10 ms) | Ruckeln | Messung in C2; „dirty“-Rechtecke oder Palettentextur/Shader als Plan B; HD-Video läuft ohnehin auf der GPU |
| `sdl12-compat`-Verhalten fiel bisher auf SDL2 zurück: unbekannte Eigenheiten (z. B. Vsync, Timer) | Zeitverhalten | `SDL_AddTimer(30)` und `idle_loop` prüfen; Messung Bildrate Raumhafen |
| Audio-API (`SDL_OpenAudio`) in SDL2 veraltet | spätere Entfernung | in C1 beibehalten, später auf `SDL_OpenAudioDevice` (S) |
| Speicher und Größe der HD-Dateien | Repo-Größe, Ladezeit | HD-Pakete außerhalb Git; Bilder lazy laden; PNG-Zeilenlimit 1 MB in `Filesystem::readImage` (`assert(length < 1024*1024)`) für `@4x` anheben ⚠ (Stapelpuffer) |
| Linux-/Windows-Build bricht | CI und Headless-Tests fallen aus | Linux bleibt Pflicht (6.3); Windows bestmöglich (⚠ ungetestet, kein Windows-Rechner) |
| Abstand zum Originalprojekt wächst | spätere Übernahmen schwierig | C1 (SDL2) ist als eigener Pull-Request-Kandidat an das Originalprojekt schneidbar, Rest (Compositor/HD) bleibt Fork |
| Rechte an Bildern/Videos (HD) | rechtliche Unklarheit | siehe 6.5; Quellenangabe je Datei in `hd_pruefen.py`-Bericht |

## 6. Offene Fragen an den Besitzer

1. **Schrift:** (a) Pixelschrift beibehalten (authentisch, keine Arbeit), (b) strichbasierte Schrift in 4x scharf (vorhandene Strichdaten, Layout unverändert), (c) echte skalierbare Schrift (TTF) – würde Textbreiten ändern (`TextDisplayLength`, 1164 Aufrufe) und Layouts brechen. Empfehlung: **(b)**, Umschalter `--hd-text`; (c) nicht in Phase C.
2. **Fenster und Vollbild auf dem 5120x1440-Monitor (Dell U4919DW):** logisch 1280x800 (8:5) hat auf 32:9 große Ränder; ganzzahlige Faktoren gibt es nur bis 1x (800 < 1440 < 1600, Faktor 1,8). Optionen: Letterbox mit linearer Skalierung 1,8x; Ränder schwarz oder mit Hintergrundmuster; Fenstermodus mit eigenem Faktor 1x/2x. Empfehlung: **Standard Fensterfaktor 2 (2560x1600 Retina-Pixel)**, Vollbild als `FULLSCREEN_DESKTOP` mit linearer Skalierung und schwarzen Rändern; Option `--scale-quality nearest|linear`, `--window-scale N`.
3. **Linux-Build erhalten?** Er trägt CI, Headless-Tests und Screenshot-Referenzen, kostet in Phase C kaum Mehraufwand. Windows nur „bauen, nicht pflegen“. Empfehlung: **Linux beibehalten**, Windows bestmöglich.
4. **Mindest-macOS:** SDL2 aus Homebrew/vcpkg läuft auf macOS 10.13+ ⚠; Retina/Metal-Renderer ab 10.14 sinnvoll. Empfehlung: **macOS 12 oder neuer** als dokumentierte Untergrenze, kein Eintrag für ältere Systeme (Entscheidung des Besitzers, welche Macs im Haushalt laufen).
5. **Videocodec für HD:** Theora (heute, `libtheora`, BSD-Lizenz, patentfrei, aber schwache Kompression und CPU-dekodiert, mit 1280x800 spürbar) vs. VP9/AV1 in WebM/Ogg (bessere Kompression, eigene Decoder `libvpx` BSD / `dav1d` BSD, größerer Eingriff in `mmfile`) vs. H.264/HEVC (Patentlizenzen, Hardware-Decoder VideoToolbox, nicht freie Verteilung). Empfehlung: **Theora in C5 beibehalten** (kein neuer Decoder, passt zu bestehenden Dateien und Werkzeug), HD-Auflösung bis 1280x800 testen; Wechsel auf VP9 erst, wenn die Größe der HD-Pakete untragbar wird. Rechte am Material (NASA gemeinfrei, sowjetisch ⚠ unklar) bleiben getrennt vom Codec und gelten nur für private Nutzung.
6. **HD-Bildformat und Paket:** `@4x.png` als RGBA (Alpha 0 = Indexdarstellung) wie in 3.2 beschrieben; alternativ ohne Alpha mit separater Maske. Zusätzlich: HD-Bilder im Repository oder als lokales Paket (`data/images-hd/`)? Empfehlung: **RGBA-PNG direkt neben dem 1x-Bild** (passt zur bestehenden `@4x`-Konvention, kein neues Format); Verteilung als Zusatzpaket außerhalb Git, sobald der HD-Satz > 50 MB wird.

## 7. Entscheidungen des Besitzers (30.11.2026)

Alle Empfehlungen aus Abschnitt 6 übernommen: (1) Strichschrift scharf in 4x, umschaltbar; (2) Fensterfaktor 2 als Standard, Vollbild `FULLSCREEN_DESKTOP` mit linearer Skalierung und schwarzen Rändern, Optionen für Fenstergröße und Skalierung; (3) Linux-Build bleibt; (4) macOS 12 oder neuer; (5) Theora für HD-Videos; (6) `name@4x.png` (RGBA) neben dem 1x-Bild, Zusatzpaket außerhalb Git ab ca. 50 MB.
