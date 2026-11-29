# Spezifikation B2 (Mercury-Missionsvorlagen) und B3 (X-15)

Stand: 29.11.2026 · Status: Entwurf, keine Codeänderung · Szenario-Datei `data/gamedata/scenarios/historical_us.json` wird parallel erstellt (hier nur referenziert).
Quellen: `recherche-mercury.md` (alle Missionsfakten stammen nur von dort), `inhaltsplan.md` (Abschn. 1–3), `historisch-vorschau.md` (Abschn. 2.4, 10), `hardware-katalog.md` (Abschn. 3, 9.3), `krisensystem.md`.
Fakten ohne Beleg in `recherche-mercury.md` sind mit ⚠ markiert.

## 1. Ziel und Abgrenzung

| Punkt | Inhalt |
|---|---|
| Ziel B2 | Mercury-Missionen (geflogen und gestrichen) als wählbare **benannte Vorlagen** im historischen Szenario. Es gibt keine neuen Missionsmechaniken: eine Vorlage ist ein Name, ein Text und eine Voreinstellung auf einem vorhandenen Missionstyp. |
| Ziel B3 | X-15 als eigenes, erforschbares Programm: bemannt, ohne Rakete, Abwurf von einer B-52, neuer Missionstyp „High-Altitude Flight“, Fluggerät mehrfach verwendbar, Piloten aus dem normalen Astronautenpool, Prestige für den ersten Flug über 100 km. |
| Nicht Teil | Neue Raketen oder Kapseln (Etappe 4c/4d), Dyna-Soar, unbemannte Tierflüge als eigene Mechanik, KI-Nutzung von X-15 (siehe 3.7), neue Grafiken und Clips. |
| Abhängigkeiten | Hardware-Katalog 4c/4d (`launch_mode`, `consumed_on_flight`, Rolle `spaceplane`), Szenario `historical_us.json`, Krisensystem (`mis_d.cpp`). B3 setzt B2 nicht voraus, beide teilen aber die Vorlagen-Infrastruktur (Datei, Auswahl). |
| Sprache | Spieltexte Englisch, Dokumentation Deutsch (Entscheidung 21.11.2026). |

## 2. B2: Mercury-Missionsvorlagen

### 2.1 Ist-Zustand im Code

| Thema | Befund |
|---|---|
| Missionstypen | `data/gamedata/mission.json` (62 Einträge, `mStr` in `data.h`): `Name`, `Abbr`, `Code` (Schrittstring), `Days`, `Dur`, `mEq`, `mCrew`, `mVab`, `PCat` (Prestigekategorien). Relevant: 2 `MANNED SUBORBITAL` (`ADE!`), 3 `UNMANNED SUBORBITAL`, 4 `MANNED EARTH ORBITAL`, 5 `UNMANNED EARTH ORBITAL`, 25 `MANNED ORBITAL DURATION` (`ABF@FGDE!`, `Dur 1`). |
| Schritte | `Code` wird in `mc2.cpp` (`MissionSteps`, ab Z. 87/196) in `Mev[]` zerlegt; Schrittbuchstaben A Start, B Trennung/Orbiteinschuss, D Wiedereintritt, E Landung, F Erdorbit-Aktivität, G Rückkehr/Abschluss (⚠ genaue Bedeutung vor Umsetzung gegen `mc2.cpp` und `fails.json` prüfen). Animationen: `seq.json`/`fseq.json` über `MissionIdSequence` (z. B. `520SPAR`), Fehlertexte `fails.json` (`MissionStep`, z. B. `F000`), Schrittfolge je Mission in `missSteps.json`. |
| Dauer | Spielerwert `DurationLevel` (Forschung). `DurationPenalty` (`prest.cpp`) rechnet `reqDuration = Days − 1`. Wahl in `future.cpp` über `nav.duration.value` (1…6, Anzeige per `GetDurationParens`: 1 = ohne Zusatz „A“, 2 = „(B)“ … 6 = „(F)“). Stufen laut Entscheidung 4: A 1–2 Tage, B 3–5, C 6–7, D 8–12, E 13–16, F 17–20. |
| Konsequenz | Eine 1–2-Tage-Mission (MA-9, 34 h) ist **Stufe A** und läuft auf Typ 4 ohne Dauer-Missionstyp. Erst Stufe B (MA-10) braucht Typ 25 mit `Days ≥ 2`. |
| Auswahl | `future.cpp`: Mission wird per Navigator (Docking, EVA, LM, Joint, Duration) und Pfeiltasten (`misType`) gewählt; `FutureMissionOk` prüft; Ergebnis in `Data->P[plr].Future[pad]` (`MissionType`: `Name[25]`, `MissionCode`, `Duration`, `Prog`, …). |
| KI | `aimis.cpp` / `aimast.cpp` wählen feste Missionstypen (`Mission_SubOrbital`, `Mission_Orbital_Duration` u. a.). |

### 2.2 Datenformat

Neue Datei `data/gamedata/mission_templates.json` (global, Szenario verweist per ID; Ladecode wie `decisions.json`, Cereal/JSON).

| Feld | Typ | Bedeutung |
|---|---|---|
| `id` | String | stabil, z. B. `"US.MR3"` |
| `name` | String (≤ 24 Zeichen, wegen `MissionType.Name[25]`) | Anzeigename, z. B. `"MR-3 FREEDOM 7"` |
| `date` | `{year, month}` | historisches Datum (nur Anzeige und Bonus, keine Sperre, siehe Frage 1) |
| `base_mission` | String | Name oder Index aus `mission.json` (z. B. `"MANNED SUBORBITAL"`); Ladefehler bei unbekanntem Typ |
| `duration_level` | `"A"`…`"F"` | Voreinstellung; Mercury höchstens `"B"` |
| `crew` | Zahl | Besatzungsgröße (Mercury 1, unbemannt 0) |
| `requires` | Liste Katalog-IDs | Pflicht-Hardware, z. B. `["US.MERCURY","US.REDSTONE"]` (Atlas D: `US.ATLAS_D`) |
| `status` | `"flown"` / `"unflown"` | nur Anzeige (Kennzeichnung „historical“ / „cancelled“) |
| `description` | String (Englisch, ≤ 2 Zeilen à ≈ 36 Zeichen ⚠ Zeilenbreite in `future.cpp` prüfen) | Kurztext im Spiel |
| `bonus` | optional `{prestige: n, condition: "within_months", months: k}` | optionaler Prestigebonus; Standard: keiner |
| `scenarios` | Liste | Szenario-IDs, in denen die Vorlage erscheint (`HISTORICAL_US`) |

Szenario-Anbindung: `historical_us.json` erhält ein Feld `mission_templates` (Liste von IDs oder `"all"`). Im Szenario `classic` ist die Liste leer, damit das Originalverhalten unverändert bleibt.

### 2.3 Darstellung (minimale UI-Änderung in `future.cpp`)

| Element | Verhalten |
|---|---|
| Einstieg | Auf dem Bildschirm „Future Missions“ bleibt die Auswahl der Missionstypen wie bisher. Gibt es im Szenario Vorlagen zum aktuell gewählten Typ (`base_mission == misType`), erscheint in der freien Fläche der Infozeile ein Hinweis `T: TEMPLATE`. |
| Bedienung | Taste `T` (und Klick auf die Zeile) schaltet reihum: keine Vorlage → Vorlage 1 → … → keine. Eine Vorlage setzt nur Dauerstufe (wenn `Dur`), Namen und Beschreibung; Navigator-Sperren und `FutureMissionOk` gelten unverändert. |
| Anzeige | Die Zeile mit dem Missionsnamen zeigt den Vorlagennamen statt `Mission.Name`, darunter die Beschreibung (zwei Zeilen). Datum und Status als Kürzel (`1961 MAY · FLOWN`). |
| Speicherung | `MissionType` bekommt `int16_t Template` (−1 = keine). `Name` wird beim Setzen mit dem Vorlagennamen überschrieben, damit Missionsbericht, Historie und Wiederholung ohne Änderung funktionieren. Spielstand-Kompatibilität nicht erforderlich (Entscheidung 21.11.2026). |
| Auswirkung auf Regeln | keine: Sicherheitswürfe, Kosten und Prestige laufen über den Basistyp. Einzige Zusatzwirkung ist der optionale `bonus`. |
| Fehler | Fehlt Hardware (`requires`), bleibt die Vorlage wählbar, `FutureMissionOk` meldet wie bisher die fehlende Ausrüstung. |

### 2.4 KI-Verhalten

Die KI wählt weiter Basistypen (`aimis.cpp`) und kennt keine Vorlagen (`Template = −1`). Im historischen Szenario ist die USA nur für menschliche Spieler vorgesehen (Entscheidung 7). Die sowjetische Seite bleibt klassisch. Kein KI-Code nötig.

### 2.5 Vorlagen (alle Fakten aus `recherche-mercury.md`, Abschn. 3)

Dauerstufe: MA-9 mit 34 h 19 min 49 s liegt in Stufe A, MA-10 (geplant 3 Tage) in Stufe B (Entscheidung 4).

**Bemannte Vorlagen**

| ID | Name im Spiel | Datum | Basistyp | Dauer | Crew | Hardware | Status | Kurztext (Entwurf, Englisch) |
|---|---|---|---|---|---|---|---|---|
| `US.MR3` | MR-3 FREEDOM 7 | 05.05.1961 | 2 Manned Suborbital | – | 1 | Mercury + Redstone | flown | First American in space. 15 min 28 s, 5 min 16 s weightless. |
| `US.MR4` | MR-4 LIBERTY BELL 7 | 21.07.1961 | 2 Manned Suborbital | – | 1 | Mercury + Redstone | flown | Hatch fired early; capsule lost. Pilot almost drowned. |
| `US.MR5` | MR-5 (CANCELLED) | geplant 1961 ⚠ | 2 Manned Suborbital | – | 1 | Mercury + Redstone | unflown | Third manned suborbital training flight. Crew not confirmed ⚠. |
| `US.MR6` | MR-6 (CANCELLED) | geplant 1961 ⚠ | 2 Manned Suborbital | – | 1 | Mercury + Redstone | unflown | Fourth suborbital flight, cancelled mid-1961. Crew not confirmed ⚠. |
| `US.MA6` | MA-6 FRIENDSHIP 7 | 20.02.1962 | 4 Manned Earth Orbital | A | 1 | Mercury + Atlas D | flown | First American orbital flight, 3 orbits, 4 h 55 min. Heat-shield warning. |
| `US.MA7` | MA-7 AURORA 7 | 24.05.1962 | 4 Manned Earth Orbital | A | 1 | Mercury + Atlas D | flown | 3 orbits. Landed 400 km past the target. |
| `US.MA8` | MA-8 SIGMA 7 | 03.10.1962 | 4 Manned Earth Orbital | A | 1 | Mercury + Atlas D | flown | 6 orbits, 9 h 13 min. |
| `US.MA9` | MA-9 FAITH 7 | 15.05.1963 | 4 Manned Earth Orbital | A | 1 | Mercury + Atlas D | flown | 22 orbits, 34 h 19 min. Longest Mercury flight, manual reentry. |
| `US.MA10` | MA-10 (CANCELLED) | geplant 1963 | 25 Manned Orbital Duration | B | 1 | Mercury + Atlas D | unflown | Planned three-day flight. Cancelled June 1963. |

Anmerkungen zu den Fakten:

| Vorlage | Beleg und Unsicherheit |
|---|---|
| MR-3 | Apogäum 116,5 mi, Schwerelosigkeit 5:16 [P SP-4201 App. D]. Name der Besatzung bewusst nicht im Vorlagentext (Besatzung kommt aus dem Spielerpool). |
| MR-4 | Sprengluke aktivierte vorzeitig, Kapsel verloren, Schwerelosigkeit 5:18 [P]. Ursache ungeklärt. |
| MR-5 | Ziel: dritter bemannter Suborbitalflug; Booster 5 ging an MR-BD [P SP-4201]; Crew (Glenn laut Astronautix) ⚠ nicht primär bestätigt; Streichung 18.08.1961 offiziell angekündigt (Redstone-Ziele erreicht) [P]. Geplantes Flugdatum: nicht ermittelt ⚠. |
| MR-6 | Vierter Suborbitalflug, von der STG ca. 6 Wochen vor MR-4 gestrichen [P S. 377]; Crew (Slayton laut Astronautix) ⚠; Datum nicht ermittelt ⚠. |
| MA-6 | 3 Orbits, 4:55:23 [P]; Warnsignal „Hitzeschild lose“, Retropack nach Retrofeuer behalten (Verknüpfung Krisensystem, 2.6). |
| MA-7 | 3 Orbits, 4:56:05; Landung 400 km über Ziel hinaus [P]. |
| MA-8 | 6 Orbits, 9:13:11 [P]. |
| MA-9 | 22 Orbits, 34:19:49 [P]; Landung 8,1 km vom Ziel; manueller Wiedereintritt [P SP-4012]. Startversuch 14.05. abgebrochen. |
| MA-10 | Dreitägiger Aufenthalt geplant (Williams/MSC [P SP-4201 S. 502]); Astronautix nennt zweiten Eintagesflug ⚠; Shepard als Pilot laut Wikipedia ⚠; Streichung Juni 1963 [P]. Name „Freedom 7 II“ [M] wird nicht verwendet. |

**Unbemannte und Tierflüge (optional, Stufe 2 der Umsetzung)**

| ID | Name | Datum | Basistyp | Besatzung | Status | Kurztext |
|---|---|---|---|---|---|---|
| `US.MR1A` | MR-1A | 19.12.1960 | 3 Unmanned Suborbital | 0 | flown | Repeat of MR-1 after the pad failure. 15 min 45 s. |
| `US.MR2` | MR-2 HAM | 31.01.1961 | 3 Unmanned Suborbital | 0 (Schimpanse) | flown | Chimpanzee flight. Flew higher and farther than planned. |
| `US.MA4` | MA-4 | 13.09.1961 | 5 Unmanned Earth Orbital | 0 | flown | Unmanned test, one orbit, 1 h 49 min. |
| `US.MA5` | MA-5 ENOS | 29.11.1961 | 5 Unmanned Earth Orbital | 0 (Schimpanse) | flown | Chimpanzee, two orbits, 3 h 21 min. |

Hinweis: Das Spiel kennt keine Tiere. Schimpanse ist nur Textvermerk, die Mission läuft als unbemannt. MR-1 (Fehlschlag), MA-1/MA-3 (Trägerfehlschläge), MR-BD und Little Joe werden nicht als Vorlagen angeboten: Fehlschläge ergeben sich aus dem Würfel, die Übrigen haben keinen Spielmechanik-Gegenpart (Little Joe: Abbruchtest, Rakete nicht im Katalog).

### 2.6 Krisen-Verknüpfung

`decisions.json` hat bereits ein Szenario „MA-6 Hitzeschild“ (Alarm, Schritt D). Vorschlag: Vorlagen-ID `US.MA6` erhöht dort die Alarmwahrscheinlichkeit nicht, sondern wählt nur den historischen Text (Feld `template` in der Krisenzuordnung). MR-4 (Luke) als Alarm bei Schritt E mit Text „HATCH“ ⚠ (neuer Eintrag; Ursache ungeklärt, daher nur Textvariante, keine Folgenänderung). Mercury-Abbruchsystem: `abort_system: escape_tower` (siehe `krisensystem.md`).

## 3. B3: X-15

### 3.1 Katalogeintrag

Neue Einträge in `hardware.json` (Rolle `spaceplane`), Kategorie `manned`, Seite `US`, nicht Teil von `classic.json`; Aufnahme in `historical_us.json`.

| Feld | X-15 | Begründung |
|---|---|---|
| `id` | `US.X15` | |
| `role` | `spaceplane` | `inhaltsplan.md` Abschn. 2 |
| `launch_mode` | `air_launch` | kein Raketeneintrag nötig |
| `consumed_on_flight` | `false` | Fluggerät fliegt mehrfach |
| `lifetime_flights` | Zahl (Vorschlag 10 ⚠ Spielwert, nicht historisch) | Verschleiß, siehe 3.5 |
| `crew` | 1 | |
| `reach` | `suborbital` | |
| `researchable` | `true` | wie Mercury, mit `requires` (Vorschlag: keines, Start 1959) |
| `available_from` | 1959 ⚠ | `inhaltsplan.md`: 1959–68 ⚠ (Modellwissen, nicht geprüft) |
| `abort_system` | `none` ⚠ | Annahme für Spielregel: kein Rettungssystem beim Start, Notausstieg nicht modelliert; Sicherheitsabzug siehe 3.4 |
| `anim_id` / `images` | Platzhalter (siehe 3.8) | |
| `prestige_first` | neue Kategorie (3.6) | |

Trägerflugzeug B-52: **Infrastruktur** (Katalog `category: misc`, `role: carrier_aircraft`, einmalig zu kaufen/zu erforschen, keine Verbrauchsware, wird nicht pro Flug gezählt). Der VAB-Zusammenbau (`vab.cpp`) verlangt bei `launch_mode: air_launch` statt einer Rakete den Besitz des Trägers (`requires: ["US.B52_CARRIER"]`).

### 3.2 Neuer Missionstyp

Neuer Eintrag in `mission.json` (Index am Ende, z. B. 62; `enum MissionValues` in `data.h` ergänzen).

| Feld | Wert |
|---|---|
| `Name` / `Abbr` | `HIGH-ALTITUDE FLIGHT` / `HIGH-ALT` |
| `Code` | siehe 3.3 |
| `mEq` | wie bemannt suborbital, jedoch auf `spaceplane` bezogen (`mEq` ist heute Programmindex, deshalb Auswertung per Rolle; ⚠ Umsetzung über Katalog-Regel `min_mission`) |
| `mCrew` | 1 Person (Wert wie Typ 2) |
| `Days` / `Dur` | 1 / 0 (keine Dauer) |
| `PCat` | neue Kategorie „first flight above 100 km“ (3.6) |
| Hardware | Pflicht: Programm mit `launch_mode: air_launch` und Träger-Infrastruktur |

Optional zwei Höhenstufen als Vorlagen (B2-Mechanik): `US.X15_HIGH` (Flug in große Höhe) und `US.X15_100KM` (Ziel über 100 km). Beide sind Basistyp 62. Historische Höhen und Daten: ⚠ nicht in `recherche-mercury.md`, daher nur Platzhalter-Text („Rocket-plane flight above 100 km“), vor Umsetzung prüfen. `inhaltsplan.md` nennt zwei Flüge über 100 km 1963 ⚠.

### 3.3 Schrittfolge

Vorhandene Schrittbuchstaben ordnen sich nur teilweise zu. Es bleibt bei höchstens einer neuen Gruppe von Buchstaben; endgültige Wahl nach Prüfung der Parserzeichen in `mc2.cpp` (⚠ freie Zeichen). Klein- und Sonderzeichen sind teilweise belegt (`a d e f g b c ~ @ %`).

| Phase | Schritt | Mapping |
|---|---|---|
| Abwurf von der B-52 | neu `h` ⚠ („Drop“) | neu; Fehler: Träger, Abwurfmechanismus |
| Zündung und Steigflug | `A` (Start) | vorhanden; Klasse „Primary Booster“ wird bei `air_launch` auf das Raketentriebwerk des Fluggeräts umgebogen (`MissionSteps` Fall `'A'`) |
| Gipfelpunkt | neu `i` ⚠ („Apex“) | neu; Messung/Ziel „über 100 km“ wird hier gewertet |
| Gleitflug und Wiedereintritt | `D` (Wiedereintritt) | vorhanden |
| Landung auf der Piste | `E` (Landung) | vorhanden, Landung am Boden statt Wasser |

Vorgeschlagener Code: `hAiDE!`, Eintrag in `missSteps.json` entsprechend den Typ-2-Zeilen (Planungszeile ⚠ Muster aus Zeile `02: A0 B0 E011 Z` übernehmen, Parameter nach Lesen von `mc.cpp`).

Fehlerzeilen in `fails.json` (neu, Gruppen `H…`, `I…` plus Anpassung `A…`, `D…`, `E…` mit Text-Varianten für Fluggerät):

| Schritt | Fehlerbilder (Entwurf, Englisch) | Klasse (Krisensystem) |
|---|---|---|
| Drop | „CARRIER RELEASE FAILS. FLIGHT ABORTED“ | Missionsziel gefährdet |
| Zündung/Steigflug | „ENGINE SHUTS DOWN ON IGNITION“; „ENGINE FIRE“ | Missionsziel / Lebensgefahr |
| Apex | „ATTITUDE CONTROL LOST AT APEX“ | Lebensgefahr |
| Wiedereintritt/Gleitflug | „AIRFRAME OVERHEATS“; „FLIGHT CONTROL FAILS“ | Lebensgefahr |
| Landung | „GEAR DAMAGE ON LANDING“ | Störung (Fluggerät beschädigt) |

### 3.4 Abbruch und Krisensystem

| Thema | Regel |
|---|---|
| Abwurfphase | Abbruch möglich: Fluggerät bleibt am Träger oder landet; Basis hoch (Vorschlag 80, in `decisions.json` je Schrittbuchstabe). |
| Ab Zündung | `abort_system: none` ⚠: Option „ABORT“ nur als Notlandung mit niedriger Basis (Vorschlag 40). Besatzung gefährdet, daher Klasse „Lebensgefahr“ bei Triebwerks-/Steuerfehlern. |
| Alarm (Typ 1201) | Schritte `A` und `D` alarmfähig, wie im Basissystem. |
| Wiederverwendung | Fluggerät überlebt Teilfehlschlag mit Beschädigung (3.5); bei „Lebensgefahr“ und verlorener Besatzung wird das Fluggerät zerstört (`consumed` nur im Verlustfall). |
| Technik | `decisions.json` um Schritte `h`, `i` ergänzen (Abbruchbasis); `mis_d.cpp` wertet Buchstaben generisch. Test: Klassifizierung der neuen Fehlercodes. |

### 3.5 Wiederverwendbarkeit und Lebensdauer

| Thema | Regel |
|---|---|
| Zählung | Jeder Flug erhöht `FlightsUsed` des Fluggeräts (neues Feld im Spielzustand je Seite, Liste „Flugzeuge“; Serialisierung in `data.h`/`Players`). |
| Verfügbarkeit | Fluggerät ist belegt, solange eine Mission geplant ist; nach dem Flug wieder frei (keine Kaufpflicht je Flug). |
| Lebensdauer | `lifetime_flights` (3.1); bei Erreichen wird das Gerät ausgemustert, Ersatz kostet `unit_cost`. Anzeige „FLIGHTS LEFT n“ im VAB. |
| Beschädigung | Teilfehlschlag: Fluggerät eine Runde gesperrt (Wartung); Kosten Vorschlag 1 MB ⚠. |
| Sicherheit | Erfahrung wie bei anderen Programmen über `Safety` je Flug (`RD`-Mechanik unverändert). |

### 3.6 Prestige

| Punkt | Regel |
|---|---|
| Kategorie | Neu: „First flight above 100 km“. `MAXIMUM_PRESTIGE_NUM` ist 28 und alle Plätze 0…27 sind belegt (`data.h`, `Prestige_MannedSpaceMission = 27`); der Wert wird auf 29 erhöht, Kategorie 28. |
| Auswertung | `prest.cpp`/`AllotPrest`: Wert vergeben bei erfolgreichem Schritt „Apex“ (neuer Meilenstein-Mapping in `PrestMap`); „Erster“ wie bisher über `Prestige[].Place`. Höhe wird nicht simuliert: Auslöser ist die Mission „High-Altitude Flight“ mit Zielstufe 100 km (Vorlage `US.X15_100KM`) und bestandenem Apex-Schritt. |
| Punktwert | Vorschlag 6 ⚠ (Wert nach Probespielen; kleiner als „Man in Space“, weil das Ereignis nur aus Modellwissen belegt ist). |
| Meilenstein-Straf­kette | Neue Kategorie darf `MilestonePenalty` nicht beeinflussen (`PrestMap` liefert −1). |
| Hinweis | Ob suborbitale Flüge über 100 km „Weltraumflug“ zählen, ist historisch strittig ⚠; hier nur Spielregel. |

### 3.7 KI

Die KI kennt X-15 nicht (kein Eintrag in `aimis.cpp`/`aipur.cpp`, Forschung nur menschlich). Im historischen Szenario ist die USA nur menschlich spielbar, sodass die Lücke keine Folgen hat. Sicherstellen: `researchable`-Programme ohne KI-Priorität (`ai_tier: 0`) werden von der KI weder gekauft noch geplant.

### 3.8 Animations-Rückfall

Es gibt keinen Clip für Abwurf und Gleitflug. Rückfall in `seq.json`/`fseq.json` (Schlüssel `MissionIdSequence`): Start/Steigflug mit vorhandenem Start-Clip eines Trägers (Platzhalter Redstone/Atlas, wie in `hardware-katalog.md` Abschn. 3.1 vorgesehen), Wiedereintritt/Landung mit Kapselclips; Abwurf ohne Clip (Textkarte „DROP FROM B-52“). Eigene Clips später über den Custom-Ordner. Sequenzdatei-Einträge müssen für Erfolg und alle neuen Fehlerzeilen vorhanden sein, sonst stürzt die Auflösung ab (⚠ Verhalten bei fehlendem Schlüssel in `hardware.cpp` Z. 1111–1150 prüfen).

## 4. Technische Änderungen je Datei

| Datei | Änderung | B |
|---|---|---|
| `data/gamedata/mission_templates.json` (neu) | Vorlagen 2.5 | B2 |
| `data/gamedata/scenarios/historical_us.json` | Felder `mission_templates`, Aufnahme X-15 und B-52 | B2/B3 |
| `src/game/data.h` | `MissionType.Template`; `enum MissionValues`; `MAXIMUM_PRESTIGE_NUM` 29; neue Prestigekonstante; Zustand für `FlightsUsed` | beide |
| `src/game/mission_util.*` | Laden/Suchen der Vorlagen (`GetTemplate`, `TemplatesFor(base)`) | B2 |
| `src/game/future.cpp` | Taste `T`, Anzeige Name/Beschreibung, Setzen von Dauer und `Template` | B2 |
| `src/game/newmis.cpp` | Namensübernahme in Planung/Historie, keine Logikänderung | B2 |
| `src/game/aimis.cpp` | keine (Absicherung: `Template = −1`) | B2 |
| `data/gamedata/mission.json`, `missSteps.json` | neuer Typ 62, Schrittzeile | B3 |
| `src/game/mc.cpp`, `mc2.cpp` | neue Schrittbuchstaben `h`, `i`; `'A'` bei `air_launch`; Hardware-Klasse Fluggerät | B3 |
| `src/game/vab.cpp`, `crew.cpp`, `hardware.cpp` | `air_launch` ohne Rakete; Fluggerät mit Besatzung; Verwendungszähler, Lebensdauer | B3 |
| `src/game/mis_d.cpp`, `data/gamedata/decisions.json` | Abbruchbasen für `h`, `i`; X-15-Texte | B3 |
| `data/gamedata/fails.json`, `seq.json`, `fseq.json` | Fehlerzeilen, Sequenz-Schlüssel (Platzhalter) | B3 |
| `src/game/prest.cpp` | Kategorie 28, `PrestMap`, Punkte | B3 |
| `data/gamedata/hardware.json` | Einträge `US.X15`, `US.B52_CARRIER` | B3 |
| `src/game/rdplex.cpp`, `aipur.cpp` | Forschung für `spaceplane`; KI überspringt | B3 |

### Tests (Verzeichnis `test/game/`)

| Test | Inhalt |
|---|---|
| `mission_template_test.cpp` (neu) | Laden und Validierung (unbekannter Basistyp, Namenslänge, Dauerstufe ≤ B für Mercury), Zuordnung `TemplatesFor`, Namensübernahme |
| `mission_step_chain_test.cpp` | Schrittkette Typ 62 (Reihenfolge, Fehlerzeilen vorhanden, Sequenzschlüssel auflösbar) |
| `hardware_catalog_test.cpp` | `launch_mode`/`consumed_on_flight`/Lebensdauer lesen, `air_launch` ohne Rakete montierbar |
| `crisis_test.cpp` | Klassen der neuen Fehlercodes, Abbruchbasis `h`/`i` |
| `mission_test.cpp` / `golden_test.cpp` | Klassisches Szenario unverändert (Goldene Tests bleiben grün); Prestige-Kategorie 28 beeinflusst keine bestehenden Werte |
| `serialize_test.cpp` | `Template` und `FlightsUsed` in Spielstand |
| `scenario_test.cpp` | `historical_us.json` lädt mit Vorlagen und X-15 |

Autoplay (`doc/fork/autoplay.md`): Lauf `--scenario historical_us` (⚠ sobald die Szenariodatei existiert) mit festem Zufallsstartwert über mehrere Jahre. Sicherstellen: KI plant nie Typ 62 oder Vorlagen. Zusätzlich Skript-Hilfsoption (Vorschlag `--autoplay-human-templates`, nur Test), die für Spieler 0 Vorlagen und X-15-Flüge plant, damit Asserts im menschlichen Pfad auffallen. Manueller Test: Dialog und Animation im echten Spiel (nicht automatisierbar, wie schon beim Krisensystem).

### Aufwand und Risiken

| Teil | Aufwand | Begründung |
|---|---|---|
| B2 Datenformat und Laden | S | eine JSON-Datei, kleine Struktur |
| B2 UI `future.cpp` | M | Legacy-Bildschirm mit festen Koordinaten, Zeilenbreite begrenzt |
| B2 Inhalte (Texte, Prüfung gegen Recherche) | S | Fakten liegen vor; MR-5/6, MA-10 mit ⚠ |
| B3 Katalog + Fluggerät (Lebensdauer, Zustand) | M | neuer Spielzustand „Flugzeuge“, Serialisierung |
| B3 Missionstyp, Schritte, Fehler, Krisen | M–L | neue Schrittbuchstaben in der alten Parserlogik, `fails.json`/`seq.json` aufwendig |
| B3 Prestige | S | eine Kategorie, aber Obergrenze 28 muss überall geprüft werden |
| Gesamt | L (B2 ≈ M, B3 ≈ L) | |

| Risiko | Gegenmaßnahme |
|---|---|
| Legacy-Parser kennt keine freien Schrittzeichen; Mission-Arrays sind auf 62 ausgelegt (`unused_AIMissions[62]`, `aimis.cpp`) | Vor Umsetzung Kapazitäten der Arrays prüfen (⚠), Index 62 nötig |
| `MAXIMUM_PRESTIGE_NUM` überall fest (Anzeige, Serialisierung, Hall of Fame) | `grep` auf Konstante, Tests |
| Fehlende Sequenzschlüssel brechen Abspielen | Pflicht-Test „alle Schlüssel auflösbar“ |
| X-15-Fakten nur aus Modellwissen (⚠) | vor Umsetzung gegen NASA-Quellen prüfen und in `recherche-mercury.md` (oder eigener Recherche) nachtragen |
| Vorlagentext zu lang für Legacy-Bildschirm | Zeilenbreite messen, Texte kürzen, Test auf Maximum |
| Gleichzeitiger Umbau Katalog 4c/4d | Reihenfolge: B3 erst nach 4d, B2 kann vorher als reines Namens-/Textfeature starten |

## 5. Offene Fragen an den Besitzer

| Nr. | Frage | Empfehlung |
|---|---|---|
| 1 | Sollen Vorlagen nur im historischen Datumsfenster wählbar sein (z. B. MA-6 ab 1962) oder immer? | Immer wählbar; `date` nur Anzeige, optionaler Bonus bei Flug innerhalb von 6 Monaten um das Datum. |
| 2 | Sollen unbemannte und Tierflüge (MR-1A, MR-2, MA-4, MA-5) als Vorlagen erscheinen? | Ja, aber zweite Ausbaustufe nach den bemannten Vorlagen; Tiere nur als Text. |
| 3 | Wie viele Flüge pro X-15 (`lifetime_flights`) und wie wird Wartung gesperrt? | 10 Flüge, eine Runde Sperre nach Teilfehlschlag; Werte nach Probespielen anpassen (keine historische Grundlage). |
| 4 | Punktwert und Schwelle der Prestige-Kategorie „über 100 km“: eigene Kategorie oder Zusatz zu „Man in Space“? | Eigene Kategorie, 6 Punkte, nur einmal vergeben; vorher X-15-Daten (Höhe, Datum) gegen Primärquellen prüfen. |
| 5 | Soll die X-15 eine Rettungsmöglichkeit (`abort_system`) haben? | Nein (`none`) mit Notlandung als Abbruch; vermeidet neues Rettungssystem, passt zum Risiko des Programms. |

## 6. Entscheidungen des Besitzers (29.11.2026)

| Nr. | Entscheidung |
|---|---|
| 1 | Vorlagen immer wählbar; Datum nur Anzeige, kleiner Bonus bei Flug innerhalb ±6 Monaten |
| 2 | Unbemannte und Tierflüge (MR-1A, MR-2, MA-4, MA-5) als Vorlagen, nach den bemannten; Tiere nur im Text |
| 3 | X-15: 10 Flüge Lebensdauer, eine Runde Wartung nach Teilfehlschlag (Spielwert) |
| 4 | Eigene Prestige-Kategorie „über 100 km“, 6 Punkte, einmalig |
| 5 | X-15 mit Schleudersitz (`ejection_seats`), nur in niedriger Höhe wirksam; sonst Notlandung als Abbruch (⚠ Einsatzbereich vor Umsetzung belegen) |

## 7. X-15-Fakten (geprüft)

Stand 29.11.2026. Quellen per Abruf geprüft; ⚠ = nicht oder nur teilweise belegt. Hinweis: Entscheidung 5 (Abschnitt 6) nennt „nur in niedriger Höhe wirksam“. Belegt ist: Sitz ausgelegt bis Mach 4 / 120.000 ft (ca. 37 km), also deutlich unter 100 km.

| Fakt | Wert | Quelle (URL) |
|---|---|---|
| Schleudersitz | Ja; ausgelegt bis Mach 4 und 120.000 ft (ca. 37 km); nie im Programm benutzt. Konstrukteure sahen das Flugzeug selbst als beste Rettungskapsel | https://en.wikipedia.org/wiki/North_American_X-15 ; https://history.nasa.gov/hyperrev-x15/ch-2.html (Grenzen laut Suchtreffer; Seite selbst nicht abgerufen ⚠) |
| Druckanzug | Ja, Vollanzug (David Clark MC-2, später A/P22S-2), Stickstoff-Druck; NASA nennt „first practical full pressure suit“ | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf ; https://en.wikipedia.org/wiki/North_American_X-15 |
| Trägerflugzeuge | Zwei B-52: NB-52A (52-003, „The High and Mighty One“) und NB-52B (52-008, „The Challenger“, später „Balls 8“) | https://en.wikipedia.org/wiki/North_American_X-15 |
| Abwurf | ca. 45.000 ft (ca. 13,7 km), ab ca. 500 mph (ca. 800 km/h) | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf |
| Erster Gleitflug | 8.6.1959, Scott Crossfield | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf |
| Erster Motorflug | 17.9.1959, Scott Crossfield (ältere XLR-11) | https://en.wikipedia.org/wiki/North_American_X-15 (NASA-Faktenblatt nennt Datum nicht ⚠) |
| Flüge über 100 km | 2, beide Joseph A. Walker: Flug 90, 19.7.1963, 106,1 km (65,9 mi); Flug 91, 22.8.1963, 108,0 km (67,1 mi; 354.200 ft) | https://en.wikipedia.org/wiki/North_American_X-15 ; 354.200 ft am 22.8.1963 bestätigt: NASA-Faktenblatt (URL oben) |
| Flüge gesamt / gebaute Maschinen | 199 Flüge; 3 Flugzeuge; letzter Flug 24.10.1968 (W. Dana) | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf |
| Tödlicher Unfall | 15.11.1967, Maj. Michael J. Adams, siebter Flug, X-15-3 (Flug 191): Trudeln, nicht abfangbar im inversen Sturz wegen Fehler im adaptiven Flugregelsystem; Zelle zerbrach (ca. 60.000 ft) | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf ; https://en.wikipedia.org/wiki/North_American_X-15 |
| Crossfield-Landeunfall | 5.11.1959, X-15-2 (56-6671): Triebwerksbrand/Brennkammerexplosion beim Start, Notlandung auf Rosamond Dry Lake mit vollen Resttreibstoffen (ca. 1.000 lb Übergewicht), Rumpf brach hinter dem Cockpit; Ursachenangaben der Quellen weichen ab (Gewicht vs. zu schnelles Fahrwerk-Ausfahren) ⚠; Crossfield unverletzt | https://www.nasa.gov/image-article/x-15-accident/ ; https://www.aftc.af.mil/News/On-This-Day-in-Test-History/Article-Display-Test-History/Article/2372621/november-5-1959-test-pilot-scott-crossfield/ (nur über Suchzusammenfassung ⚠) |
| Landeplatz | Rogers Dry Lake bei Edwards AFB bei allen Flügen vorgesehen (Bugrad ohne Lenkung, Kufen) | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf |
| Notlandeseen | Mehrere vorab bestimmte Seen entlang der „High Range“; belegt: Mud Lake, Nev. (Notlandung McKay, 9.11.1962; Fahrwerk brach, Überschlag) und Rosamond Dry Lake (1959). Vollständige Liste nicht geprüft ⚠ | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf |
| Antriebsdauer | 80 bis 120 s (XLR-99: ca. 80 s mit Standard-Tankfüllung) | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf ; https://en.wikipedia.org/wiki/North_American_X-15 |
| Gesamtflugdauer | typisch 8 bis 12 min, Rest antriebslos, Gleitlandung mit ca. 200 mph | https://www.nasa.gov/centers/dryden/pdf/120306main_FS-052-DFRC.pdf |

## 8. Umsetzungsstand

Stand: 29.11.2026 · umgesetzt auf dem Zweig `phase-b2b3`. Die Spielstandversion (`Players`) ist 5; ältere Spielstände werden abgelehnt.

### 8.1 B2: Missionsvorlagen

- Daten: `data/gamedata/mission_templates.json` (13 Mercury-Vorlagen laut Abschnitt 2.5, dazu die X-15-Vorlagen, siehe 8.2). Lader und Prüfung in `src/game/mission_template.cpp/.h` (Namenslänge ≤ 24, Text ≤ 110 Zeichen, bekannter Basistyp, Dauerstufe nur bei Dauer-Missionen, Bonus nur bei geflogener Mission mit bekanntem Monat).
- Szenario: Feld `mission_templates` (`"all"` oder Liste von IDs) in der Szenariodatei; `historical_us` hat `"all"`, `classic` keine Vorlagen (Verhalten unverändert).
- Feld `MissionType.Template`: **0 = keine Vorlage**, sonst Position in der Datei + 1 (nicht −1, weil der Zugwechsel die Missionen mit `memset` auf 0 setzt). Der Missionsname wird in `AssignMissionName` (`start.cpp`) durch den Vorlagennamen ersetzt, damit Bericht, Historie und Museum ihn zeigen.
- Bedienung: Bildschirm „Future Missions“. Gibt es Vorlagen zum gewählten Missionstyp, steht oben rechts im Namensfeld `T: TEMPLATE`. Taste `T` (oder Klick auf den Hinweis) schaltet reihum durch die Vorlagen und wieder auf „keine“. Das Namensfeld zeigt dann Vorlagenname und `1961 MAY - FLOWN` bzw. `... - CANCELLED`; Klick auf das Namensfeld oder `?` öffnet ein Fenster mit dem Kurztext. Bei Dauer-Missionen setzt die Vorlage die Dauerstufe (MA-10: B). Pfeiltasten (anderer Missionstyp) oder Reset verwerfen die Wahl. Fehlende Hardware wird wie bisher in Planung und Montagehalle gemeldet.
- Bonus (Entscheidung 1): Flug ohne Fehlschlag (`MaxFail() == 1`) innerhalb ±6 Monaten um das Datum der Vorlage gibt einen kleinen Prestigebonus (bemannt 2, unbemannt/Tier 1), addiert in `Update_Prestige_Data`. Abgebrochene Vorlagen (Datum unbekannt) geben keinen Bonus.
- Krisensystem (2.6): `decisions.json`-Szenarien haben das optionale Feld `templates`; ein solches Szenario gilt nur für Flüge dieser Vorlage. Neu: `mr4_hatch` (Krise bei Schritt E, nur `US.MR4`, reine Textvariante). Das bestehende Szenario `ma6_heat_shield` bleibt für alle Flüge gültig (sonst würde sich das klassische Verhalten ändern).
- KI: kennt keine Vorlagen (`Template = 0`); nur der Autoplay-Testhaken (8.4) setzt sie.
- Abweichung: Der Text der Vorlagen MR-5/MR-6 enthält keine Besatzungsnamen und keine ⚠-Angaben (nur „cancelled“, wie belegt).

### 8.2 B3: X-15

- Katalog: `US.X15` (Rolle `spaceplane`, `launch_mode air_launch`, `consumed_on_flight false`, neues Feld `lifetime_flights` = 10, `abort_system ejection_seats`, Reichweite suborbital, ab Frühjahr 1959, Bilder `images/hw/us.x15/<art>.png` als Platzhalter, `anim_id C7` mit `anim_fallback C0`). Aufnahme in `historical_us` (Manned-Liste und Startwerte, Spielwerte nicht historisch). Nicht in `classic`.
- **Abweichung:** Die B-52 ist kein eigener Katalogeintrag. Das Trägerflugzeug gehört zum Programm X-15 (Kosten des Programms); ein zweiter Misc-Posten hätte die klassisch indizierten Listen der KI und Anzeigen verschoben. Ein Test für „Träger vorhanden“ entfällt damit.
- Missionstyp 62 `HIGH-ALTITUDE FLIGHT` steht in der neuen Datei `data/gamedata/mission_extra.json` (nicht in `mission.json`), weil die Golden-Tests über alle Einträge von `GetMissionData()` laufen. `GetMissionData()` liefert weiter die 62 klassischen Typen; `AllMissionData()` (und `GetMissionPlan`) enthält zusätzlich Typ 62. Dadurch sieht auch die KI nur die klassischen Typen. Enum `Mission_HighAltitude = 62`. Wählbar nur mit gestartetem, verfügbarem Programm mit `air_launch` (`MissionOffered`); Pfeiltasten springen von 56/57 auf 62.
- Schritte: `jAkDE!|` (Abwurf, Zündung/Steigflug, Gipfel, Wiedereintritt/Gleitflug, Landung). **Abweichung zu 3.3:** die Buchstaben sind `j` (Abwurf, `loc` 35) und `k` (Gipfel, `loc` 36), weil `h` und `i` im Abspielcode (`PlaySequence`, LM-Sonderfälle, Fehlergruppe `F034`) schon belegt sind. `S_Name` hat die Einträge `DROP FROM B-52` und `APEX`. Beim Flug mit Luftstart wird der Schritt `A` auf das Fluggerät gelegt (Klasse Kapsel), seine Clip-ID ist `R0` (Raketenstart als Platzhalter). Fehlergruppen `F400` (Zündung), `F403` (Wiedereintritt), `F404` (Landung), `F435` (Abwurf), `F436` (Gipfel) in `fails.json`; Clips fehlen, die Abspielroutine fällt auf den Standardclip zurück (Textkarte), Wiedereintritt/Landung nutzen die Kapselclips über `anim_fallback`. Der Schritt `D` gibt bei Typ 62 kein „Man in Space“.
- Abbruch (3.4/Entscheidung 5): `ejection_seats` wirken nur beim Zündungsschritt (niedrige Höhe, Basis 50 %, 25 % Verletzungsrisiko je Pilot). Beim Gipfel- und Wiedereintrittsschritt ist der Abbruch die Notlandung (`ABORT MISSION`, Basis `k` 40 %, `D` 10 %); beim Abwurf ist die Basis 80 % (`decisions.json`, `j`). Krisentexte `x15_drop`, `x15_engine`, `x15_apex`, `x15_reentry`.
- Luftstart ohne Rakete: `MissionType.AirLaunch`; `HasLaunchVehicle` ist wahr, wenn das Fluggerät zugewiesen ist. In der Montagehalle (Taste im Startrampen-Menü wie bisher) wird der VAB-Schirm für diese Mission übersprungen, das Fluggerät wird reserviert (Hilfetexte `i363` bereit, `i364` kein Fluggerät frei). `CapsuleEligibility`: Typ 62 fliegt nur ein Fluggerät mit `air_launch`, und ein solches fliegt nichts anderes.
- Wiederverwendung (3.5/Entscheidung 3): Neue Felder `Equipment.FlightsUsed` und `Maintenance`. Das Fluggerät wird beim Start nicht verbraucht (`ConsumedOnFlight`). Nach jedem Flug zählt `AirframeFlown` den Flug; nach 10 Flügen wird ein Fluggerät ausgemustert (`Num` − 1, Ersatz kauft man mit `unit_cost`); Teilfehlschlag sperrt es eine Runde (`Maintenance = 2`, sinkt in `UpdateHardTurn`); geht die Besatzung verloren (Schrittcode 3000–4999), wird das Fluggerät verbraucht. Anzeige `FLIGHTS LEFT n` im Planungsschirm bei Missionstyp 62 (statt im VAB, der übersprungen wird).
- Prestige (3.6/Entscheidung 4): Kategorie 28 „above 100 km“ (`Prestige_AboveHundredKm`), 6 Punkte nur für den ersten Flug (Add `[6,0,0,0]`), kein Meilenstein. `MAXIMUM_PRESTIGE_NUM` ist 29; angepasst sind `urast.json` (Prestige, PD), `AllotPrest` (drei Schleifen) und `Set_Goal`. Ausgelöst wird sie am Schritt `k`, wenn der Flug aus einer Vorlage mit `goal: above_100km` stammt: `US.X15_100KM` („X-15 FLIGHT 90“, Juli 1963, 106,1 km) und `US.X15_FLT91` (August 1963, 108,0 km). Beide Werte stehen in Abschnitt 7 (belegt); `US.X15_HIGH` ist ein Flug ohne Prestigeziel. Nicht angepasst (zählen weiter 28 Kategorien): Hall-of-Fame-/Intel-/Nachrichtenlisten (`place.cpp`, `intel.cpp`, `news_sup.cpp`, `endgame.cpp` Teile) – die neue Kategorie erscheint dort nicht.
- KI: kennt X-15 nicht; Typ 62 liegt außerhalb der klassischen Liste. Der Abbruch eines KI-Plans ohne Besatzung ist abgesichert.

### 8.3 Tests

`test/game/mission_template_test.cpp` (Laden, Prüfung, Angebot je Szenario, Dauerstufe, Bonusfenster ±6 Monate, Datumstext, Speichern/Laden) und `test/game/x15_test.cpp` (Katalog, Lebensdauer-Prüfung, Angebot nach Datum, Eignung, Luftstart ohne Rakete, Wiederverwendung/Lebensdauer/Verlust, Wartungssperre, Schrittkette und Fehlergruppen, Krisenklassen und Abbruch je Schritt, Prestige einmalig, Speichern/Laden). Angepasst: Versionsprüfung des Spielstands (5), Zählungen in `hardware_catalog_test.cpp`/`hardware_images_test.cpp`/`historical_test.cpp` (Testkopie der X-15 heißt dort jetzt `US.TEST_PLANE`). Golden-Dateien unverändert.

### 8.4 Autoplay

Testhaken `AutoplayHistoricalFlights` (`autoplay.cpp`, aufgerufen nach `AIMaster` in `game_main.cpp`): In Läufen mit Szenario `historical_us` bestückt er die USA (Mercury, X-15, Raketen, Astronauten), montiert und fliegt die Missionen der Runde (`AILaunch`, Luftstart eingeschlossen) und plant für die nächste Runde reihum einen X-15-Flug, einen suborbitalen und einen Orbitalflug mit Vorlage. `tools/autoplay.sh` meldet `NOHIST`, wenn ein historical_us-Lauf keinen Flug vom Typ 62 und keine Vorlagenplanung zeigt.

### 8.5 Offen / von Hand prüfen

- Auf dem Mac prüfen: Taste `T` im Planungsschirm (Lage von `T: TEMPLATE`, Namensfeld, Textfenster), Planung und „Assemble Hardware“ einer X-15-Mission (Hilfefenster, Pad-Menü), Krisenfenster bei X-15-Fehlern, Abspielen (Standardclip bei Abwurf/Gipfel), Missionsbericht und Museum bei Flügen ohne Rakete.
- Grafik/Clips der X-15 fehlen (Platzhalter), ebenso Clips für `F4xx`.
- Prestigekategorie 28 fehlt in Hall of Fame, Intel- und Nachrichtenlisten.
- Missionstyp 62 hat keinen Eintrag in `downgrades.json`; ein Typ-62-Plan ohne Besatzung wird abgebrochen statt herabgestuft.
