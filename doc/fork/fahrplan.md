# Fahrplan

Stand: 29.11.2026 · freigegeben vom Besitzer

| Phase | Inhalt | Aufwand | Ergebnis |
|---|---|---|---|
| A1 | Schritt 4d fertigstellen, testen, übernehmen | S–M | stabiler Stand |
| A2 | Schritt 4e: Blätter-Ansicht (Forschung, Kauf, VAB, Kapselwahl, Astronautenkomplex), Programme und Crews dynamisch | L | Zusatzhardware in allen Bildschirmen |
| A3 | Schritt 4f: KI rollenbasiert, Szenario-Auswahl, Grafikanbindung mit Platzhaltern (HD-fähig, `@4x`) | M | eigene Bilder für neue Hardware |
| – | Werkzeug Bildersuche (NASA-Fotos, optional Gemini) | S | Entscheidung zu API-Schlüssel offen |
| B | Etappe 5: historisches US-Szenario 1955–63, Mercury inkl. nicht geflogener Missionen, X-15, Nachrichten | L | erstes historisch spielbares Spiel |
| C | Etappen 6+7 mit HD-Grafik (Stufe C: Echtfarben, 4-fache Auflösung), danach Etappe 8 (Videos) | L + M | hochaufgelöste Grafik und Videos |
| D | Etappen 9–11: interplanetar, Gemini/Apollo/AAP/Skylab/Stationen, UdSSR | je L | Ausbaustufen 2 und 3 |

Entscheidungen 29.11.2026:
- HD-Grafik (Stufe C) in Phase C, zusammen mit SDL2-Port und Echtfarben-Ebene.
- Kein Glättungsfilter (Stufe B).
- Testpunkte auf dem Mac nach A2, A3 und B.

Parallel (Besitzer): Master-Bilder und -Videos nach `grafik-bedarf.xlsx` / `video-bedarf.xlsx` sammeln, Priorität 1 zuerst.

## Stand 01.12.2026

- A1–A3 erledigt (4d, 4e, 4f mit Grafikanbindung).
- B erledigt: B1 historisches Szenario, B2 Mercury-Vorlagen, B3 X-15, B4 historische Nachrichten. Probespiel auf dem Mac steht aus.
- Werkzeuge: `bild_konvertieren.py` kann Bilder für neue Hardware umwandeln; Gemini-Auftrag `gemini-auftrag.xlsx` (43 Bilder).
- Nächste Phase: C (SDL2, Echtfarben, HD-Grafik, Kontrollzentren), danach Videos.
