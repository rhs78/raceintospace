# Recherche: Nachrichten und Ereignisse 1955-1963 (Space Race, USA/UdSSR)

Zweck: Datenbasis für historische Nachrichten/Events im Fork. Keine Änderung am Spielcode.
Stand der Recherche: Datumsangaben gegen en.wikipedia.org bzw. nasa.gov / history.nasa.gov geprüft (WebFetch/WebSearch). Direkte NSSDCA-Seiten (nssdc.gsfc.nasa.gov/nmc/...) lieferten nur Fehlerseiten und wurden nicht verwendet.
Legende: ohne Marker = Datum in der genannten Quelle bestätigt. ⚠ = unsicher/widersprüchlich, Grund in der Zeile. Zeitangaben UTC, wenn nicht anders vermerkt (Starts nahe Mitternacht: Ortszeit kann ein anderes Datum ergeben).

## 1. Wie das Spiel Nachrichten nutzt (Kurzfassung)

1. `data/gamedata/news.json` enthält `us_news` (124 Einträge), `sov_news` (83) sowie Texte für Astronauten-/Kosmonautennachrichten und Rücktrittsgründe.
2. `us_news`/`sov_news` sind generische Weltnachrichten ("ALSO IN THE NEWS"): Sport, Unglücke, Politik (z. B. Civil Rights Act 1957). Sie beginnen 1957; Raumfahrt-Ereignisse kommen dort nicht vor.
3. `src/game/news.cpp`: Auswahl per Jahresindex, 6 US-Meldungen/Jahr (3 je Saison) bzw. 4 sowjetische/Jahr (2 je Saison), Zufall innerhalb der Saison; Index wird bei Überlauf geklemmt (Warnung im Log).
4. `data/gamedata/event.json` (`us_event`/`sov_event`, je 117 Einträge, Feld `color` 0/1/2 = neutral/positiv/negativ) sind die Zufallsereignisse mit Spielwirkung.
5. Wirkungstypen in event.json: R&D-Änderung, Budget (+/- M.B.), Sicherheitsfaktor einzelner Hardware (`e`-Platzhalter), Sperre von Startanlagen/Missionen, Astronautentod/-verletzung/-rücktritt, Prestige-/Moraleffekte.
6. Platzhalter im Text (`m`, `g`, `e`, `f`, `j`, `a`, `c`, `b`, `h`) werden zur Laufzeit durch Namen/Zahlen ersetzt; `x` markiert Zeilenanfang/-ende.
7. Die Ereignisse sind nicht an Kalenderdaten gebunden, es gibt keine historischen Skripteinträge mit festem Datum.
8. Konsequenz für den Fork: Historische Meldungen brauchen entweder eine neue Struktur (Jahr/Saison-Zuordnung) oder ersetzen Einträge im Jahrespool.
9. Jahresabdeckung des Spiels: Start 1957 (klassisch), also sind 1955/56 nur als Hintergrund/Intro nutzbar.
10. Quartalsgranularität des Spiels (Saison = Halbjahr): mehrere Ereignisse desselben Halbjahrs müssen zusammengefasst werden.

## 2. Ereignistabellen

Spalte "Seite": US / UdSSR / Politik. Spielwirkung ist ein Vorschlag (Prestige = Prestigepunkte, Budget = Haushaltsänderung, Moral = Astronautenmoral, Sicherheit = Sicherheitsfaktor einer Hardware).

### 1955

| Datum | Ereignis | Seite | Spielwirkung (Vorschlag) | Quelle | Nachrichtentext-Entwurf (EN) |
|---|---|---|---|---|---|
| 29.07.1955 | USA kündigen den Start kleiner Erdsatelliten im Internationalen Geophysikalischen Jahr an | US | keine (Intro/Hintergrund) | https://en.wikipedia.org/wiki/Space_Race | The White House announces plans to orbit small satellites during the Geophysical Year. The race for space has begun. |
| 02.08.1955 | Leonid Sedov kündigt an, die UdSSR werde in naher Zukunft einen Satelliten starten | UdSSR | keine | https://en.wikipedia.org/wiki/Space_Race | A Soviet scientist says Moscow will launch a satellite soon. Washington takes note. |
| 30.08.1955 | Korolev erreicht die Genehmigung einer Kommission der Akademie der Wissenschaften für den ersten Satelliten | UdSSR | keine | https://en.wikipedia.org/wiki/Space_Race | The Soviet Academy of Sciences backs a satellite commission led by chief designer Korolev. |
| August 1955 ⚠ | Komitee des Verteidigungsministeriums wählt den Vorschlag der Navy (Vanguard); Tagesdatum nur als "August 1955" belegt | US | keine | https://en.wikipedia.org/wiki/Project_Vanguard | The Navy's Vanguard proposal is chosen for America's first satellite. |

### 1956

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 20.09.1956 | Jupiter-C erreicht als erste Rakete die Exosphäre (suborbitaler Test, Army) | US | keine / kleiner R&D-Bonus | https://en.wikipedia.org/wiki/Timeline_of_space_exploration | An Army Jupiter-C rocket climbs into the upper atmosphere. Engineers say it could reach orbit with one more stage. |

### 1957

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 04.10.1957 | Sputnik 1 (Start 19:28 UTC, Baikonur); Sendungen enden 26.10.1957, Verglühen 04.01.1958 | UdSSR | Prestige UdSSR hoch (Spielstart-Szenario); US: Budgetdruck | https://en.wikipedia.org/wiki/Sputnik_1 | Moscow launches the first artificial moon. Beeps from orbit are heard around the world. |
| 03.11.1957 | Sputnik 2 mit der Hündin Laika (Start 02:30 UTC); Verglühen 14.04.1958 | UdSSR | Prestige UdSSR; US-Budget +kleiner Schub | https://en.wikipedia.org/wiki/Sputnik_2 | A second Soviet satellite carries a dog into orbit. The first living traveler in space. |
| 06.12.1957 | Vanguard TV-3 verliert 2 s nach dem Abheben den Schub, fällt auf die Rampe zurück; Presse: "Flopnik", "Kaputnik" | US | Prestige US niedrig; Moral | https://en.wikipedia.org/wiki/Vanguard_TV-3 | The Vanguard rocket sinks back onto the pad in flames. Newspapers call it Flopnik. |

### 1958

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 07.02.1958 | Präsident Eisenhower gründet ARPA (Reaktion auf Sputnik) | US | Budget/R&D klein positiv | https://en.wikipedia.org/wiki/DARPA | The President creates a new Advanced Research Projects Agency to catch up in space. |
| 05.02.1958 | Vanguard TV-3 Backup scheitert (Kontrollfehler, Zerfall nach 55 s) | US | Prestige US leicht negativ; Sicherheit Träger | https://en.wikipedia.org/wiki/Project_Vanguard | A second Vanguard breaks apart in flight. Navy officials promise another try. |
| 31.01.1958 (EST) / 01.02.1958 UTC | Explorer 1 (Juno I/Army) erster US-Satellit; entdeckt Van-Allen-Gürtel; Betrieb bis 23.05.1958 | US | Prestige US +; R&D | https://en.wikipedia.org/wiki/Explorer_1 | America is in orbit. Explorer 1 reaches space and finds a belt of radiation around the Earth. |
| 17.03.1958 | Vanguard 1 erreicht die Umlaufbahn (zweiter US-Satellit, erster mit Solarzellen) | US | Prestige US + | https://en.wikipedia.org/wiki/Project_Vanguard | The Navy finally orbits a satellite, the small Vanguard 1. Solar cells keep it alive. |
| 15.05.1958 | Sputnik 3 (1.327 kg) erreicht die Bahn; erster Versuch am 27.04.1958 scheiterte | UdSSR | Prestige UdSSR + | https://en.wikipedia.org/wiki/Sputnik_3 | A 1.3-ton Soviet laboratory satellite circles the Earth. Washington is stunned by its size. |
| 29.07.1958 | Eisenhower unterzeichnet den National Aeronautics and Space Act (Gründung NASA) | US | Budget +; Struktur | https://en.wikipedia.org/wiki/NASA | The President signs the Space Act. A civilian agency will lead America's space effort. |
| 01.10.1958 | NASA nimmt den Betrieb auf (Nachfolgerin der NACA) | US | Budget + (Programmstart) | https://en.wikipedia.org/wiki/NASA | NASA opens its doors today. Its first goal is to put an American into space. |
| 07.10.1958 | NASA genehmigt das erste bemannte Raumfahrtprogramm ("man-in-space program"); Space Task Group 05.11.1958 | US | Programmfreischaltung bemannt | https://www.nasa.gov/history/65-years-ago-nasa-formally-establishes-the-space-task-group/ | NASA approves its first program to send a man into space. A task group is formed in Virginia. |
| 26.11.1958 | Programm erhält offiziell den Namen "Project Mercury" (Quellen nennen auch 17.12. für die öffentliche Ankündigung) ⚠ | US | keine | https://history.nasa.gov/Timeline/1958.html | The manned space program gets a name: Project Mercury. |

### 1959

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 02.01.1959 | Luna 1 gestartet (16:41 UTC); passiert den Mond am 04.01. in ca. 6.000 km, verfehlt ihn, erster Körper in solarer Umlaufbahn | UdSSR | Prestige UdSSR + | https://en.wikipedia.org/wiki/Luna_1 | A Soviet probe flies past the Moon and enters orbit around the Sun. It is the first man-made planet. |
| 17.02.1959 | Vanguard 2 (erster Wettersatellit) | US | Prestige klein + | https://en.wikipedia.org/wiki/Timeline_of_space_exploration | Vanguard 2 carries instruments to photograph the clouds. Weather forecasting may never be the same. |
| 03.03.1959 | Pioneer 4 (Start 05:10 UTC), Mondvorbeiflug 04.03. in ca. 59.000 km, erste US-Sonde mit Fluchtgeschwindigkeit | US | Prestige klein + | https://en.wikipedia.org/wiki/Pioneer_4 | An American probe escapes Earth's gravity and passes the Moon. It misses by thousands of miles. |
| 09.04.1959 | NASA stellt die Mercury Seven vor (aus 508 Testpiloten-Akten, 110 geeignet, 32 verbleibend, 7 gewählt) | US | Astronauten-Pool +; Moral + | https://en.wikipedia.org/wiki/Mercury_Seven | Seven test pilots are chosen as America's first astronauts. Newspapers call them national heroes. |
| 09.09.1959 | Mercury "Big Joe 1" (Teilerfolg, Atlas) | US | keine / Sicherheit Atlas + | https://en.wikipedia.org/wiki/Project_Mercury | An Atlas lifts a Mercury capsule on its first full-scale test. Part of the test fails. |
| 12.09.1959 | Luna 2 (Start 12.09.; Einschlag 13.09. 21:02 UTC = 14.09. Moskauer Zeit) erster Mondaufschlag; Quellen weichen bei Uhrzeiten ab | UdSSR | Prestige UdSSR ++ | https://en.wikipedia.org/wiki/Luna_2 | A Soviet probe hits the Moon. The hammer and sickle now rests on its surface. |
| 04.10.1959 | Luna 3 (Start 00:43 UTC), fotografiert am 07.10.1959 die Mondrückseite (29 Bilder; Übertragung bis 18.10.) | UdSSR | Prestige UdSSR ++ | https://en.wikipedia.org/wiki/Luna_3 | Moscow shows the first pictures of the far side of the Moon. Most of the world has never seen it. |

### 1960

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 07.03.1960 | Förmliche Aufnahme der ersten Kosmonautengruppe (20 Mann) ins Ausbildungszentrum | UdSSR | Kosmonautenpool + | https://en.wikipedia.org/wiki/Vostok_programme | Twenty young pilots begin training for space flight. Their names remain secret. |
| 01.04.1960 | TIROS-1 (Thor-Able), erster operationeller Wettersatellit, ~23.000 Bilder | US | Prestige klein +; kleiner R&D | https://en.wikipedia.org/wiki/TIROS-1 | TIROS 1 sends back cloud pictures from orbit. Forecasters get a new view of the weather. |
| 01.05.1960 | U-2 über der UdSSR abgeschossen; Pariser Gipfel (15./16.05.) scheitert | Politik | Prestige US leicht negativ; Spannungsklima | https://en.wikipedia.org/wiki/1960_U-2_incident | A U-2 spy plane is shot down over the USSR. The Paris summit collapses. |
| 29.07.1960 | Mercury-Atlas 1 scheitert (struktureller Ausfall nach ~58 s) | US | Sicherheit Atlas -; Verzögerung | https://en.wikipedia.org/wiki/Mercury-Atlas_1 | The first Mercury-Atlas breaks apart a minute after liftoff. Engineers begin a full review. |
| 12.08.1960 | Echo 1A erreicht die Umlaufbahn (Ballonsatellit; erster Versuch 13.05.1960 scheitert) | US | Prestige klein + | https://en.wikipedia.org/wiki/Echo_1 | A giant balloon satellite is visible across the night sky. It also bounces radio signals. |
| 19.08.1960 | Korabl-Sputnik 2 ("Sputnik 5"): Belka und Strelka kehren nach ca. 26 h lebend zurück | UdSSR | Prestige UdSSR +; bemannte Landung vorbereitet | https://en.wikipedia.org/wiki/Vostok_programme | Two Soviet dogs return alive from orbit. A human flight cannot be far away. |
| 24.10.1960 | Nedelin-Katastrophe: Prototyp R-16 explodiert auf der Rampe, Marschall Nedelin tot; Opferzahl je nach Quelle 54 bis ca. 126, häufigste Angabe 78; Sowjets sprachen von Flugzeugabsturz, öffentlich anerkannt erst 16.04.1989 | UdSSR | Sicherheit/Moral UdSSR -; Budgetverlust; Meldung für US-Spieler nicht sofort | https://en.wikipedia.org/wiki/Nedelin_catastrophe | A fire at a Soviet launch site is rumored to have killed many. Moscow says only that a marshal died in a plane crash. |
| 21.11.1960 | Mercury-Redstone 1: Triebwerk schaltet ab, Rakete setzt wieder auf; Fluchtturm löst sich ungewollt | US | Sicherheit Redstone -; kleiner Rückschlag | https://en.wikipedia.org/wiki/Mercury-Redstone_1 | The rocket rises a few inches and settles back on the pad. The capsule's escape rocket fires on its own. |
| 01.12.1960 | Korabl-Sputnik 3: Kapsel trennt sich nicht, Selbstzerstörung beim Wiedereintritt, beide Hunde tot (Zerfallsdatum 1./2.12. widersprüchlich) ⚠ | UdSSR | Sicherheit Vostok - | https://en.wikipedia.org/wiki/Korabl-Sputnik_3 | A Soviet spacecraft is lost on reentry with two dogs. The program is said to continue. |

### 1961

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 31.01.1961 | Mercury-Redstone 2: Schimpanse Ham fliegt suborbital | US | Prestige klein +; Sicherheit Mercury + | https://en.wikipedia.org/wiki/Project_Mercury | A chimpanzee named Ham rides a Mercury capsule into space and back. |
| 12.02.1961 | Venera 1 gestartet (00:34 UTC); Kontakt bis 19.02.1961, Venus-Vorbeiflug 19.05.1961 in ca. 100.000 km ohne Daten | UdSSR | Prestige UdSSR klein + | https://en.wikipedia.org/wiki/Venera_1 | A Soviet probe heads for Venus. Radio contact is lost on the way. |
| 14.02.1961 | James E. Webb nimmt die Berufung zum NASA-Administrator an (Kennedy) | US | Budget-Option | https://en.wikipedia.org/wiki/James_E._Webb | President Kennedy names James Webb to lead NASA. |
| 09.03.1961 / 25.03.1961 | Korabl-Sputnik 4 und 5: erfolgreiche Tests mit Hund und Puppe (letzter Test vor Menschenflug) | UdSSR | Sicherheit Vostok + | https://en.wikipedia.org/wiki/Vostok_programme | Two more Soviet capsules return safely. The next passenger may be a man. |
| 12.04.1961 | Juri Gagarin, Vostok 1 (Start 06:07 UTC), erster Mensch im All, ca. 108 min, Landung per Schleudersitz/Fallschirm | UdSSR | Prestige UdSSR +++; US-Budget + (Reaktion) | https://en.wikipedia.org/wiki/Vostok_1 | A Soviet pilot circles the Earth and returns. Gagarin is the first man in space. |
| 25.04.1961 | Mercury-Atlas 3 (erster Orbitalversuch): Lenkung versagt, Zerstörung durch Range Safety nach ca. 43 s | US | Sicherheit Atlas -; Verzögerung | https://en.wikipedia.org/wiki/Mercury-Atlas_3 | An unmanned Mercury-Atlas is destroyed shortly after liftoff. The orbital flight is delayed. |
| 05.05.1961 | Alan Shepard, Freedom 7 (MR-3), erster Amerikaner im All (suborbital) | US | Prestige US ++; Moral + | https://en.wikipedia.org/wiki/Project_Mercury | An American astronaut flies into space. Shepard's suborbital hop is shown live on television. |
| 25.05.1961 | Kennedys Sonderbotschaft an den Kongress: Mondlandung noch in diesem Jahrzehnt | Politik | Budget ++ (Programm-Trigger) | https://en.wikipedia.org/wiki/Apollo_program | The President asks Congress to land a man on the Moon before the decade ends. |
| 21.07.1961 | Gus Grissom, MR-4 (zweiter suborbitaler Mercury-Flug) | US | Prestige klein + | https://en.wikipedia.org/wiki/Project_Mercury | Grissom flies America's second manned space flight. | 
| 06.08.1961 | Gherman Titov, Vostok 2: erster Flug über 24 h (ca. 25 h 18 min), Raumkrankheit | UdSSR | Prestige UdSSR + | https://en.wikipedia.org/wiki/Vostok_programme | A Soviet cosmonaut spends a full day in orbit. He reports feeling ill. |
| 29.11.1961 | Mercury-Atlas 5: Schimpanse Enos umkreist die Erde | US | Sicherheit Mercury-Atlas +; Orbitalfreigabe | https://en.wikipedia.org/wiki/Project_Mercury | A chimpanzee orbits the Earth twice. The way is clear for an American orbital flight. |

### 1962

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 20.02.1962 | John Glenn, Friendship 7 (MA-6), erster US-Orbitalflug, 3 Umläufe, 4 h 55 min; Hitzeschild-Warnung (Sensorfehler) | US | Prestige US ++; Moral + | https://en.wikipedia.org/wiki/Friendship_7 | Glenn orbits the Earth three times. Mission Control worries about the heat shield, but he lands safely. |
| 23.04.1962 (Start) / 26.04.1962 (Aufprall) | Ranger 4 trifft die Mondrückseite, aber ohne Daten (Computer-Timer ausgefallen) | US | Prestige neutral; Sicherheit Sonde - | https://en.wikipedia.org/wiki/Ranger_4 | An American probe crashes on the far side of the Moon. It sends back nothing. |
| 24.05.1962 | Scott Carpenter, Aurora 7 (MA-7), zweiter US-Orbitalflug | US | Prestige klein + | https://en.wikipedia.org/wiki/Project_Mercury | Carpenter completes a second American orbital mission. |
| 10.07.1962 | Telstar 1 gestartet; erste öffentliche Live-TV-Übertragung über den Atlantik am 23.07.1962 | US | Prestige US +; Budget Privatwirtschaft + | https://en.wikipedia.org/wiki/Telstar | A new satellite carries live television across the Atlantic. Pictures arrive in Europe in seconds. |
| 22.07.1962 | Mariner 1 (Atlas-Agena) vom Kurs abgekommen, Zerstörung (Signalfehler und Software-Fehler im Bodenrechner) | US | Sicherheit Sonde -; Budget -klein | https://en.wikipedia.org/wiki/Mariner_2 | The first Mariner to Venus is destroyed after it veers off course. A guidance error is blamed. |
| 27.08.1962 / 14.12.1962 | Mariner 2: Start 27.08., Venus-Vorbeiflug 14.12.1962, erster Planetenvorbeiflug mit Messdaten | US | Prestige US ++ | https://en.wikipedia.org/wiki/Mariner_2 | Mariner 2 flies past Venus and reports back. Venus is hot. |
| 11.08.1962 / 12.08.1962 | Vostok 3 (Nikolajew) und Vostok 4 (Popowitsch): erster Doppelflug, Funkkontakt im All; Landung beider am 15.08. | UdSSR | Prestige UdSSR + | https://en.wikipedia.org/wiki/Vostok_programme | Two Soviet cosmonauts fly together in orbit. They talk to each other from space. |
| 12.09.1962 | Kennedy hält die Rice-University-Rede zur Mondlandung | Politik | Prestige/Budget klein + (Public Support) | https://en.wikipedia.org/wiki/Apollo_program | The President tells a Texas crowd that America will go to the Moon. We choose to go, he says. ⚠ (letzter Satz ist freie Paraphrase, vor Verwendung durch Originalzitat ersetzen/prüfen) |
| 03.10.1962 | Walter Schirra, Sigma 7 (MA-8), dritter US-Orbitalflug | US | Prestige klein + | https://en.wikipedia.org/wiki/Project_Mercury | Schirra flies a six-orbit mission and lands near the recovery ship. ⚠ (Anzahl der Umläufe in der Quelle nicht geprüft) |
| 01.11.1962 | Mars 1 gestartet (16:14 UTC); Kontakt verloren 21.03.1963; wahrscheinlich Vorbeiflug am 19.06.1963 | UdSSR | Prestige UdSSR klein +; Sicherheit Sonde - | https://en.wikipedia.org/wiki/Mars_1 | A Soviet probe sets out for Mars. Contact is lost months later. |

### 1963

| Datum | Ereignis | Seite | Spielwirkung | Quelle | Text (EN) |
|---|---|---|---|---|---|
| 15.05.1963 / 16.05.1963 | Gordon Cooper, Faith 7 (MA-9): Start 15.05. 13:04 UTC, Landung 16.05., 22 Umläufe, 34 h 19 min; letzter Mercury-Flug | US | Prestige US +; Mercury-Programm abgeschlossen | https://en.wikipedia.org/wiki/Mercury-Atlas_9 | Cooper spends a day and a half in orbit. The Mercury program ends in success. |
| 14.06.1963 / 16.06.1963 | Vostok 5 (Bykowski, Start 14.06., 4 d 23 h) und Vostok 6 (Tereschkowa, Start 16.06.) erste Frau im All; Landung beider 19.06. | UdSSR | Prestige UdSSR ++ | https://en.wikipedia.org/wiki/Vostok_programme | A Soviet woman flies in space. Tereshkova orbits the Earth for almost three days. |
| 05.08.1963 | Moskauer Vertrag über das Teilverbot von Kernwaffentests (Atmosphäre, Weltraum, unter Wasser); in Kraft 10.10.1963 | Politik | Entspannung; keine direkte Wirkung | https://en.wikipedia.org/wiki/Partial_Nuclear_Test_Ban_Treaty | The US, Britain and the USSR sign a treaty banning nuclear tests in space and the atmosphere. |

Anzahl der Einträge: 56 (einige Zeilen bündeln zwei Daten derselben Mission).

## 3. Vorschläge für Spielwirkungen (maßvoll)

- Prestige: nur wenige Schlüsselereignisse mit Prestigeänderung, z. B. Sputnik 1 (UdSSR +), Explorer 1 (US +), Luna 2/3 (UdSSR +), Gagarin (UdSSR deutlich +), Shepard und Glenn (US +). Alle übrigen Starts erzeugen keinen zusätzlichen Prestigebonus, da das Spiel dies bereits über Erst-Missionen regelt.
- Budget: Space Act/NASA-Gründung 1958 (kleiner Zuschlag), Kennedy-Rede 25.05.1961 (einmaliger moderater Zuschlag nur für US), Sputnik-Reaktion (kleiner US-Zuschlag). Keine Kürzungen aus Datumsereignissen außer Nedelin (UdSSR, einmalig).
- Sicherheit/Hardware: Fehlstarts (Vanguard TV-3, MA-1, MA-3, MR-1, Mariner 1) als Hinweis "Sicherheitsfaktor Rakete/Sonde -" im Rahmen der vorhandenen event.json-Wirkungen (-10 bis -20 %), Erfolge (Ham, Enos, KS-4/5) als +kleiner Wert.
- Personal/Moral: Mercury Seven 1959 und Kosmonautengruppe 1960 als Bonus für den Astronautenpool zum Zeitpunkt der Verfügbarkeit.
- Nedelin: für Spieler UdSSR sinnvoll als Katastrophen-Ereignis (Moral/Sicherheit -, einmalig); für den US-Spieler nur als Gerücht ohne Wirkung, da die Sowjets die Nachricht unterdrückten.
- Alle historischen Meldungen bevorzugt als reine Nachrichten (Wirkung "keine"), wenn sie das Spielgleichgewicht der Zufallsereignisse verschieben würden.

## 4. Offene Punkte

- NSSDCA-Seiten ließen sich nicht abrufen; alle Daten stützen sich auf en.wikipedia.org und nasa.gov-Seiten. Eine zusätzliche Prüfung gegen history.nasa.gov (SP-4201, SP-4001) bleibt für Tagesdaten mit Wirkung im Spiel sinnvoll.
- Mercury-Redstone 1A / BD und MA-2/MA-4: Daten nicht ermittelt (Suchergebnis widersprüchlich: MR-1A 19.12.1960 laut Wikipedia/NASA-Seite, eine Chronologie-Passage widerspricht). Nicht aufgenommen.
- Nicht aufgenommen, weil nicht belegt: Pioneer 3 (06.12.1958), Pioneer 5 (März 1960), Explorer 6 (07.08.1959), SCORE (18.12.1958), Marsnik-Fehlschläge Oktober 1960 (Daten auf der Mars-1-Seite fehlen), Eisenhowers Vanguard-Entscheidung "9. September 1955" (Wikipedia nennt nur "August 1955").
- Uhrzeitangaben (UTC vs. Ortszeit) verschieben bei Explorer 1, Luna 2 und Sputnik 1 das Kalenderdatum; im Spiel ist nur die Saison relevant, daher bewusst beide Daten angegeben.
- Rice-Rede und Schirra-Flug (Umläufe) tragen ⚠: Zitat bzw. Details nicht gegen Primärquelle geprüft.
- Die Spielstruktur (Saison = Halbjahr, 6 US-/4 Sowjet-Meldungen pro Jahr) erlaubt nur eine Auswahl; Entscheidung nötig, ob historische Meldungen den generischen Weltnachrichten-Pool ersetzen oder ergänzen.
- Opferzahl Nedelin: Quellen 54 bis ca. 126; Text sollte keine Zahl nennen oder "dutzende" verwenden.

## 5. Entscheidungen des Besitzers (29.11.2026)

- Historische Nachrichten nur zu Hintergrundereignissen (Politik, Organisation, Personal) und als bedingte Ereignisse (z. B. Kennedy-Rede nur nach sowjetischem Erstflug im Spiel). Starts und Erstleistungen bleiben Sache des Spiels.
- Historische Nachrichten ergänzen die allgemeinen Weltnachrichten, sie ersetzen sie nicht.

## 6. Umsetzungsstand (B4)

Umgesetzt im Szenario `historical_us` (`data/gamedata/scenarios/historical_us.json`, Feld `events`), nach demselben Mechanismus wie das NASA-Ereignis aus B1: Das Ereignis ersetzt in seiner Saison die gezogene Ereigniskarte der Seite (Kartennummer ab 115, bis zu 12 Ereignisse) und erscheint im Nachrichtenbildschirm. Die allgemeinen Weltnachrichten ("ALSO IN THE NEWS") bleiben unverändert und laufen weiter. Klassisch hat keine Szenario-Ereignisse. Es ist höchstens ein Ereignis je Seite und Saison möglich (Ausnahme: zwei Ereignisse mit gegensätzlicher Bedingung); der Loader prüft das. Saison 0 = Frühjahr (Jan-Jun), 1 = Herbst (Jul-Dez).

Neue optionale Felder: `budget` (jetzt optional), `launcher_safety` (Änderung des Sicherheitswertes der besten Trägerrakete in Prozentpunkten), `condition` (`SOVIETS_FIRST_IN_SPACE` / `NOT_SOVIETS_FIRST_IN_SPACE`, geprüft gegen den Eintrag "erster Mensch im All" der Prestigeliste).

| Datum (Spiel) | Seite | Ereignis | Wirkung |
|---|---|---|---|
| Herbst 1955 (29.07.1955) | US | Ankündigung Satelliten im Geophysikalischen Jahr | keine |
| Herbst 1955 (02.08.1955) | UdSSR | Sedov kündigt sowjetischen Satelliten an | keine |
| Frühjahr 1958 (07.02.1958) | US | ARPA gegründet | Budget +5 MB |
| Herbst 1958 | US | NASA gegründet (B1) | Budget +15 MB |
| Frühjahr 1959 (09.04.1959) | US | Mercury Seven vorgestellt | nur Text (keine Anbindung an den Astronautenpool) |
| Frühjahr 1960 (07.03.1960) | UdSSR | erste Kosmonautengruppe | nur Text |
| Frühjahr 1960 (01.05.1960) | US | U-2 abgeschossen, Pariser Gipfel scheitert | nur Text |
| Herbst 1960 (24.10.1960) | UdSSR | Nedelin-Katastrophe | Sicherheit der besten Trägerrakete -5 Punkte (einmalig, Untergrenze 1); Text ohne Opferzahl, "Flugzeugabsturz" laut Moskau |
| Frühjahr 1961 (25.05.1961) | US | Kennedy-Rede, Variante A (nur wenn die UdSSR den ersten Menschen im All hatte; Text nennt "Soviets first") | Budget +25 MB |
| Frühjahr 1961 (25.05.1961) | US | Kennedy-Rede, Variante B (sonst; ohne Verweis auf die Sowjets) | Budget +10 MB |
| Herbst 1963 (05.08.1963) | US | Teststoppvertrag | nur Text |
| Herbst 1963 (05.08.1963) | UdSSR | Teststoppvertrag | nur Text |

Nicht umgesetzt: alle Starts und Erstleistungen (Entscheidung des Besitzers), ferner Space Act/Mercury-Programm (Saison belegt durch das NASA-Ereignis), Webb (Saison belegt durch Kennedy), Korolev-Kommission und Vanguard-Auswahl (Saison belegt bzw. nur Monat bekannt), Rice-Rede und alle mit Warnzeichen markierten Einträge. Prestige wird nirgends fest vergeben. Die Bilder der Ereigniskarten sind vorhandene Karten (US: 76, 88, 59, 69; UdSSR: 74, 59, 81) und sollten optisch geprüft werden.
