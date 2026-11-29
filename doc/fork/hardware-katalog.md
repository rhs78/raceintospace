# Hardware-Katalog – Spezifikation (Etappe 4)

Stand: 22.11.2026 · Grundlagen: `architektur.md` (Abschnitt 2.2), Analysebericht Hardware (Etappe 0),
`recherche-mercury.md` · Status: **freigegeben 22.11.2026** (alle Empfehlungen in Abschnitt 8 übernommen)

---

## 1. Ziel

Hardware und Programme werden **datengetrieben**. Statt vier fester Arrays mit je 7 Plätzen
(Sonden, Raketen, Kapseln/LM, Zusatzgeräte) beschreibt eine Katalogdatei beliebig viele Einträge
je Seite. Damit werden für Ausbaustufe 1 (Etappe 5) möglich:

- Raketen: Redstone, Jupiter-C/Juno I, Vanguard, Juno II, Thor-Able, Thor-Agena, Atlas (Mercury-Atlas), Atlas-Agena, Scout
- Satelliten/Sonden: Explorer, Vanguard, Pioneer, Ranger, Mariner
- Kapsel: Mercury mit realen Grenzen (z. B. Dauer), Grundlage für die nicht geflogenen Mercury-Missionen

**Nicht** Teil von Etappe 4: die historischen Inhalte selbst (Etappe 5), neue Grafiken, neue Missionstypen.

**Abnahmekriterium:** Nach Etappe 4 ist das Spiel im Szenario „Klassisch“ im Verhalten identisch
mit dem heutigen Stand – nachgewiesen durch die Tests aus Etappe 1 –, aber vollständig aus dem
Katalog gespeist. Ein zusätzlicher Testeintrag (z. B. eine fiktive 6. Rakete) muss sich
ohne Codeänderung erforschen, kaufen, zusammenbauen und starten lassen.

## 2. Ausgangslage (Kurzfassung)

| Problem | Wo |
|---|---|
| Identität = Arrayposition, abgeleitet aus `Equipment::ID[1]` | überall, ca. 40 Dateien |
| Raketen-Kodierung `Index+1`, `+4` für Booster | Missionen, Spielstand, Anzeigen |
| Sonden-Slot 4 = Docking-Modul | `vab.cpp`, `mc2.cpp` u. a. |
| Regeln fest im Code: Crewgröße, Missionseignung, LM-Paarung, Technologietransfer, Kicker | `hardware.cpp`, `crew.cpp`, `vab.cpp`, `rdplex.cpp`, `aipur.cpp` |
| genau 5 crewfähige Programme, an Raumhafengebäude und Prestigekategorien 13–17 gekoppelt | `port.cpp`, `ast*.cpp`, `prest.cpp` |
| Bild- und Animationsnamen aus Indexarithmetik (`rdfull.but.(plr*32+hw*8+unit)`, `Mev.Name` aus ID) | `place.cpp`, `mc2.cpp`, `seq.json`, `fseq.json`, `fails.json` |
| Bildschirme mit fester Zahl von Schaltflächen (5 Kapseln, 4 Kategorien) | `crew.cpp`, `rdplex.cpp`, `vab.cpp`, `ast4.cpp` |
| KI mit festen Indizes und Skripten | `aimis.cpp`, `aimast.cpp`, `aipur.cpp` |

## 3. Datenmodell

### 3.1 Katalogdatei `data/gamedata/hardware.json`

Ein Eintrag je Programm und Seite. Feldgruppen:

| Gruppe | Felder | Zweck |
|---|---|---|
| Identität | `id` (z. B. `"US.REDSTONE"`), `side` (`US`/`SV`), `category` (`probe`, `rocket`, `manned`, `misc`), `role`, `name`, `type_label` | stabile ID statt Arrayposition |
| Rolle | `role`: `orbital_probe`, `lunar_probe`, `interplanetary_probe`, `launcher`, `booster`, `capsule`, `minishuttle`, `lander`, `kicker`, `eva`, `docking_module`, `photo_recon` | ersetzt Indexabfragen im Code |
| Physik | `unit_weight`, `max_payload`, `crew`, `duration_level` (A–F), `reach` (`suborbital`, `orbital`, `translunar`, `interplanetary`) | Zusammenbau und Missionseignung |
| Fähigkeiten | `can_dock`, `direct_ascent`, `accepts_boosters`, `consumed_on_flight`, `compatible_landers`, `compatible_kickers`, `min_mission` | ersetzt Sonderregeln in `crew.cpp`, `vab.cpp` |
| Verfügbarkeit | `available_from` (Jahr/Saison), `requires` (Liste von IDs oder Meilensteinen), `obsolete_from` | historische Abfolge |
| Werte | `init_cost`, `unit_cost`, `rd_cost`, `base_safety`, `max_rd`, `max_safety`, `delay` | heute in `urast.json`/`hist.json` |
| Technologietransfer | `tech_transfer`: Liste `{from, factor}` | ersetzt handgeschriebene Formeln in `rdplex.cpp`/`aipur.cpp` |
| Prestige | `prestige_first` (Kategorie bei Erstflug, z. B. „One-Person“) | ersetzt `12 + Prog` |
| Darstellung | `anim_id` (2-stelliger Code für `seq.json`/`fseq.json`/`fails.json`, z. B. `"R0"`), `images` (Forschung, Start, VAB-Sprite, Missionsabzeichen-Basis, Geheimdienst), `help_id` | entkoppelt Grafik/Animation von der Position |
| KI | `ai_tier`, `ai_role_priority` | rollenbasierte KI |
| Klassisch | `legacy {cat, idx}` | Zuordnung zu den 21 Originaleinträgen (für Tests und vorhandene Grafiken) |

**Animationen und Grafiken:** Neue Einträge verweisen per `anim_id`/`images` auf vorhandene
Clips und Bilder (z. B. Redstone nutzt vorerst die Atlas-Clips). Eigene Clips/Bilder können später
über den Custom-Ordner oder neue Einträge in `seq.json` ergänzt werden.

**Beispiel** (Werte nur zur Veranschaulichung, die echten Werte folgen in Etappe 5):

```json
{
  "id": "US.REDSTONE",
  "side": "US",
  "category": "rocket",
  "role": "launcher",
  "name": "REDSTONE",
  "reach": "suborbital",
  "max_payload": 500,
  "accepts_boosters": false,
  "available_from": { "year": 55, "season": 0 },
  "requires": [],
  "init_cost": 12, "unit_cost": 2, "rd_cost": 1,
  "base_safety": 40, "max_rd": 85, "max_safety": 95,
  "tech_transfer": [],
  "anim_id": "R0",
  "images": { "rd": "rd/rdfull.but.0.png", "liftoff": "liftoff.abz.USR0.png" }
}
```

### 3.2 Szenarien `data/gamedata/scenarios/*.json`

Ein Szenario legt fest, welche Katalogeinträge im Spiel sind, und enthält Start- und
Endjahr sowie den Startzustand (bisher `urast.json`/`hist.json`).

| Szenario | Inhalt |
|---|---|
| `classic.json` | die 21 Originaleinträge je Seite, Start 1957 – entspricht dem heutigen Spiel |
| `historical.json` | ab Etappe 5: reale US-Programme 1955–1963, UdSSR vorerst klassisch |

Auswahl beim Spielstart (Einstellungsbildschirm), neben dem Startjahr.

### 3.3 Spielzustand

- `Equipment` je Spieler als **dynamische Liste** statt `Probe[7]`, `Rocket[7]`, `Manned[7]`, `Misc[7]`;
  jedes Element trägt seinen Katalogindex.
- Alle Tabellen, die heute an den Arrays hängen (`Buy`, `Spend`, `IntelHardwareTable`, Crew-Tabellen),
  werden über den Katalogindex adressiert.
- Missionen speichern Katalogindizes je Slot (`Capsule`, `Kicker`, `LM`, `Probe`, `DockingModule`,
  `Launcher`) und einen getrennten Booster-Schalter – keine `+1`/`+4`/„4 = DM“-Kodierungen mehr.
- Astronautenprogramme: jedes Katalogelement mit `crew > 0` ist ein Programm; Crews werden
  je Programm gespeichert (nicht mehr fest 5).
- Spielstandversion wird erhöht; alte Spielstände werden nicht übernommen (Entscheidung vom 21.11.2026).

### 3.4 Sitzplatz- und Größengrenzen

- Missionsschritte (`Mev.Name`) werden aus Schrittbuchstabe + Seite + `anim_id` gebildet –
  Animationsschlüssel bleiben dadurch kompatibel.
- Crewgröße pro Programm bis 7 (für spätere Stationen), Anzahl Programme pro Seite unbegrenzt.

## 4. Benutzeroberfläche

Bildschirme mit fester Schaltflächenzahl erhalten eine **Blätterfunktion** im vorhandenen Stil
(Pfeile wie in den Forschungs- und Kaufbildschirmen):

| Bildschirm | Änderung |
|---|---|
| Forschung / Kauf (`rdplex.cpp`) | vor/zurück über alle Einträge der Kategorie (heute schon vorhanden, aber mit festen Grenzen) |
| Zusammenbau VAB/VIB (`vab.cpp`) | Liste der Nutzlastkombinationen ohne 7er-Grenze, Raketenwahl mit Blättern |
| Kapselwahl bei Missionsplanung (`crew.cpp`) | Liste statt 5 fester Schaltflächen, gefiltert nach Missionseignung |
| Astronautenkomplex (`ast*.cpp`) | Programmliste mit Blättern |
| Raumhafen (`port.cpp`) | die bisherigen 5 Programmgebäude bleiben für die ersten 5 Programme; weitere über eine Liste im Astronautenkomplex |
| Hardware-Historie, Museum, Geheimdienst | Einträge ohne Grafik zeigen eine Ersatzgrafik |

Größere grafische Überarbeitungen der Bildschirme folgen erst mit Etappe 7.

## 5. Umsetzungsschritte

Jeder Schritt endet mit grünem Build, allen Tests und einem spielbaren Stand.

| Schritt | Inhalt | Aufwand |
|---|---|---|
| 4a | **Katalog lesen, nur beschreibend:** `hardware.json` mit den 21 Originaleinträgen je Seite, Loader, Tests „Katalog = heutige Werte“; Code liest Namen, Typtexte, Crewgröße, Hilfe-IDs und Bildnamen aus dem Katalog | M |
| 4b | **Regeln in Daten:** `HardwareType`, `CrewSize`, Missionseignung (`crew.cpp`), LM-/Kicker-Paarung (`vab.cpp`), Technologietransfer (eine Funktion statt zwei Kopien), Prestige-Zuordnung, Namensvergleiche (`"DO"`, Mondläufer) | M–L |
| 4c | **Dynamischer Spielzustand:** Listen statt Arrays, Spielstandversion, Startzustand aus Szenario statt `urast.json`/`hist.json`-Abschnitten | L |
| 4d | **Missionen auf Katalogindizes:** `MissionType.Hard[]`, `PastInfo`, alle Dekodierstellen (über die Hilfsfunktionen aus Etappe 1) | L |
| 4e | **Programme und Crews dynamisch, Blätter-UI** in Forschung, Kauf, VAB, Kapselwahl, Astronautenkomplex | L |
| 4f | **KI rollenbasiert, Szenario-Auswahl, Ersatzgrafiken**; Abschlusstest mit fiktivem Zusatzeintrag | M |

### Stand Schritt 4b (umgesetzt)

Regeln stehen jetzt im Katalog (`data/gamedata/hardware.json`), der Code liest sie:

| Feld | Bedeutung | ersetzt |
|---|---|---|
| `tech_transfer.gradual` | `base` + Liste `steps` (`set`/`max`/`cap`, je mit `from`, `above`, `offset`, `divisor`, optional `greater_than`, `compare_divisor`, `compare_precision`) + `overrides` (Regeln `{when, safety}`) | Formeln in `rdplex.cpp` (`ApplyTechTransfer`) |
| `tech_transfer.threshold` | KI: Regeln `{when: [[ids]...], at_least (75), safety}`, letzte zutreffende gewinnt | Kopie in `aipur.cpp` (`GenPur`) |
| `max_future_duration`, `max_plan_days`, `max_min_equipment`, `soyuz_ll` (+ `reach`, `can_dock`, `direct_ascent`) | Missionseignung von Kapseln | `CapsuleEligibility` / `crew.cpp` |
| `compatible_landers`, `lander_needs_docking_module`, `compatible_kickers`, `kickers_with_capsule` (VAB-Code 0x81), `kickers_second_pad` (0x89), `probe_kicker` | Kapsel-Lander-Kicker-Paarung | `vab.cpp` (`BuildVAB`, `LMAdd`) |
| `prestige_first` | Prestigekategorie des Erstflugs | `Set_Goal(12 + Prog)` in `prest.cpp` |

Eine Funktion `ApplyTechTransfer(plr, category, unit, mode)` (`hardware.cpp`) wertet `tech_transfer` aus
(Modus `Gradual` für Spieler, `Threshold` für die KI). Beschlossene Verhaltensänderung: die beiden
Kapsel-Auswahlbildschirme (unbemannt/bemannt) verwenden dieselbe, großzügigere Regel (Einmann-Kapsel
bis Missionsdauerstufe 2 des Plans, XMS-2/Lapot bis Dauerstufe 4). Missionsbezogene Sonderfälle
(Mission 52 und EOR-Mondlandung: nur Kicker B) bleiben im Code.

Agenten-Aufteilung: 4a und die Tests zuerst (ein Agent), danach 4b–4e nacheinander (sie berühren
dieselben Dateien), 4f kann teilweise parallel zu 4e laufen. Prüfung und Zusammenführung jeweils durch mich.

### Stand Schritt 4c (umgesetzt)

**Spielzustand:** `BuzzData::Probe/Rocket/Manned/Misc` sind `std::vector<Equipment>` (Indexschreibweise
und klassische Reihenfolge unverändert). `Equipment::CatalogIndex` verweist in `hardware.json`;
Seite und Identität (`CatalogEntryForEquipment`, `SafetyOf`, Technologietransfer, `HardwareType`,
`CrewSize`) werden darüber aufgelöst, nicht mehr über `ID[1]`. `Buy`, `IntelHardwareTable`, `Crew` und
`CrewCount` werden mit `SizeHardwareTables()` passend zu den Listen dimensioniert (Crew-Zeilen:
Anzahl der Kapsel-/Minishuttle-Programme + 1). `HardwareCount(plr, kategorie)` liefert die Listenlänge.
`Players` hat keine Prüfsumme und keine Größen-Assertions mehr; Spielstandversion 3, ältere Stände
werden mit der Meldung „SAVE VERSION NOT SUPPORTED“ abgelehnt (der laufende Spielstand bleibt
unverändert). Die Rückgängig-Funktion in `rdplex.cpp` serialisiert den Zustand als JSON
(`WriteUndoFile`/`ReadUndoFile` in `state_utils.cpp`). `BuzzData::ObjectsInOrbit` (Liste von
`OrbitalObject`) ist angelegt und wird gespeichert, aber noch nicht verwendet.

**Szenarien:** `data/gamedata/scenarios/classic.json` (Katalog-IDs je Seite und Kategorie in Reihenfolge,
Start-/Endjahr, Startwerte `basic` und `historical` je Programm, Zufallsmodell als Regeln nach Rolle und
Ordnungszahl). `test_extra.json` (versteckt, `extends: CLASSIC`) hängt je eine Testrakete und Testsonde
(`*.TEST_ROCKET`, `*.TEST_PROBE`, im Katalog mit `test_only`) an die Listenenden. Der Startzustand entsteht
aus `urast.json` (nur noch Nicht-Hardware) plus Szenario (`BuildStartState`, `scenario.cpp`); `hist.json`
entfällt. Das Zufallsmodell (`RandomizeEq`) wertet die Regeln des Szenarios aus und erzeugt für denselben
Zufallsstartwert dieselben Werte wie vorher. Im Einstellungsbildschirm zeigt die vierte Schaltfläche der
mittleren Spalte jetzt drei Zeilen: Startjahr, Sandbox, Szenario (Taste `C`; es ist nur CLASSIC wählbar).

**Katalog-Erweiterungen (nur Prüfung):** `launch_mode`, `consumed_on_flight`, Rollen `spaceplane`/`lab_module`/
`station`, `probe_type`, `targets`, `satellite_purpose`, `compatible_labs`; `legacy` ist optional (neue
Programme haben keine Originalposition). `kicker_on_part` (`all` oder `second_pad`) ersetzt die in `LMAdd`
aus `lander_needs_docking_module` abgeleitete Kickerregel (Verhalten gleich). `researchable: false` markiert
die Programme, die Forschung/Kauf nicht anbieten (Fotoaufklärung, US-Kicker C); die Pfeiltasten dort
blättern über die tatsächlichen Listen (`CycleResearchableUnit`).

**Sonstiges:** Fehler in `mis_c.cpp` behoben (Fotoaufklärung wurde als Mondlander angezeigt). Das
E-Mail-Spiel ist im Hauptmenü ausgegraut (`PBEM_MENU_ENABLED` in `place.cpp`, Code bleibt).

**Noch positionsabhängig (für 4d/4e):** Missionen (`MissionType.Hard[]`, Raketenkodierung, `4` = Andockmodul),
VAB-Auswahl und Fahrzeugwahl, `CapsuleEligibility`/`crew.cpp` (Programme 0–4), Astronauten-/Crew-Zuordnung
(`Crew[program]`, `ASTRONAUT_POOLS`), Intel-Auswahl (`HarIntel`: 7 Plätze je Kategorie), KI (`aipur.cpp`,
`aimast.cpp`, `aimis.cpp`), Prestige-Tabellen (`PrestigeTable[kategorie][einheit]`), Museum/Rekorde und alle
Stellen mit `MISC_HW_*`, `ROCKET_HW_*` usw. als feste Positionen.

### Stand Schritt 4e (umgesetzt)

**Bemannte Programme beliebig lang:** Die Crew-Tabellen (`Crew`, `CrewCount`) sind nach Programmnummer
(Position in `Manned` + 1) indiziert und reichen bis zum letzten bemannten Programm der Liste
(`CrewRowCount`); Landefähren haben leere Zeilen. `CrewedPrograms(plr)` liefert die Listenpositionen der
Kapseln/Minishuttles/Raumflugzeuge, `IsProgramNumber` prüft eine Programmnummer, `ProgramTemplate(plr, nr)`
liefert das klassische Muster (1–5) gleicher Besatzungsstärke für Texte und Positionsbelegung.
`ProgramByRole(plr, rolle)` ersetzt feste `MISC_HW_*`/`PROBE_HW_*`/`ROCKET_HW_BOOSTERS`-Zugriffe für
Andockmodul, EVA-Anzüge, Fotoaufklärung, Sonden und Booster (fehlt das Programm, kommt ein „nicht
begonnen“-Platzhalter).

**Bildschirme:** `CapsuleEligibility` liefert einen `vector<bool>` über die ganze `Manned`-Liste. Fahrzeugwahl
(`HardRequest`/`SecondHard`, jetzt eine gemeinsame Funktion in `crew.cpp`) und Astronauten-Standortwahl
(`ast2.cpp`, Limbo) blättern mit `ProgramPager` fünf Programme je Seite; die Blätterknöpfe erscheinen nur,
wenn mehr bemannte Programme als Knöpfe existieren (klassisch unverändert). Programmbildschirm (`ast4.cpp`):
Sitzplätze, Texte und Bild kommen aus Besatzungsstärke bzw. Katalog (`images.aprog`). Einkauf und F&E
blättern wie bisher über die echten Listen (`BuyUnit` ohne Positionsprüfungen), `FixPrograms` durchläuft
alle Listen. Missionsabzeichen (`PatchMe`) und Missionschronik-Bilder verwenden `patch_base`/`mhist` des
Katalogs. Rekorde (Raumschiff-Prestige, EVA-Position) arbeiten über die Listen.

**KI/Autoplay:** `TransAstro`/`DumpAstro` und die Crew-Zuteilung der KI richten sich nach Besatzungsstärke
und Muster. Im Autoplay von `test_extra` setzt `AutoplayTestProgram` abwechselnd die Testkapsel an die
Stelle einer klassischen Kapsel gleicher Besatzungsstärke (`tools/autoplay.sh` verlangt jetzt Rakete, Sonde
und Kapsel des Tests). Die Testkapseln (`US.TEST_CAPSULE`, `SV.TEST_CAPSULE`, `test_only`, Kopie von
Mercury/Wostok ohne Technologietransfer und Erstflug-Prestige) stehen am Listenende von `test_extra`.

**Spielstand:** Format unverändert (Version 3); die Plausibilitätsgrenze für Programmnummern ist
`MAX_PROGRAM_NUMBER`, `ValidateHardwareState` prüft Zuordnungen und Missionen gegen die Listenlänge.

**Weiterhin positionsabhängig:** Hafenbild (`port.cpp`, nur die fünf klassischen Programme),
Hardware-Prestige und -Statistik (`hardef.cpp`) und Intel-Diagramm (`HarIntel`/`IInfo`: 7 Plätze je
Kategorie, Zusatzprogramme werden übersprungen), Rekorde je Besatzungsgröße (Fälle 14–17), Hilfewarnungen
in `rdplex.cpp`, Kickerpaarung (`MISC_HW_KICKER_*` in `vab.cpp`), Landefähren (`MANNED_HW_*_MODULE`), die
Strategien der KI (`aimast.cpp`, `aimis.cpp`, `aipur.cpp`: kaufen und planen nur klassische Programme) sowie
Zufallsereignisse in `news_suq.cpp`. Klassische Programme behalten ihre Positionen; angehängte Einträge
stören sie nicht.

### Stand Schritt 4f (umgesetzt)

**Grafikanbindung:** Alle Bildarten (`rd`, `liftoff`, `vab`, `aprog`, `patch`, `mhist`, `intel`) werden über
Dateinamen aus dem Katalog geladen, fehlende Dateien durch Platzhalter ersetzt, `name@4x.png` wird vorgemerkt
(Einzelheiten und Namensschema: `grafik-anbindung.md`, Abschnitt „Umsetzungsstand“). Die Montagehalle hängt
Bilder neuer Hardware unter den Sprite-Bogen (Kennung ab 28). `anim_fallback` nennt die Videokennung, deren
Clips gelten, bis eigene Clips in `seq.json`/`fseq.json` stehen.

**KI:** `GenPur` und `RDafford` (`aipur.cpp`) kaufen und erforschen zusätzlich die „Zwillinge“ des
klassischen Programms (`AiExtraTwins`: Programme ohne klassischen Platz mit gleicher Rolle und Besatzungsstärke;
nur das erste klassische Programm dieser Art hat Zwillinge). Das klassische Szenario hat keine Zwillinge und
verhält sich unverändert. Die Zufallsereignisse in `news_suq.cpp` (Sicherheitsverlust der Rakete, Sonden,
Lieferverzug) laufen über Rollen bzw. die ganze Liste.

**Weiterhin positionsabhängig:** Hafenbild (`port.cpp`), Prestige-Auswertung der Hardware-Statistik
(`hardef.cpp`, größenunabhängig, Zusatzprogramme ohne eigene Zeile), Intel-Auswahl (`HarIntel`: 7 Plätze je
Kategorie), Strategieentscheidungen in `aimast.cpp`/`aimis.cpp` über klassische Positionen.

## 6. Tests

- **Goldene Tests:** Für das Szenario „Klassisch“ liefern alle bisherigen Funktionen
  (`HardwareType`, `CrewSize`, VAB-Kombinationen je Mission, Kosten, Technologietransfer,
  Crewgrößen, Prestige-Zuordnung) dieselben Ergebnisse wie vor dem Umbau.
  Referenzwerte werden **vor** Schritt 4b aus dem heutigen Code erzeugt.
- **Katalogtests:** Pflichtfelder, eindeutige IDs, gültige Verweise (`requires`, `compatible_*`, `anim_id`).
- **Erweiterungstest:** fiktive Zusatzrakete und Zusatzsonde im Testszenario – Erforschung, Kauf,
  Zusammenbau, Missionsablauf mit Animation über `anim_id`.
- **Spielstand:** Speichern/Laden mit mehr als 7 Einträgen je Kategorie.
- Auf dem Mac durch Sie: ein klassisches Spiel über mehrere Jahre, Vergleich mit dem Original.

## 7. Risiken

| Risiko | Gegenmaßnahme |
|---|---|
| Animations- und Fehlerschlüssel hängen an der ID | `anim_id` im Katalog, Schlüsselbildung unverändert |
| Viele Stellen lesen Arrays direkt (ca. 40 Dateien) | Zugriff nur noch über Hilfsfunktionen; Schritt 4c erst nach 4a/4b |
| KI verhält sich anders | goldene Tests für KI-Kaufentscheidungen im klassischen Szenario; neue Einträge zunächst nur für Spieler |
| Bildschirme mit fester Geometrie | Blättern statt Umgestalten; Neugestaltung erst Etappe 7 |
| PBEM (E-Mail-Spiel) | Datenformat ändert sich ohnehin; nach Etappe 4 testen oder als nicht unterstützt kennzeichnen |
| Spielgewichte (Gewicht/Nutzlast) sind abstrakte Einheiten, nicht kg | Umrechnung für reale Werte in Etappe 5 festlegen (Vorschlag dort) |

Gesamtaufwand: groß – der umfangreichste Umbau des Projekts.

## 8. Entscheidungen (22.11.2026: jeweils Empfehlung übernommen)

1. **Szenario-Konzept** „Klassisch“ / „Historisch“, unabhängig vom Startjahr wählbar – *Empfehlung: ja.*
   Alternative: Startjahr 1955/56 bedeutet automatisch historische Hardware.
2. **Fiktive Original-Programme** (Nova, XMS-2-Minishuttle, Jupiter-Kapsel, Kicker A–C) im historischen
   Szenario weglassen und durch reale ersetzen (Saturn IB/V, Agena, Centaur usw. in späteren Ausbaustufen) –
   *Empfehlung: ja, im klassischen Szenario bleiben sie.*
3. **UdSSR in Ausbaustufe 1** mit klassischer Hardware – *Empfehlung: ja* (bereits so geplant).
4. **Blätter-UI** im Originalstil jetzt, Neugestaltung erst mit Etappe 7 – *Empfehlung: ja.*
5. **PBEM** (E-Mail-Spiel) nach dem Umbau weiter unterstützen oder deaktivieren?
   *Empfehlung: vorerst deaktivieren*, spart Test- und Anpassungsaufwand.

---

## 9. Spezifikation Schritt 4c (22.11.2026)

Ziel: Der Spielzustand hält Hardware in **dynamischen Listen**, der Startzustand kommt aus
einem **Szenario**. Das klassische Szenario verhält sich identisch zum heutigen Stand
(alle goldenen Tests grün). Das historische Szenario wird erst mit 4d–4f und Etappe 5 spielbar.

### 9.1 Spielzustand

- `Probe[7]`, `Rocket[7]`, `Manned[7]`, `Misc[7]` werden `std::vector<Equipment>`; die
  Indexschreibweise im Code bleibt dadurch gültig. Reihenfolge im klassischen Szenario = heutige Reihenfolge.
- `Equipment` erhält `CatalogIndex` (Index in `hardware.json`); Seite und Identität werden
  nicht mehr aus `ID[1]` abgeleitet. `SafetyOf` u. a. arbeiten über den Katalogindex.
- An die Arrays gebundene Tabellen (`Buy`, `IntelHardwareTable`, Crew-Tabellen) werden passend dynamisch.
- `Players` ist danach kein fester Speicherblock mehr: `Checksum == sizeof(Players)`,
  die `BOOST_STATIC_ASSERT`s auf Strukturgrößen und die Rohkopien (`fwrite/fread` von `Data`
  für die Rückgängig-Funktion in `rdplex.cpp`) werden durch eine Formatversion bzw.
  Serialisierung ersetzt.
- Spielstandversion wird erhöht; alte Spielstände werden nicht geladen.
- Vorbereitet, aber noch ohne Spielmechanik: Liste „Objekte im Orbit“ (für Stationen, Etappe 10).

### 9.2 Szenarien

- `data/gamedata/scenarios/classic.json`: Katalog-IDs je Seite in Reihenfolge, Start/Ende,
  Startwerte je Modell (Basis, historisch, zufällig) aus den heutigen `urast.json`/`hist.json`.
  Das Zufallsmodell (`randomize.cpp`) arbeitet über Rollen statt fester Indizes.
- `scenarios/test_extra.json` (nur Tests): klassisch plus je eine zusätzliche Rakete und Sonde
  am Listenende.
- Auswahl im Einstellungsbildschirm (Feld wie Startjahr/Sandbox); vorerst nur „Classic“ wählbar.

### 9.3 Katalog-Schema-Erweiterungen (nur Datenstruktur und Prüfung)

`launch_mode` (`rocket`/`air_launch`), `consumed_on_flight`, Rollen `spaceplane`, `lab_module`,
`station`, Sondenfelder `probe_type`, `targets`, `satellite_purpose`, `compatible_labs`
(siehe `inhaltsplan.md`, Abschnitt 2).

### 9.4 Offene Punkte aus 4b (entschieden)

| Frage | Entscheidung |
|---|---|
| Kicker-Listen `kickers_with_capsule`, `kickers_second_pad` | bleiben bis 4d; dort aus den Missionsanforderungen abgeleitet |
| abgeleitete Kicker-Regel in `LMAdd` | wird explizites Feld (`kicker_on_part`) |
| `SafetyOf` über `legacy`-Index | 4c stellt auf Katalogindex um |
| Feldnamen | bleiben |

### 9.5 Weitere Punkte in 4c

- Alter Fehler: Missionsanzeige hält das Fotoaufklärungs-Gerät für einen Mondlander (`mis_c.cpp`) – beheben.
- E-Mail-Spiel (PBEM) im Menü deaktivieren (Entscheidung 5).

### 9.6 Abnahme

Goldene Tests unverändert grün; Speichern/Laden mit mehr als 7 Einträgen je Kategorie;
Testszenario mit Zusatzrakete lädt, und die Zusatzrakete ist in Forschung/Kauf auswählbar
(Montage und Flug folgen mit 4d).
