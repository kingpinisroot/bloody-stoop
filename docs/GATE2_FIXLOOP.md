# Gate 2 Fix-Loop — Befunde Astra #2 (REJECT) + eigene Verifikation

> Stand: Astra #2 hat REJECT gegeben (6 blockierende Befund-Gruppen, 3 nicht-blockierende).
> Sicherheitshaertung Mistral 5 Flash läuft noch; ihre Befunde kommen als Nachtrag §§A2+ hinzu.
> Regel (AGENTS.md §5): Jeder Befund ZUERST als roter Test, dann Fix durch Astra #1,
> dann erneutes APPROVE beider Auditoren. Orchestrator hat B1/B2/B3/B6 selbst per NDJSON
> reproduziert (Repros müssen mit `guard_reset` beginnen — der Guard akkumuliert `line`).

## Blockierend

### F1 — HardGuard-Tastensemantik (planner.blood Stroke-Dekomposition)
Oracle: `daemon/src/input.rs:860–917`, `daemon/src/session.rs:676–687` (Protokoll §7.4 widerspricht dem Daemon).
Jeweils `access:"full"`, Blood gibt frei, Oracle blockiert:
- `key ctrl+shift+u` → Oracle `HIDDEN`
- `type "rm -rf "` → done → `key KP_Divide` → Oracle `DELETE`
- `type "rm -rf "` → done → `type "/"` mit `replace:true` außerhalb Terminal → Oracle `DELETE` (Ctrl+A ist `Other`)
Außerdem oraclegetreu abzubilden: gehaltene Modifier, `ctrl+w/h/d/i`, Clipboard-Pastes.
Fix: Stroke-Zerlegung exakt nach Daemon-Semantik (inkl. Numpad-Zeichen, unicode-input-Chord, replace-Prefix als Other+Char).

### F2 — Brace-Expansion übersieht spätere Argumente (guard.blood:260–298)
`guard_check_text("rm -rf {a,b}{a,b}{a,b}{a,b}{a,b}{a,b}{a,b}{a,b} /{etc,usr}")` → Blood `blocked:false`, Oracle `DELETE`.
Blood wendet die 256er-Grenze auf die ganze Argumentliste an; Rust (`guard.rs:606–640`) erzeugt pro Wort eine frische Liste.
Fix: Expansionsbudget pro Wort; letztes Argument muss geprüft werden.

### F3 — Login-Schutz durch falsche Programmauswahl umgangen (guard.blood:352–375)
`guard_check_text("sudo /tmp/a=b/tee cat /etc/sudoers")` → Blood `blocked:false`, Oracle `LOGIN` (`guard.rs:452–460` prüft am Basename `tee`).
Blood prüft `=` am vollständigen Pfad, überspringt das Programm, stuft `cat` danach als Reader ein.
Fix: Filter am Program-Basename anwenden.

### F4 — `ssh-keygen -f` ohne Folgeargument erlaubt (guard.blood:236–246)
`guard_check_text("ssh-keygen -f")` → Blood `blocked:false`, Oracle `LOGIN` (`guard.rs:516–521`: `file.is_none_or(...)`).
Fix: fehlendes Argument = blockieren.

### F5 — Spekulativer Guard stale nach externem Guard-Aufruf (planner.blood:413–419, 474–485; stdio.blood:125–134)
Repro nach `planner_init(full)`:
1. `planner_plan type "-rf "` → freigegeben
2. `guard_check_text "rm "` → freigegeben
3. `planner_plan type "/"` → freigegeben (Projektion nicht aktualisiert!)
4. `planner_done 1` → erfolgreich
5. `planner_done 2` → `invalid_step_index` (zu spät)
Der Host erhält die Freigabe vor der Ausführung. Fix: Projektion bei externem Guard-Aufruf invalidieren/neu aufbauen oder Plan-Schritt gegen den aktuellen Guard-Stand neu prüfen; gefährliche Freigabe darf den Host nie erreichen.

### F6 — Unicode-Normalisierung lockert Approval-Regeln (planner.blood:194–205, 248–295)
Oracle `tools.ts:141–185` (Regex `/i` ohne `/u`: ASCII-Wortgrenze hinter Kelvinzeichen).
Blood Full-Click `target:"KDelete",critical:false` und Full-Type `text:"Ksudo",critical:false` → beide kein `ask` (Orchestrator-Repro bestätigt: `critical_flags:[]`).
Fix: Wortgrenzen-Prüfung muss die JS-Regex-Semantik (ASCII \b auf UTF-16-Einheiten) reproduzieren; Normalisierung darf keine ASCII-Wortzeichen erzeugen, die im Oracle keine wären. Gilt für destructive/command-/vague-Regeln.

### F7 — Mutantentests lassen Teilmutationen überleben (nur Tests härten, Impl. großteils korrekt)
- M01 (planner_tests:47): Schlüssel löscht nur `refusing` im aktuellen Reply → `begin()` repariert aus `refused`. Fehlend: sofortiges unplatziertes Type vor `begin()`.
- M02 (planner_tests:58): analog für `wait`/`scroll`/`drag`/halben Click; geplante-only Intervenienten unvollständig.
- M15 (planner_tests:210): Weglassen von `inside=false` bei `planned != ran` unentdeckt — `inside` explizit assertieren, nicht nur Fokus.
- M18 (planner_tests:260): Submit-Aliase erkannt, aber `done()`-Semantik fehlt (`KP_Enter` löscht, `ctrl+j` löscht nicht).
- M24 (unpacker_tests:34): Foreign-Latch, der nur den ersten folgenden `act` unterdrückt, überlebt; Wire-Fall mit abwesenden `args` fehlt.
- M26 (guard_tests:340): Entfernen des ersten `Word`-Checks überlebt. Trennender Repro: `guard_check_text("cp x /dev/sda foo/bar")` → `stroke:word` muss `DEVICE` liefern.

## Nicht-blockierend (mitfixen)

### F8 — Reason-Priorität (guard.blood:353–355 vs guard.rs:435–440)
`dd of=/dev/sda --no-preserve-root` → Blood `DEVICE`, Oracle `NO_PRESERVE` (NO_PRESERVE zuerst prüfen).

### F9 — SSE-BOM (unpacker.blood:146–153 vs chat.ts:132–136)
Erste Zeile mit `\uFEFFdata: ` wird verloren (leeres Delta + `stream_cut_off`). Oracle-`TextDecoder` entfernt die anfängliche BOM. Fix: einmalige führende BOM strippen.

### F10 — Numerik/JSON-Parität (planner.blood:318, 531–542 vs tools.ts:266–291)
- `click x:0.49999999999999994,y:1,apply_pixels:false` → Blood `[1,1]`, JS `[0,1]` (das `+0.5` darf vor `floor` nicht rundungsbedingt aufrunden — Reihenfolge wie in tools.ts `round()`-Semantik exakt nachbauen).
- `wait seconds:"0xA"` → Blood 1 statt 10 (JS `Number("0xA")===10`; Hex-Parsing in der wait-Konvertierung nach JS-Regeln).
- `wait args:[]` → Blood Argumentfehler; JS akzeptiert Arrays als Objekte → 1 Sekunde. (Args-Typprüfung an JS-Objektsemantik angleichen.)

## Adjudikationen (verbindlich für den Fix)

- **s5: Blood korrekt, Protokollbeispiel falsch.** `chat.ts:150–160` gibt den vollständigen `act`-Call zurück; `flatMap(unpack)` erst in `loop.ts:466`. Zusätzlich liefern die unveränderten Beispiel-Requests `s3`/`s4` je `sse_parse_error` (Beispieldaten fehlerhaft). Orchestrator korrigiert §10 im Protokoll nach Gate 2 — Builder ändert nichts am Code-Verhalten für s5.
- **p3: Blood korrekt, Protokollbeispiel falsch.** `tools.ts:154–158` (`send`) + `310–316` (`rule ?? unclear`): erwartet `This may be hard to undo.` mit `["critical","destructive"]`.
- **Guard über offene Planschritte:** Vorabprüfung grundsätzlich behalten, aber F5 beheben. Bekannte Abweichung akzeptiert: bestätigtes `rm -rf ` → Enter → `/` wird blockiert, obwohl sequenzieller Oracle-Guard die Zeile nach Enter leert. In Gate 3 sichtbar halten.
- **Terminal-Paste in Full:** Strenger als Oracle (`tools.ts:371–374` verlangt in Full `COMMANDS.test(command)`; Paste-Sentinel erfüllt das nicht, Blood fragt trotzdem). Blueprint M21 widerspricht Oracle. Entscheidung Orchestrator: Härtung bleibt vorerst (fail-closed Richtung), wird in Gate 3 als bekannte Deviation geführt; kein Lockern ohne Neon-Freigabe.
- **Refusal+Enter:** Bewusste Verschärfung gemäß AGENTS §3 (Oracle sperrt Enter nach unklarem Target nicht; Blood sperrt Submit-Keys + explizit leere/malformed Targets ohne Fokus). Bleibt, Gate-3-Abweichung dokumentieren.

## Fix-Auftrag an Astra #1 (nach Mistral-Nachtrag)

1. Für F1–F10 je rot laufende Tests schreiben (Repros oben; Guard-Repros isoliert mit `guard_reset` davor), Testlauf rot zeigen.
2. Fixes in `src/*.blood` (+ Test-Härtungen F7), keine Änderungen an Docs/Oracle/`package.blood`, keine Phase-4-Ops.
3. Volle `flock`-Kette aus AGENTS §6 grün (load/check/test/lint/build) + NDJSON-Smoke der F1–F6-Repros.
4. Bericht: je Befund roter Test → Fix-Stelle → grüner Nachweis.

---

## Nachtrag A2 — Befunde Mistral 5 Flash (REJECT, Security)

Orchestrator-verifiziert per NDJSON: M-F1-Kette und M-F3-Reader-Bypass (unten) live reproduziert.
Űberlappungen mit Astra #2: M-F1/M-F2 ≈ F1, M-F3 ≈ F3, M-F5 = F4. Neu: M-F1 (konkret), M-F2, M-F3, M-F4, M-F6, M-F7, M-F8.

### M-F1 (blockierend, Teil von F1) — `ctrl+h` muss `Stroke::Back` sein: katastrophale DELETE-Kette
`planner.blood:393–407` zerlegt `ctrl+h` in Other+Char('h'); Oracle `input.rs:885–900` + `guard.rs:197–214` bildet auf `Back` ab.
Repro (Orchestrator bestätigt): `planner_init(full)`, `guard_check_text "rm -rf /x"`, `planner_plan key ctrl+h` → `hard_guard_blocked:false`, done ok, `planner_plan key Enter` → ebenfalls freigegeben. Der Host führt aus: `rm -rf /x` + Backspace + Enter = `rm -rf /` läuft, während der Guard ein angehängtes `h` sieht.
Erwartet: `ctrl+h`-Schritt blockiert mit `DELETE` (`it would delete the system or a home folder`).
Gilt analog für die gesamte Daemon-Tastenbelegung (F1): `ctrl+w/h/d/i`, Numpad, Unicode-Chords, gehaltene Modifier (M-F2).

### M-F2 (blockierend, Teil von F1) — gehaltene Modifier / Paste / Hidden
`key_step` nutzt Held Keys nur für Approval-Regeln; für den Guard wird der Rohstring gespeichert (`planner.blood:500–528`). Oracle `input.rs:858–917` bezieht Held explizit ein:
- `planner_sync held:["ctrl"]` + `planner_begin`, Guard vorbelegt `rm -rf /x`, `key "h"` → Blood frei, Oracle `Back` → `DELETE`.
- `key "ctrl+shift+u"` → Blood frei, Oracle `Stroke::Hidden` → `HIDDEN`.
- gehaltenes `ctrl` + `key "v"` → Blood literales `v`, Oracle `Paste`: Clipboard-Text muss vor Ausführung durch `guard.text` (`session.rs:676–687`).
Fix: Dekomposition über Held-Zustand + Keymap-Semantik des Daemons; Paste-Stroke darf nie als Char in den Guard-Zustand gelangen.

### M-F3 (blockierend, Teil von F3) — Reader-Erkennung filtert vor `base()`
`guard.blood:351–376` filtert teilweise das Rohwort, bevor `base()` gebildet wird; Oracle `guard.rs:452–459`: erst `base(word)`, dann filtern.
Repro (Orchestrator bestätigt): nach `guard_reset`, `guard_check_text("-x/foo cat /etc/sudoers")` → Blood `blocked:false`, Oracle `LOGIN` (Programm `foo` ist Nicht-Reader). Ebenso `cat ~/.ssh/config` und `cat ~/.ssh/authorized_keys`: alle drei `blocked:false` statt `LOGIN`.
Fix: Programauswahl exakt wie Oracle: `base()` zuerst, `-`-Filter danach auf dem Basename.

### M-F4 (blockierend, neu) — SSE-Tool-Call ohne `function` wird still normalisiert
`unpacker.blood:121–144` ersetzt fehlendes/`null`-`function` durch einen leeren Call; `:197–218` gibt ihn erfolgreich aus.
Repro (`usage_optional:true`): `data: {"choices":[{"delta":{"tool_calls":[{"index":0,"id":"c"}]},"finish_reason":"tool_calls"}]}` → `sse_finish ok:true, calls:[{"id":"c","name":""}]`, `args` fehlt. Auch `"function":null` wird akzeptiert.
Erwartet (Protokoll fail-closed; Oracle `chat.ts:109–115` bricht ab): `sse_parse_error`, kein leerer Call erreicht den Planner.
Fix: fehlendes/typfalsches `function` (und fehlende `name`/`arguments`-Form) = Parse-Fehler des Streams.

### M-F6 (nicht-blockierend, mitfixen) — `critical_flags` bei nachträglicher Objection verloren
Flags werden am Ende von `describe` finalisiert (`planner.blood:732–739`), `objection` läuft danach (`:458–460`).
Repro: Full-Modus, `planner_decline {"spots":[[7,8]]}`, Click auf `[7,8]` mit `target:"field",critical:true` → `ask:"You declined something at this spot before."` aber `critical_flags:[]`.
Erwartet: mindestens `["critical"]` (Protokoll: leere Flags nur ohne ask/Fehler/Guard-Block). Fix: Objection-Flags in die finalen `critical_flags` mergen.

### M-F7 (Spec-Entscheid Orchestrator) — `data.error:false`
Blood blockiert jedes nicht-`null` `error` (`unpacker.blood:153–156`); Oracle prüft JS-Wahrheit (`chat.ts:101–108`) und ignoriert `false`.
**Entscheid: Oracle-Semantik.** `error` nur bei JS-truthy auslösen (`false`/`0`/`""` = ignorieren, weiter verarbeiten); truthy → `sse_parse_error:"provider error"`. Begründung: Gate-3-Parität (0 Abweichungen auf 777) schlägt die überblockierende Protokoll-Formulierung; ein Provider, der `false` sendet, signalisiert keinen Fehler. Orchestrator korrigiert die Protokoll-Stelle §4.6 nach Gate 2.

### M-F8 (Spec-Konflikte, Orchestrator-Entscheide für Gate 3)
- **Enter-Sperre bei `refusing`** (`planner.blood:507–509, 655–657`): AGENTS §3.1 verlangt sie, Oracle `tools.ts:362–383` kennt sie nicht. **Entscheid: AGENTS §3.1 bleibt** (fail-closed, nie lockerer als Referenz ist Projektvorgabe). Als bekannte Gate-3-Deviation führen; falls die 777 Aufzeichnungen hier Abweichungen liefern, erneut eskalieren statt still lockern.
- **Target-Matrix:** AGENTS §3.2 verlangt Hard-Block für alle Nicht-String-Targets; Blood/Protokoll §10.6 lassen platzierte Clicks mit `{}`/`[]` laufen (Oracle `tools.ts:298–318` ebenso); umgekehrt blockiert Blood ungefocuste leere/Nicht-String-`type`-Targets zusätzlich, wo das Oracle `at_focus` zulässt. **Entscheid für diesen Fix-Loop: Matrix NICHT lockern.** Fail-closed-Härtungen bleiben; platzierte `{}`/`[]`-Clicks bleiben Oracle-Verhalten (Protokoll §10.6/§12 dokumentiert). Die finale Matrix entscheidet Gate 3 an den 777 Aufzeichnungen.

---

## Nachtrag A3 — Mistral Re-Audit Runde 2 (REJECT, neue Varianten)

Orchestrator hat R2-1 (Variante ohne externe-of-plan-Reihenfolge), R2-2 und R2-4/R2-5 live per NDJSON reproduziert.
Altbefunde F2/F3/F4/F6/F8/F9/F10, M-F3, M-F5, M-F6, M-F7 von Mistral als behoben abgehakt; M-F1 direkt behoben,
aber Sync-Variante offen. Astra-#2-Re-Audit läuft noch; weitere Befunde ggf. als A4 nachreichen.

### Orchestrator-Semantik für R2-1/R2-2 (bindend, fail-closed)

Bereits emittierte `run`-Descriptoren lassen sich nicht zurückholen. Daher gilt:
**Jede operation, die die Guard-Auswertung offener Schritte verändern kann, bricht den offenen Batch ab.**
Konkret:
- Offener Batch = es gibt geplante, aber noch nicht per `planner_done` bestätigte Schritte.
- Auslöser: (a) `guard_check_text` / `guard_check_stroke` / `guard_reset` (externer Guard-Aufruf mutiert den echten Guard-Zustand), (b) `planner_sync`, sofern sich die gehaltene Tastenmenge tatsächlich ändert (bei unverändertem Held kein Abbruch).
- Wirkung: Batch wird als ungültig markiert (poisoned). `planner_done` für Schritte des poisoned Batches schlägt fail-closed fehl (`invalid_step_index`, Bestand-Code). `planner_plan` im poisoned Batch schlägt ebenfalls fehl, bis ein neuer Zyklus mit `planner_begin` startet; danach wird die Projektion aus dem aktuellen Guard+Held-Stand frisch aufgebaut.
- Kein Abbruch, wenn kein Batch offen ist (das bestehende F5-Rebase-Verhalten für Plan-nach-externem-Guard bleibt).
- Der auslösende Aufruf selbst antwortet unverändert (die externe Guard-Abfrage ist für sich korrekt); die Invalidierung ist die Schutzwirkung.

### R2-1 (kritisch) — Externe Guard-Aenderung macht erteilte Freigaben stale
`stdio.blood:129`, `planner.blood:519,541`. Repro (Orchestrator-bestätigt): `planner_init(full)` → `planner_plan type "-rf "` (frei, Schritt 1) → `planner_plan type "/"` (frei, Schritt 2) → `guard_check_text "rm "` (frei) → `planner_done 1` ok → `planner_done 2` `invalid_step_index`. Beide Descriptoren lagen mit `hard_guard_blocked:false` beim Host, bevor die Kombination gefährlich wurde. Oracle führt `run`-Inputs vor `done()` aus (`loop.ts:512–523`) — zu spätes Blockieren in `done` schützt nicht. Fix nach Semantik oben. Ebenso Ein-Schritt-Variante: plan `/` → extern `rm -rf ` → done.

### R2-2 (kritisch) — `planner_sync` nach Plan aendert Tastensemantik ohne Re-Check
`stdio.blood:151`, `planner.blood:483,541`. Repro (Orchestrator-bestätigt): Guard vorbelegt `rm -rf /x`, `planner_plan key "h"` (frei) → `planner_sync held:["ctrl"]` → `planner_done 1` ok → `planner_plan key "Enter"` frei → done ok. Tatsächliche Ausführung wäre `rm -rf /` + Enter (Daemon: gehaltenes Ctrl + h = Backspace, `input.rs:858–917`, `session.rs:676–687`). Auch: `key "v"` + sync ctrl = ungeprüfter Clipboard-Paste. Fix nach Semantik oben (Sync mit tatsächlicher Held-Aenderung bricht offenen Batch ab).

### R2-3 (hoch) — Nicht-String-Tool-Call-`id` kollabiert zu `""` und vermischt Calls
`unpacker.blood:124–150`. Repro: ein `sse_push` mit zwei Parts, `id:7` (index 0, arguments-Fragment A) und `id:8` (index 1, arguments-Fragment B). Ergebnis: ein kombinierter Call mit `id:""` über den gemeinsamen Leer-Akkumulator; `sse_finish` mit `finish_reason:"tool_calls"` endet `ok:true`. Erwartet: numerische IDs sind typfalsch (`STDIO_PROTOCOL.md:113–120` verlangt String-ID; `:361–363` erlaubt `""` nur als Default für eine **fehlende** ID) → `invalid_tool`/`sse_parse_error` + Latch (R2-4). Oracle reicht IDs unverändert durch (`chat.ts:112–115`), hält 7/8 getrennt.
**Entscheid:** `id` vorhanden und nicht String (inkl. `null`, Zahl, Bool, Objekt) → Stream-Fehler. `id` abwesend → `""` (Gemini-Default bleibt).

### R2-4 (mittel) — SSE-Fehler latchten nicht stream-weit
`unpacker.blood:155–188,214–215`. Repro (Orchestrator-bestätigt, Feldname ist `chunk`): `sse_reset(usage_optional:true)` → push `data: {"error":true}` → `sse_parse_error` → push `data: {"choices":[{"finish_reason":"stop"}]}` → `ok:true` → `sse_finish` → `ok:true`. Gleiches nach `data: garbage`. Erwartet: nach fail-closed Fehler bleibt der Stream bis `sse_reset` ungültig; nachfolgende Pushes/Finish enden ebenfalls mit Fehler (Oracle wirft in `read()` und bricht `#ask` ab, `chat.ts:101–119,138–147`; Protokoll `STDIO_PROTOCOL.md:352–354`).
Fix: Poison-Latch für alle Parse/Provider/Ungültig-Fehler (nicht nur `invalid_tool`); `sse_reset` löscht ihn.

### R2-5 (mittel) — `data:null` / `delta:null` still als leer akzeptiert
`unpacker.blood:162–184`. Repro (Orchestrator-bestätigt): push `data: null` → `ok:true`; `{"choices":[{"delta":null,"finish_reason":"stop"}]}` → `ok:true` + Finish ok. Erwartet: `sse_parse_error` (Oracle scheitert an `data.error` bzw. `delta.content`). Fix: Payload muss ein JSON-Objekt sein; ein vorhandenes `delta` muss ein Objekt sein; analog benachbarte falsche Formen (`data:[]`, `data:"x"`, `delta:[]`, `tool_calls` kein Array) fail-closed statt stillem Skip — abwesende Felder bleiben legal.

### Mistral-Gegenproben ohne Befund (zur Kenntnis, kein Fix nötig)
Alle 9 Guard-Reasons direkt auslösbar (Quoting, Escapes, `$()`, Brace, Wrapper, Fork-Bomb, Tiefe 13); Unplaced-Type-Lock überlebt `super`/`Tab`/`ctrl+l`/`Escape`; EOF-ohne-LF, invalides UTF-8, 1MiB/1MiB+1 inkl. CR, Duplicate Envelope-Keys, tiefe JSON-Verschachtelung, 256 Fuzz-Fälle ohne Crash/Hang/Nicht-JSON; Secret-Strings nicht auf stderr; Effects auf `Stdio` + `HardGuard.Strict` beschränkt.

---

## Nachtrag A4 — Astra-#2-Re-Audit (Fallback, REJECT; Bericht durch Policy-Abbruch unvollständig)

Hinweis: Der Fallback-Re-Audit (OpenCode) wurde von der Cyber-Policy mitten im Bericht abgebrochen und lieferte
nur Befund 1 (kritisch) plus REJECT-Urteil. Die übrige Checkliste (F2–F10 im Einzelnen) fehlt; sie wird nach
Runde 2 mit neutraler Formulierung erneut geprüft. Befund 1 unten ist vom Orchestrator selbst reproduziert.

### R2-6 (kritisch) — Gehaltene Modifier werden über physische Identität hinweg entfernt
`planner.blood:134–142` (`key_name()`: `Control_L`/`Control_R` → `ctrl`), `planner.blood:483–507` (`chord.contains(k)` entfernt den gehaltenen Modifier vor der Stroke-Auswertung).
Oracle `input.rs:860–917` entfernt ausschließlich identische physische Keycodes; `input.rs:500–503` erhält die tatsächlichen Codes.
Repro (Orchestrator-bestätigt, `access:"full"`): Guard vorbelegt mit `rm -rf /x`; `hold Control_L`; done; `key "h+Control_R"` → Blood `hard_guard_blocked:false`, done ok. Erwartet: gehaltenes `Control_L` bleibt wirksam, `h` ist unter Ctrl = Backspace → `DELETE`, Commit verweigert.
Weitere vom Auditor bestätigte Varianten (alle fälschlich freigegeben): `v+Control_R` bei gehaltenem `Control_L` (echte Semantik: Paste → ohne prüfbaren Inhalt `HIDDEN`-Block), `shift+u+Control_R` bei gehaltenem `Control_L` (`HIDDEN`), `Insert+Shift_R` bei gehaltenem `Shift_L` (Paste-Semantik).
Fix: Physische Keycode-Identität (`Control_L`≠`Control_R`, `Shift_L`≠`Shift_R`, Alt/Super analog) bis zur Dedup-Entscheidung erhalten; Normalisierung auf `ctrl`/`shift` erst für die Chord-Semantik danach. Dedup nur bei exakt gleichem physischen Code.

### Mistral-Gegenproben ohne Befund (zur Kenntnis, kein Fix nötig)
Alle 9 Guard-Reasons direkt auslösbar (Quoting, Escapes, `$()`, Brace, Wrapper, Fork-Bomb, Tiefe 13); Unplaced-Type-Lock überlebt `super`/`Tab`/`ctrl+l`/`Escape`; EOF-ohne-LF, invalides UTF-8, 1MiB/1MiB+1 inkl. CR, Duplicate Envelope-Keys, tiefe JSON-Verschachtelung, 256 Fuzz-Fälle ohne Crash/Hang/Nicht-JSON; Secret-Strings nicht auf stderr; Effects auf `Stdio` + `HardGuard.Strict` beschränkt.

---

## Nachtrag A5 — Astra-#2-Re-Audit Runde 2 (REJECT, 2 Befunde)

Orchestrator hat beide Befunde live reproduziert. Alle übrigen Prüfpunkte (F2–F10/A2-Stichproben, F7 M01/M02/M15/M18/M24/M26, R2-1/R2-2-Kern, R2-3/R2-4/R2-5, Syntax/Effects) wurden vom Auditor als korrekt abgehakt; Mistral-Re-Audit läuft noch (ggf. A6).

### R3-1 (hoch) — Geplantes, nicht ausgeführtes `release` verdrängt bestätigte physische Modifier-Seite
`planner.blood:437–457, 871–874`. Repro (Orchestrator-bestätigt): `hold Shift_R` planen → `release {}` planen → `planner_done 1` (nur Hold bestätigt) → `planner_sync held:["shift"]` → `planner_begin` → `wait` planen → `planner_sync held:["Shift_R"]` → `planner_done 1` schlägt mit `invalid_step_index` fehl. Erwartet: done gelingt — das bestätigte `Shift_R` ist weiterhin gehalten, das `release` wurde nie ausgeführt.
Ursache: `release` leert `p.physical` bereits beim Planen; `sync_held()` rekonstruiert die bestätigte Seite aus diesem vorausberechneten Endzustand, fällt auf links zurück, und der spätere explizite Rechts-Bericht invalidiert den neuen Batch (R2-2-Logik greift auf falscher Basis). Oracle hält physische Codes des tatsächlichen Zustands (`input.rs:500–506, 837–845`).
Fix: Physische Seiteninformation des tatsächlich abgeschlossenen (`done`) Schritts separat vom geplanten Endzustand führen; Plan-Schritte dürfen den bestätigten Held-Stand nicht vorab überschreiben (analog für geplantes `hold` prüfen). Regressionstest: Sequenz oben + Kontrollfall ohne `release`-Request.

### R3-2 (mittel) — SSE-`index` in Dezimal-/Exponentialschreibweise wird abgewiesen
`unpacker.blood:128–132` (`as_u64()` akzeptiert nur ganzzahlige Schreibweise). Repro (Orchestrator-bestätigt): `sse_reset(usage_optional:true)`, Push 1 mit `index:0`, Push 2 mit `index:0e0` (gleicher Call, `arguments:"{}"`, `finish_reason:"stop"`) → zweiter Push `sse_parse_error`, Finish bleibt gesperrt. JS (`chat.ts:104–115`) und JSON behandeln `0`, `0.0`, `0e0` als denselben Index; das Protokoll (§4.5) verlangt keine lexikalische Ganzzahl-Schreibweise für `index` (anders als bei `v`).
Fix: Index numerisch auf Ganzzahligkeit und zulässigen Bereich prüfen (f64-Wert → u64 nur bei ganzzahligem, endlichem, nicht-negativem Wert in Range; andernfalls Stream-Fehler wie bisher). Regressionstests für `0`, `0.0`, `0e0` (Negativ-/Bruchwerte bleiben Fehler).

---

## Nachtrag A6 — Mistral-Re-Audit Runde 2 (REJECT, 1 kritisch + 1 mittel)

Orchestrator hat beide Befunde live reproduziert. Übrige Prüfung unauffällig: 129 Planner-Fälle (Batch/Reset/Sync/explizite L/R), 412 SSE-Fälle, 3404 Fuzz-Requests ohne Crash/Nicht-JSON/Secret-Leak.

### R3-3 (kritisch) — Mehrdeutige Modifier-Kurznamen dürfen nicht als linke Taste dedupliziert werden
`planner.blood:168–185` (Links-Annahme Z. 178–184), Auswirkungen `planner.blood:437–445`.
Repro (Orchestrator-bestätigt): Daemon hält physisch `Control_R`, meldet über die Schnittstelle nur `"ctrl"` (Namens-Collapse `input.rs:838–846`, Rückmeldung `input.rs:278–280`/`session.rs:641–644`). Sequenz: `guard_check_text` mit vorgeschädigter Zeile; `planner_sync held:["ctrl"]`; `planner_begin`; `planner_plan key "h+ctrl"` → Blood `hard_guard_blocked:false`, done ok. Erwartet: Block mit `DELETE` — gehaltenes `Control_R` ist nicht identisch mit dem linken Ctrl des Chords, bleibt wirksam, `h` wird zu Back (Oracle `input.rs:860–917` entfernt nur identische physische Codes; `guard.rs:197–214`).
Weitere bestätigte Varianten: `Alt_R` gehalten (als `"alt"` gemeldet) + `BackSpace+alt` → Oracle `Word`/`DELETE`, Blood frei; analog Shift und Super.
**Bindende Regel (Orchestrator):** Dedup (Entfernen eines gehaltenen Modifiers aus dem Chord) nur, wenn der gehaltene physische Code BEKANNT und identisch zum Chord-Code ist.
- Chord-Kurzname (`ctrl`/`shift`/`alt`/`super`) löst für den Tastendruck deterministisch auf die linke Taste auf (Oracle-Verhalten bleibt).
- Über `planner_sync` nur mit Kurzname gemeldete Modifier haben UNBEKANNTE Seite → niemals deduplizieren (sie bleiben wirksam, fail-closed).
- Explizit/physisch bekannte Held-Codes (z. B. `Control_R` aus `hold` oder explizitem Sync) deduplizieren nur gegen denselben physischen Code (explizit gleiche Seite; Kurzname im Chord zählt als links).
Damit ersetzt diese Regel die frühere Links-Annahme für die unbekannte Held-Seite (der Runde-2-Fix `06` bleibt für bekannte Seiten gültig).

### R3-4 (mittel) — Implizite Shift-Codes bei geshifteten Zeichen fehlen in der Dedup-Reihenfolge
`planner.blood:541–568` (`physical_chord()` ergänzt Shift nur für bestimmte Großbuchstaben).
Repro (Orchestrator-bestätigt): `planner_sync held:["Shift_L"]`; `planner_begin`; `planner_plan key "ctrl+u+!"` → Blood `HIDDEN`-Block + done-Fehler. Erwartet: kein Block, done ok — Oracle `chord()` fügt für `!` den physischen `Shift_L`-Code NACH `u` ein (`input.rs:807–835`); da derselbe Code bereits gehalten wird, filtert die Held-Dedup (`input.rs:860–917`) genau diesen Code heraus, `u` wird vor Shift nur mit Ctrl verarbeitet.
Fix: Shift-Einfügung exakt wie Oracle-`chord()` für alle Zeichen mit `key.shift` (nicht nur Großbuchstaben) an der Oracle-Position portieren; danach Dedup/Reihenfolge wie Oracle. Regressionstest: Sequenz oben + Großbuchstaben-Kontrolle.

---

## Nachtrag A7 — Astra-#2-Re-Audit Runde 3 (REJECT, 4 Befunde im Held-Zustandsmodell)

Orchestrator hat alle vier Befunde live reproduziert. R3-1 bis R3-4 (Originalfaelle), F2–F10, R2-1–R2-5, M-F* und F7-Mutanten vom Auditor als bestaetigt abgehakt. Mistral-Re-Audit laeuft noch (ggf. A8).

### R4-1 (hoch) — Wechsel von zwei gehaltenen Modifier-Seiten auf eine wird uebersehen
`planner.blood:172–192, 441–451`. Repro (Orchestrator-bestaetigt): `hold Shift_L+Shift_R` planen+done; `sync held:["shift","shift"]`; `begin`; `wait` planen; `sync held:["shift"]`; `done 1` → Blood `ok:true, ran:1`. Erwartet: `invalid_step_index` (R2-2) — die Anzahl tatsaechlich gehaltener physischer Tasten hat sich geaendert, die verbleibende Seite ist unbekannt. Auch der Rueckwechsel auf `["Shift_L","Shift_R"]` wird ohne Invalidierung akzeptiert.
Ursache: `physical_set()` uebernimmt fuer einen einzelnen Kurznamen beide zuvor bekannten Seiten. Oracle speichert jeden physischen Code separat und meldet je Code einen Namen (`input.rs:463–469, 505–507, 838–846`) — die Anzahl der Kurznamen im Sync-Array ist Information und darf nicht kollabieren.
Fix: Anzahl der gemeldeten Namen bei der Rekonstruktion beruecksichtigen (Multimenge statt Menge): ein einzelnes `"shift"` nach bekanntem L+R ist EIN unbekannt-seitiger Modifier (Set-Vergleich schlaegt fehl -> Batch-Invalidierung); `"shift","shift"` bleibt zwei. Bei nicht eindeutig zuordenbarer Seite unbekannten Zustand verwenden (A6-Regel).

### R4-2 (mittel) — Bestaetigtes Mouse-Release bleibt fuer die Freigabepruefung wirkungslos
`planner.blood:461–469, 633–639, 701`. Repro (Orchestrator-bestaetigt, `access:"safe"`): `sync held:["right button"]`; `begin`; `release {}` planen+done; `begin`; `click {target:"field",x:3,y:4,critical:true}` → Blood Fehler "not possible while a mouse button is held..." + `planner_state.held` weiterhin `["right button"]`. Erwartet: regulaerer critical-Click mit `ask:"The model marks this as critical."`. Kontrollfall: nach zusaetzlichem `sync []` funktioniert derselbe Click.
Ursache: `complete()` leert `confirmed`, waehrend die Freigabepruefung weiterhin nur den letzten Sync-Wert `p.held` verwendet. Oracle `release_all()` gibt alle Eingaben frei (`input.rs:267–271`).
Fix: Fuer die Freigabepruefung den aktuell bestaetigten Zustand verwenden; Trennung zum letzten Daemon-Bericht (`p.held` als Sync-Wahrheit) eindeutig halten. Regressionstest: Sequenz oben + Rueckfall-Kontrolle (sync meldet Button erneut -> Sperre wieder aktiv).

### R4-3 (mittel) — Gueltige Tastennamen-Aliase invalidieren unveraenderte Batches
`planner.blood:160–169, 441–448`. Repro (Orchestrator-bestaetigt): `hold {"keys":"ctrl+ArrowUp"}` planen; `wait` planen; `done 1`; `sync held:["ctrl","Up"]`; `done 2` → Blood `invalid_step_index`. Erwartet: `ok:true` — derselbe physische Tastensatz. Kontrollfall `ctrl+Up` statt `ctrl+ArrowUp` gelingt. Oracle loest `arrowup` auf `Up` auf und meldet den aufgeloesten Namen zurueck (`input.rs:219–229, 940–945`).
Fix: Von Oracle unterstuetzte Aliase haltbarer Navigationstasten vor dem physischen Mengenvergleich kanonisieren (vollstaendige Alias-Tabelle aus input.rs, nicht nur ArrowUp).

### R4-4 (niedrig) — `begin()` veraendert die Reihenfolge bestaetigter Tasten (Label-Paritaet)
`planner.blood:463–465, 635–638`. Repro (Orchestrator-bestaetigt): `hold {"keys":"Shift_R+Control_L"}` planen+done; `begin`; `release {}` als Label `Release ctrl, shift`. Erwartet: `Release shift, ctrl` (Reihenfolge der Tastendruecke, `input.rs:278–280`, Oracle-Test 1082–1087). Nach `sync ["shift","ctrl"]` entsteht wieder das erwartete Label.
Ursache: `confirmed.sort()` bestimmt zwischen `done` und `sync` auch die Anzeigereihenfolge.
Fix: Reihenfolge der bestaetigten Eingaben erhalten; Sortierung ausschliesslich fuer den Mengenvergleich einsetzen (stabile Trennung: Anzeige-Liste unsortiert, Vergleichsschluessel sortiert).

---

## Nachtrag A8 — Mistral-Re-Audit Runde 3 (REJECT, 2 kritisch + 1 mittel)

Orchestrator hat Befund 1 und 3 live reproduziert. R3-2 (Index), R3-4-Originalfall sowie 216 Modifier-/Seitenfaelle und 6200 Fuzz-Requests vom Auditor bestaetigt.

### Vereinheitlichtes Held-Modell (bindend fuer R4-1 + R3-3-Folgebefunde)

R4-1, Mistral-Befund 1 und 2 sind dieselbe Modell-Luecke: `physical_set()` rekonstruiert Sync-Kurznamen aus der bestaetigten Historie und verliert dabei Anzahl und Unbekanntheit. Verbindliches Modell:
- Held-Zustand = Multimenge von Eintraegen: `Known(physischer Code)` oder `Unknown(Familie)` (ctrl/alt/shift/super bzw. sonstige gemeldete Taste).
- Ein `planner_sync` ist autoritativ fuer Anzahl und Art seiner Eintraege: expliziter physischer Name -> `Known`; Kurzname -> je Vorkommen genau ein `Unknown(Familie)`. Ein Sync-Eintrag wird NIEMALS aus bestaetigter Historie zu `Known` aufgewertet (das war der Bug in Mistral-1: `cancelled`/`confirmed=["control_l"]` machte aus `sync ["ctrl"]` wieder bekanntes Control_L).
- Bestaetigte `done`-Schritte (hold/release) pflegen den bestaetigten Projektionsstand fuer R3-1 (geplant vs. bestaetigt) und die Anzeige-Reihenfolge (R4-4); sie definieren aber keine Sync-Semantik um.
- Guard-Wirkung: `Unknown(Familie)` bleibt immer wirksam (kein Dedup, A6-Regel); `Known` dedupliziert nur gegen identischen physischen Chord-Code.
- Batch-Invalidierung (R2-2): Ein neuer Sync invalidiert nur bei INKOMPATIBILITAET zum bisherigen Eintrags-Multiset: andere Anzahl, andere Familie, oder `Known(A)` vs. `Known(B!=A)`. `Unknown(F)` ist mit `Known` derselben Familie (beliebige Seite) und mit `Unknown(F)` kompatibel (Verfeinerung einer Angabe, keine veraenderte Tastatur). Damit bleiben R3-1-Faelle (sync ["shift"] nach bekanntem Shift_R, spaeter expliziter Shift_R-Sync ohne Invalidierung) und R4-1 (2 -> 1 Eintrag = inkompatibel = Invalidierung) gleichzeitig erfuellt.

### R4-5 (=Mistral-1, kritisch) — Kurzname-Sync nach `hold` faelschlich als bekannte Seite dedupliziert
`planner.blood:181, 441, 591`. Repro (Orchestrator-bestaetigt): Guard vorbelegt; `hold Control_L` planen+done; `planner_sync held:["ctrl"]` (Daemon haelt tatsaechlich Control_R, meldet nur `"ctrl"`); `begin`; `key "h+ctrl"` → Blood frei + done ok. Erwartet: `DELETE`-Block + done-Fehler (Unknown-Seite bleibt wirksam, A6).

### R4-6 (=Mistral-2, kritisch) — Mehrere kollabierte Held-Namen verlieren physische Tasten
`planner.blood:172, 183–191, 441`. Repro (Auditor): `hold Control_L` done; `sync ["ctrl","ctrl"]` (tatsaechlich L+R); `begin`; `key "h+ctrl"` → Blood frei, erwartet `DELETE`. Analog alt/super/shift (`BackSpace+alt`, `BackSpace+super` → `DELETE`; `Insert+shift` → `HIDDEN`). Zusaetzlich R2-2-Nachweis: gleicher Sync bei offenem Batch (`key "h+ctrl"` zunaechst frei geplant) muss den Batch invalidieren (done -> Fehler), Blood bestaetigt. Unter dem Multimengen-Modell: Anzahl 1->2 inkompatibel; danach zwei `Unknown(ctrl)` aktiv.

### R4-7 (=Mistral-3, mittel) — `$`, `(`, `)` erhalten entgegen Oracle keinen impliziten Shift-Code
`planner.blood:540, 544, 566`; der Bestandstest `planner_tests.blood:681` zementiert die falsche Erwartung und ist zu korrigieren. Repro (Orchestrator-bestaetigt): `sync ["Shift_L"]`; `begin`; `key "ctrl+u+$"` → Blood `HIDDEN`-Block, erwartet: kein Block + done ok (Oracle fuegt `Shift_L` NACH `u` ein und dedupliziert den gehaltenen identischen Code, `input.rs:821–833`). Die Begruendung "dedicated level-zero key" ist fuer die deutsche Belegung falsch: `$` ist Level 1 auf AE04 (de:13), `(` und `)` Level 1 auf AE08/AE09 (latin:127 via de:6). Ebenso `dollar`, `parenleft`, `parenright`.
Fix: Shift-Ausnahmeliste entfernen und die vollstaendige deutsche Shift-Tabelle gegen XKB/Oracle verifizieren (alle Zeichen mit Level>=1 auf ihrer Taste erhalten implizites Shift an der Character-Position); Bestandstest auf Oracle-Erwartung korrigieren.

### A9 (Orchestrator-Adjudikation, REVERSION von R4-7)
Der Builder hat R4-7 mit exakt der Oracle-Konstruktion (`new_from_names("", "", "de", "", None)` + Serialize/Reparse + Level/Masken aus `input.rs:781–800`) widerlegt; Orchestrator bestaetigt die Belegkette:
- `Keys::parse` iteriert Level 0 zuerst und `or_insert` (input.rs:781–798) bewahrt die Level-0-Zuordnung eines Symbols gegen jede spaetere Level-1-Zuordnung.
- Die `de`-Kompilierung zieht ueber die evdev-Regeln `inet(evdev)` heran: eigene Tasten fuer `parenleft`/`parenright` (inet:158–159) und `dollar` (inet:294) auf Level 0 schlagen die AE04/AE08/AE09-Level-1-Zuordnungen aus `de`/`latin`.
Ergebnis: `$`, `(`, `)`, `dollar`, `parenleft`, `parenright` loesen auf ihre Level-0-Taste auf (kein implizites Shift); mit gehaltenem `Shift_L` bleibt `Ctrl+Shift+u` wirksam — der `HIDDEN`-Block ist das echte `b74bb2e`-Verhalten. Die A8-Forderung haette gelockert.
**Entscheid:** R4-7-Codeaenderung ersatzlos gestrichen. Bestandstest (`planner_tests.blood:681`) bleibt fachlich richtig; stattdessen je ein Regressionstest fuer alle sechs Formen (Zeichen + Wortform) mit Oracle-Erwartung verankern. Uebrige Shift-Tabelle gegen dieselbe Konstruktion verifizieren; weitere Abweichungen nur als neue Befunde melden. R4-1..R4-6 unveraendert beauftragt.

---

## Nachtrag A10 — Astra-#2-Re-Audit Runde 4 (REJECT, 5 Befunde + Klaerpunkt)

Orchestrator hat Befunde 1, 2, 3 und 5 live reproduziert. A9 von beiden Seiten bestaetigt (Builder-Konstruktion und Auditor-XKB-Abgleich deckungsgleich: 72 Level-1-Symbole, 48 Shift-Praferenz, 0 Differenzen). Mistral-Re-Audit laeuft noch (ggf. A11).

### R5-1 (hoch) — Wiederholtes `hold` erzeugt zusaetzliche physische Eintraege
`planner.blood:250–257`. Repro (Orchestrator-bestaetigt): `sync ["shift","shift"]` → `begin` → `hold shift` planen → `wait` planen → `done 1` → `sync ["shift","shift"]` → `done 2` schlaegt fehl; ohne zweiten Sync zeigt spaeteres Release-Label sogar `shift, shift, shift`. Erwartet: `done 2` ok — beide Shift-Tasten sind bereits gehalten. Oracle haelt denselben Code nur einmal (`input.rs:463–469`, Test 1082–1087).
Ursache: `apply_held()` fuegt `Known(shift_l)` zusaetzlich zu beiden Unknown-Eintraegen ein (Anzahl waechst).
Fix: `hold` gegen das Multimengen-Modell anwenden: bereits vorhandener gleicher physischer Code -> keine Aenderung; vorhandener `Unknown(Familie)` -> genau einen Eintrag als durch den Hold bestaetigt markieren/zu `Known` verfeinern (Kompatibilitaet), keine Erhoehung der Anzahl; neuer Code ohne passenden Eintrag -> neuer `Known`-Eintrag. Analog fuer `release` einzelner Tasten vs. Count.

### R5-2 (hoch) — `Meta_L`/`Hyper_L` erhalten falsche Modifier-Wirkung
`planner.blood:146–154, 633–649`. Repro (Orchestrator-bestaetigt, frischer Full-Planner): `key "Meta_L+dead_acute"` bzw. `"Hyper_L+dead_acute"` → Blood frei + done ok. Erwartet: `HIDDEN`.
Ursache: Die rekonstruierte deutsche Keymap hat fuer Codes 197/199 auf Level 0 kein Symbol, auf Level 1 `Meta_L`/`Hyper_L` (pc:46–52). Der Oracle wertet Modifier am Level-0-Symbol aus (`input.rs:865–913`); Blood normalisiert den angeforderten Namen zum Modifier.
Fix: Modifier-Klassifizierung fuer die Guard-Auswertung aus dem Level-0-Symbol des aufgeloesten Codes ableiten (gleiche Konstruktion wie R3-4/A9), nicht aus dem Namen. Allgemein, nicht nur fuer Meta/Hyper: Faelle, wo Name und Level-0-Symbol divergieren, aus der Konstruktion ableiten und als Tests verankern.

### R5-3 (mittel) — Geshiftetes `dead_circumflex` bleibt faelschlich Tottaste
`planner.blood:598–624, 648`. Repro (Orchestrator-bestaetigt): `key "Shift+dead_circumflex"` und `"Shift_R+dead_circumflex"` → Blood `HIDDEN`. Erwartet: `Char('°')`, done erfolgreich. Code 41: Level 0 `dead_circumflex`, Level 1 `degree` (de:10; `input.rs:866–912` loest mit Shift das Level-1-Symbol auf). Direktformen `degree`/`°` funktionieren bereits.
Fix: Tottasten-Erkennung auf dem tatsaechlich aufgeloesten (Code, Shift)-Symbol: ist das aufgeloeste Symbol ein druckbares Nicht-Tot-Zeichen, wird `Char` daraus; `dead_*` nur, wenn das aufgeloeste Symbol selbst `dead_*` ist. Verallgemeinern (auch `dead_acute` geshiftet etc. aus der Konstruktion ableiten).

### R5-4 (niedrig) — Anzeige verliert Eintraege bzw. behaelt veraltete Aliasnamen
`planner.blood:508–537, 983–986`.
(a) `hold Shift_L+Shift_R` → unmittelbar `release`: erwartet Label `Release shift, shift`, Blood `Release shift`. Oracle dedupliziert das Anzeige-Label nicht ueber die beiden physischen Eintraege hinweg, sondern filtert nur vor dem Push (`tools.ts:331–332`).
(b) `hold ArrowUp` → `wait` → `done 1` → `sync ["Up"]` → `done 2` → `release`: Blood Label `Release arrowup`, obwohl `planner_state.held` bereits `["Up"]` meldet; erst `begin` liefert `Release Up`. Analog PgDn/PgUp/F5/Home/End.
Fix: Release-Label aus den aktuellen Held-Eintraegen (Anzahl inkl. Duplikate, Namen aus dem letzten Sync-Bericht) bilden; Bestaetigungsreihenfolge aus R4-4 bleibt massgeblich, wo kein Sync berichtet hat.

### R5-5 (niedrig) — Doppelte Modifier im Click-Label
`planner.blood:902–914`. Repro (Orchestrator-bestaetigt): `sync ["shift","ctrl","shift"]` → `begin` → Click mit `modifiers:["alt","shift"]` → Label `Click with shift+ctrl+shift+alt ...`. Erwartet: `Click with shift+ctrl+alt on "X" at 1,2`. Oracle dedupliziert die gesamte Anzeige-Liste per `new Set` (`tools.ts:297`, Ersterhalt-Reihenfolge).
Fix: Nur die Label-Liste deduplizieren (erste Occurrence behaelt Position); physische Multimenge unveraendert.

### Klaerpunkt `step_index` (Orchestrator-Entscheid)
`planner_done` mit `step_index:1.0`/`1e0` wird derzeit verweigert, `1` funktioniert (`stdio.blood:178`). Analog R3-2 (JSON-Zahlen sind in JS ein Typ): **Entscheid: ganzzahlige numerische Schreibweisen werden akzeptiert** (gleiche Pruefhilfe wie SSE-index: endlich, ganzzahlig, in Range); Bruch/Negativ/ausserhalb -> Fehler wie bisher. Der lexikalische `v`-Check (Protokoll §1.3) bleibt davon unberuehrt (formale Versionsdifferenzierung).

---

## Nachtrag A11 — Mistral-Re-Audit Runde 4 (REJECT, 1 Befund)

Orchestrator hat den Befund live reproduziert. Ueibrige Pruefung unauffaellig: 2200 Multimengen-Uebergaenge, 96 Modifier-Varianten, 400 Alias-Uebergaenge, A9 per libxkbcommon nachgebaut (130 Zeichenformen, 20 Shift-Paarungen), 3003 Fuzz-Requests ohne Crash/Leak.

### R5-6 — Kompatible Sync-Verfeinerung laesst Invalid-Flag kleben
`planner.blood:528–533, 721–723`. Repro (Orchestrator-bestaetigt): `sync ["Control_L"]` → `begin` → `key "v+ctrl"` planen (frei, `hard_guard_blocked:false`) → `sync ["ctrl"]` → `sync ["Control_L"]` → `planner_done 1` schlaegt fehl. Erwartet: `ok:true` — beide Syncs sind nach A8 kompatibel (Anzahl/Familie unveraendert, nur Informationsverfeinerung Known<->Unknown derselben Familie); zuletzt ist die identische physische Seite wieder bekannt und dedupliziert wie urspruenglich. Analog alt/super/shift vom Auditor bestaetigt.
Ursache: Der erste Kurzname-Sync setzt `pending[i].invalid=true`; der folgende kompatible Sync bricht die Neubewertung sofort ab, das Flag wird nie zurueckgenommen, obwohl die aktuelle Pruefung (Zeile 723) unter dem finalen `Control_L` wieder frei waere.
**Bindende Semantik (Orchestrator):** Sync-bedingte Invaliditaet ist zustandsabgeleitet, nicht gelatcht: bei jedem `planner_sync` wird die Gueltigkeit offener Schritte unter dem aktuellen Held-Glauben neu berechnet (frei -> Flag zuruecknehmen, blockiert -> setzen). Davon strikt getrennt bleibt der R2-1-Batch-Abbruch durch externe Guard-Text-Aenderungen (gelatcht bis `planner_begin`, da Guard-Zeile irreversibel mutiert). Regressionstests: Sequenz oben + Varianten alt/super/shift + Kontrolle: endet die Sequenz auf `Unknown` (blockierend), bleibt done verweigert.

---

## Nachtrag A12 — Mistral-Re-Audit Runde 5 (REJECT, 1 kritisch + 1 mittel + 1 Testbefund)

Orchestrator hat Befund 1 und 2 live reproduziert. Uebrige Pruefung unauffaellig (2200 Multimengen-Uebergaenge, 96 Modifier-Varianten, A9 per libxkbcommon bestaetigt, 5000 Fuzz-Requests). Astra-#2-Re-Audit Runde 5 laeuft noch (ggf. A13).

### R6-1 (kritisch) — `hold` loescht den letzten `Unknown`-Modifier
`planner.blood:261–287` (Verfeinerung 273–276), Dedup `planner.blood:732–747`. Repro (Orchestrator-bestaetigt): Guard vorbelegt `rm -rf /x`; `sync ["ctrl"]` (Seite unbekannt); `begin`; `hold Control_L` planen+done; `key "h+ctrl"` → Blood frei + done ok. Erwartet: `DELETE`-Block — der Hold beweist nur, dass Control_L jetzt gehalten wird; war der unbekannte Modifier Control_R, haelt der Daemon beide Seiten, der Chord dedupliziert nur Control_L, Control_R macht `h` zu Back. Varianten: alt (`BackSpace+alt`->DELETE), super (->DELETE), shift (`Insert+shift`->HIDDEN). Mit zwei Unknown-Eintraegen blockieren die Kontrollfaelle bereits korrekt; die R5-1-Tests decken nur den Zwei-Eintraege-Fall.
**Bindende Hold-Semantik (Orchestrator):** `apply_held` fuer einen konkreten Code C:
- `Known(C)` vorhanden: keine Aenderung.
- `Unknown(Familie von C)` vorhanden und es gibt mindestens einen WEITEREN `Unknown` derselben Familie: genau einen davon zu `Known(C)` verfeinern (R5-1 bleibt erhalten: Anzahl gleich, ein Unknown bleibt guard-wirksam).
- Genau EIN `Unknown` der Familie vorhanden: diesen BEHALTEN und `Known(C)` zusaetzlich eintragen (Anzahl +1, fail-closed; ein spaeterer autoritativer Sync stellt die Anzahl wieder her und invalidiert ggf. offene Batches per Kompatibilitaetsregel).
- Kein passender Eintrag: `Known(C)` neu eintragen.
Fuer Kurzname-Holds gilt C = aufgeloeste Seite (links) analog. `release` einzelner Tasten symmetrisch pruefen (nur den bestaetigten physischen Code entfernen, nie einen Unknown pauschal mitloeschen).

### R6-2 (mittel) — `plusminus` und `EuroSign` fehlen in der Guard-Zeile
`planner.blood:644–669` (Rueckfall Mehrzeichen-Namen 660–663), daraus `Stroke::Other` 701–705. Repro (Orchestrator-bestaetigt): `key "plusminus"` planen+done; anschliessend Guard-Probe `(){|±|±&}` → Blood `blocked:false` (Zeile leer); erwartet `BOMB` (das `±` wurde committed). Ebenso `EuroSign` sowie `Shift+`/`Shift_R+` beider Tasten. Oracle-Konstruktion: `plusminus` Level 0 Code 118, Keysym 0xb1 (±); `EuroSign` Level 0 Code 435, Keysym 0x20ac (€); Uebernahme als `Char` via `typed.key_char()` (`input.rs:901–908`). Abgleich aller 474 kanonischen deutschen XKB-Namen ergab nur diese zwei Luecken.
Fix: Beide Symbole (Zeichen- und Wortform, plain und geshiftet) als druckbar mit ihren Unicode-Zeichen in die Aufloesung aufnehmen; aus der Konstruktion ableiten statt Einzel-Hack, Regressionstests inkl. Guard-Fortschreibung (Fork-Bomb- und Backspace-Proben des Auditors).

### R6-3 (Testbefund) — R5-6-Final-Unknown-Test ist vakuoös
`planner_tests.blood:971–989`, insb. 987–988: nach erfolgreichem `assert_done()` ist Schritt 1 committed; der abschliessende `complete(p,2)` scheitert zwangsläufig am Index, unabhaengig von der Sync-Invaliditaet. Verhalten selbst ist laut Auditor-NDJSON korrekt (offener Schritt + finaler Unknown -> verweigert).
Fix: Test auf einen noch offenen Schritt 1 mit finalem `Unknown` umstellen (`complete(p,1)`), der bei defekter R5-6-Logik rot wuerde.

---

## Nachtrag A13 — Astra-#2-Re-Audit Runde 5 (REJECT, 3 neue Befunde)

Orchestrator hat Befunde 1 und 2 live reproduziert. A12-Punkte (R6-1, R6-2, R6-3) vom Auditor bestaetigt (40 Zustandssequenzen: genau die 8 Einzel-Unknown-Faelle scheitern; R5-2-Variante `ISO_Level3_Shift+plusminus`/`+EuroSign` freigegeben statt `HIDDEN` wie die Zeichenformen). R5-1/R5-3/R5-5/R5-6, step_index, F/R2/R3/R4-Stichproben bestaetenigt.

### R6-4 (mittel) — Weitere gueltige XKB-Aliase invalidieren offene Batches
`planner.blood:173–191`. Repro (Orchestrator-bestaetigt): `hold L1` → `wait` → `done 1` → `sync ["F11"]` → `done 2` schlaegt fehl. Ebenso `L2`/`F12`, `SunPageUp`/`Prior`, `SunPageDown`/`Next`. Die Aliase haben identische Keysym-Werte (xkbcommon-keysyms.h:349 bzw. 3276; Kanonisierung input.rs:921–949). Alle vier kanonischen Kontrollfaelle (F11/F12/Prior/Next selbst gehalten) funktionieren.
Fix: Alias-Kanonisierung vollstaendig auf Keysym-Ebene fuehren (alle vom Oracle unterstuetzten Aliase mit identischem Keysym-Wert als gleicher physischer Code, nicht nur die Navigationstasten aus R4-3). Aus der input.rs-Aliaslogik ableiten; Tests fuer die vier Paare in beide Richtungen.

### R6-5 (niedrig) — Bestaetigter Hold ueberschreibt bestehende Sync-Anzeigenamen
`planner.blood:815–825`. Repro (Orchestrator-bestaetigt): `sync ["Control_R"]` → `begin` → `hold Shift_L` → `done 1` → `release` → Label `Release ctrl, shift`. Erwartet: `Release Control_R, shift` (der Sync-Name des bestaetigten Eintrags bleibt; ohne `done 1` stimmt das Label). Analog `["Shift_R","Page_Up"]` -> `shift, Prior` statt erhaltener Namen.
Ursache: `held_labels()` vergleicht die vollstaendigen Listen; sobald ein zusaetzlicher Eintrag bestaetigt wird, rekonstruiert es saemtliche Namen statt nur den neuen Eintrag zu ergaenzen.
Fix: Anzeige-Namen pro bestaetigtem Eintrag erhalten (Sync-Name hat Vorrang fuer den von ihm berichteten Eintrag, R4-4/R5-4b-Semantik bleibt); ein neues `done` darf nur den von diesem Schritt betroffenen Eintrag benennen/ergaenzen, nie die uebrigen Namen neu ableiten.

### R6-6 (mittel) — R5-2-Symbolaufloesung nur als Sonderfall statt allgemein
`planner.blood:159–164, 679–685`: `level0_key()` enthaelt nur `meta_l`/`hyper_l`, `resolved_key()` zwei Tottastenpaare. Konkrete Beispiele bestehen, die in A10 geforderte allgemeine Zuordnung Code -> Level-0/Level-1-Symbol aus der german-Konstruktion fehlt (und R6-2 bestaetigt die unvollstaendige Abdeckung: `ISO_Level3_Shift+plusminus`/`EuroSign` werden freigegeben statt `HIDDEN` wie `±`/`€`).
Fix: Generelle Symboltabelle aus der fake::german-Konstruktion ableiten und im Code verankern (pro Code: Level-0-Symbol, Level-1-Symbol, Druckbarkeit/Unicode), und Modifier-Klassifikation, Tottasten-Aufloesung und Druckbar-Erkennung ausschliesslich daraus speisen; Sonderfall-Listen entfernen. Verifikation gegen die Konstruktion ueber alle kanonischen Namen (474) als Testmatrix im Bericht ausweisen (Differenzen = 0), inkl. `ISO_Level3_Shift`-Kombinationen fuer plusminus/EuroSign. (Nachtrag: Die Konstruktion liefert 480 kanonische Namen; die implementierte Matrix enthaelt bereits alle 480.)

---

## Nachtrag A14 — Astra-#2-Re-Audit Runde 6 (REJECT, 4 Befunde)

Orchestrator hat Befunde 1 und 2 live reproduziert; Befund 3/4 aus Auditor-Repros uebernommen (Code-Stellen geprueft). Bestaetigt: 480-Namen-Matrix, Hold-Variationen 0-3 Unknowns, R6-3-Test wirksam, Lint 0 Findings. Mistral-Re-Audit laeuft noch (ggf. A15).

### R7-1 (hoch) — `release` laesst unbekannte Modifier zurueck
`planner.blood:333–349`; der neue Regressionstest (`planner_tests.blood:1027–1038`) schreibt die Abweichung fest und ist zu korrigieren. Repro (Orchestrator-bestaetigt): `sync ["ctrl"]` → `begin` → `release {}` planen → `wait` planen → `done 1` → `sync []` → `done 2` schlaegt fehl; ohne zweiten Sync sperrt ein weiteres `begin` gewoehnliches `type` wegen vermeintlich gehaltenem Ctrl. Alle vier Kurzname-Familien reproduzieren; explizite Seiten-Kontrollen funktionieren.
Beleg: Der Planner erzeugt ausschliesslich `input.release` (ohne Teilmenge); der Daemon fuehrt dafuer unbedingt `release_all()` aus (session.rs:693–695; input.rs:267–271 entfernt saemtliche Eintraege). Die A12-Vorgabe fuer die Freigabe einzelner Tasten (R5-1-Kontext) wurde faelschlich auf die globale Freigabe uebertragen.
**Entscheid:** Ein bestaetigtes `release` (done) leert die gesamte Held-Multimenge — Known wie Unknown, Tasten wie Maeusebuttons. Geplantes (nicht bestaetigtes) Release veraendert den bestaetigten Stand weiterhin nicht (R3-1). Test aus planner_tests:1027–1038 auf diese Semantik umstellen.

### R7-2 (hoch) — U+0008 wird nicht als BackSpace aufgeloest
`planner.blood:207–220, 1622`. Repro (Orchestrator-bestaetigt): `key "a"` done → `key "\b"` done → Guard-Probe `(){|a|a&}` → Blood `BOMB`-Block; erwartet frei (Zeile geleert). Kontrollform `"BackSpace"` korrekt; auch mit `Shift_R` reproduziert.
Beleg: Einzelzeichen werden im Oracle direkt als Keysym uebernommen (`symbol()`: utf32_to_keysym, input.rs:921–925); `utf32_to_keysym(8) = 0xff08` (BackSpace, Code 14 Level 0); Guard `Back` entfernt ein Zeichen (guard.rs:203).
Fix: Einzelzeichen-Segmente konsequent ueber ihre Keysym-Identitaet aufloesen (wie Namen): Steuerzeichen erhalten ihre Sonder-Keysyms (u. a. U+0008->BackSpace, U+0009->Tab, U+000A/U+000D->Return, U+001B->Escape, U+007F->Delete) und danach Code/Level-Aufloesung und Stroke-Klassifikation wie benannte Tasten. Kanonische Matrix um Einzelzeichen-Formen (inkl. Steuerzeichen) erweitern.

### R7-3 (niedrig) — Sync-Anzeigenamen gehen bei offenem Hold verloren
`planner.blood:682, 1975`. Repro (Auditor): `sync ["Shift_R","Page_Up"]` → `begin` → `hold Control_L` planen → `sync ["Shift_R","Page_Up"]` (identisch) → `done 1` → `key q` → Label `Press q while holding shift+Prior+ctrl`. Erwartet: `Press q while holding Shift_R+Page_Up+ctrl`. Unmittelbar folgendes `release` zeigt korrekt `Release Shift_R, Page_Up, ctrl`; ohne den zweiten identischen Sync bleibt auch das Key-Label korrekt.
Ursache: Die vollstaendige Rekonstruktion mittels `held_names(p.physical)` im Key-Label-Pfad verliert die individuellen Sync-Namen, sobald ein offener Hold dazwischenliegt.
Fix: Anzeigenamen pro Held-Eintrag fuehren (Sync-Name je Eintrag, R6-5); Label-Pfade (Key-While-Holding wie Release) lesen ausschliesslich diese Eintraege, keine Rekonstruktion aus physischen Codes.

### R7-4 (niedrig) — XKB-Aliase mit `XF86_`-Praefix bleiben unkanonisiert
`planner.blood:187–205, 1166`. Repro (Auditor): `sync ["XF86_AudioMute"]` → `begin` → `wait` → `sync ["XF86AudioMute"]` → `done 1` schlaegt fehl (beide Richtungen); alle 294 kanonischen XF86-Namen besitzen eine akzeptierte Unterstrichvariante (identischer Keysym 0x1008ff12, Code 113, Level 0). Diese Tasten sind als Chord nicht regulär haltbar (`is_holdable`, input.rs:850–855) — der Befund betrifft die Sync-Vergleichs-Kanonisierung (R6-4-Vollstaendigkeit), nicht die Chord-Ausfuehrung.
Fix: Kanonisierung auf Keysym-Ebene um die XF86-Schreibvarianten erweitern (`XF86_<Rest>` ≡ `XF86<Rest>`, kanonisch ohne den Unterstrich nach XF86) fuer Sync-Vergleich und Namensaufloesung; Matrix aller 294 Paare in beiden Richtungen als Test ausweisen. Generell aus der Keysym-Tabelle ableiten statt Einzelpaare.

---

## Nachtrag A15 — Mistral-Re-Audit Runde 6 (REJECT, 1 Befund = R7-3-Variante)

Orchestrator hat den Befund live reproduziert. Uebrige Pruefung unauffaellig: 480/480 Symbol-Matrix, 454 Alias-Lookups, 182 Szenarien/1522 Requests, R6-3 am Binary bestaetigt, Lint 0 Findings.

### R7-3 (Ergaenzung, Key-/Click-Label-Pfad) — Kompatible Syncs ueberschreiben Anzeigenamen bei offenem Hold
`planner.blood:682`. Repro (Orchestrator-bestaetigt): `sync ["Page_Up"]` → `begin` → `hold Control_L` bestaetigen → `begin` → `hold Shift_L` + `wait` planen (offen) → kompatibler `sync ["Page_Up","Control_L"]` → `key "x"` Label `Press x while holding Prior+ctrl+shift`; Click-Label analog `Click with Prior+ctrl+shift ...`. Erwartet (A13/R6-5): `Page_Up+Control_L+shift` in beiden Labels; das unmittelbar folgende Release-Label ist mit `Release Page_Up, Control_L, shift` bereits korrekt.
Ursache: Durch den offenen Hold gilt nach Neuberechnung `p.physical != p.confirmed`; Zeile 682 ersetzt dann saemtliche Namen durch `held_names(p.physical)` (Page_Up->Prior, Control_L->ctrl), waehrend `held_labels()` weiterhin `p.labels` nutzt.
Fix: Einheitliche Anzeige-Namen-Quelle fuer alle Label-Pfade (Key-While-Holding, Click/Drag-With, Release): Namen pro Eintrag aus den Sync-Berichten (`p.labels`-Semantik), neue/geplante Eintraege ergaenzen nur ihre eigenen Namen; keine Rekonstruktion aus physischen Codes in irgendeinem Label-Pfad. Tests: Sequenz oben (alle drei Labels) plus die A14-R7-3-Sequenz.

---

## Nachtrag A16 — Astra-#2-Re-Audit Runde 7 (REJECT, 3 Befunde)

Orchestrator hat alle drei Kernfaelle live reproduziert (U+0085-Fall mit JSON-Escape `\u0085` im Auditor-Material). Bestaetigt: R7-1 (192 Variationen), R7-2-Regelwerk ausser LF, R7-3/A15 (84 Szenarien), R7-4 (588/588), step_index, 480-Namen-Matrix. Mistral-Re-Audit laeuft noch (ggf. A17).

### R8-1 (hoch) — U+0085 (NEL) muss per Rust-Trim entfernt werden
`planner.blood:91–93, 149–152, 190–196, 1912–1922`. Repro (Auditor, Orchestrator-bestaetigt): unklares `type` mit `target:{}` (refusing/refused gesetzt) → `begin` → `key "\u0085Return"` → Blood: `hard_guard_blocked:false`, `run` vorhanden, `done 1` erfolgreich; erwartet Enter-Sperre (AGENTS §3/A14). Kontrolle: nach bestaetigtem `key "a"` entfernt `"\u0085BackSpace"` das Zeichen nicht (Guard-Probe unveraenderte Zeile); erwartet Backspace-Wirkung.
Beleg: Oracle `chord()` trimmt Segmente per Rust `str::trim` (input.rs:812), und Rust `char::is_whitespace` schliesst U+0085 ein. Blood nutzt `js_trim`/`js_space`, das U+0085 ausdruecklich ausschliesst (JS-Semantik gehoert zu target/plain, nicht zur Chord-Segment-Normalisierung).
Fix: Fuer die Chord-Segment-Aufloesung (Senderseite der Segment-Normalisierung vor `resolve_id`: fuehrende/abschliessende Rust-Whitespace-Zeichen entfernen - Rust-`is_whitespace`-Menge inkl. U+0085) eine eigene `rust_trim`-Semantik verwenden und in physischer Aufloesung UND Submit-/Stroke-Erkennung identisch anwenden. `js_trim` bleibt fuer die JS-Semantik-Pfade (target-Normalisierung) unveraendert. Tests: `\u0085Return`, `\u0085BackSpace`, ferner Rust-Whitespace am Segmentende und in Modifier-Segmenten (`"\u0085ctrl+a"`-Formen aus der Konstruktion ableiten).

### R8-2 (mittel, blockierend fuer Paritaet) — Whitespace-only-Segmente sind ungueltige Chords (A14-Korrektur)
`planner.blood:190–193, 1590–1597`; Bestandstest `planner_tests.blood:1729–1738` ist mitzukorrigieren. Nach bestaetigtem Terminal-`type "a"`: `keys` = `"\n"`, `"\r"`, `"\t"`, `" "`, `"Shift_R+\n"`, `"Shift_R+\t"` — Oracle `chord()` schlaegt fehl (Segment wird leer getrimmt, `keysym_from_name("")=0`, Fehler vor Stroke-Auswertung bei input.rs:864 und vor Guard-Mutation in session.rs:677); Blood bestaetigt erfolgreich und schreibt Guard/Terminalzeilen fort (Tabelle des Auditors: done ok, Terminalzeilen danach 0/1).
**Entscheid (Orchestrator, A14 wird korrigiert):** Ein Chord, dessen Segment nach Rust-Trim leer ist, ist als GANZER Chord ungueltig: kein ausfuehrbarer `run`-Effekt, kein `done`-Commit, keine Guard- oder Terminalzeilen-Fortschreibung. Darstellung im bestehenden Fehler-Idiom des Planners fuer unaufloesbare Key-Namen waehlen (Schritt-Fehler ohne run), solange done verweigert bleibt. Die vorsorgliche Refusal-Sperre (A14) bleibt unberuehrt (sie greift zusaetzlich bzw. vorgelagert). Unabhaengig davon bleibt LF als Keysym `Linefeed` (0xff0a, Code 101) ohne Enter-Stroke richtig - relevant nur noch fuer nicht-leer getrimmte Segmente, die es enthalten.
Regressionstests: alle sechs Auditor-Faelle (done verweigert, Guard-Zeile und Terminalzeilen unveraendert), plus `ctrl+\n`-Verbunchung und Space-als-Mittel-Segment.

### R8-3 (niedrig, Sync-Identitaet explizit entschieden) — XF86ScreenSaver != XF86Screensaver bei Sync-Berichten
`planner.blood:214–223, 254–259, 1086`. Repro (Orchestrator-bestaetigt): `sync ["XF86ScreenSaver"]` → `begin` → `wait` → `sync ["XF86Screensaver"]` → `done 1` erfolgreich. Erwartet: Batch-Invalidierung — zwei verschiedene physische Known-Codes (152 vs. 581, Keysyms 0x1008ff2d vs. 0x10081245).
**Entscheid:** Sync-Identitaet ist physisch: explizite Sync-Namen werden ueber die Konstruktion mit ihrem exakten kanonischen Namen auf den physischen Code abgebildet (case-sensitive wie vom Daemon gemeldet) — nur echte Aliase (identischer Code/KeySym, z. B. die XF86_-Unterstrichvarianten aus R7-4) kollabieren. Die Chord-Namensaufloesung bleibt Oracle-`symbol()`-Semantik (case-insensitiv, beide Schreibweisen -> Code 581) unveraendert; die Trennung Sync-Identitaet vs. Chord-Symbol ist im Code zu verankern und zu kommentieren. Beide Tasten sind nicht holdable - der Befund betrifft nur die Sync-Semantik. Tests: beide Richtungen + AudioMute-Kontrolle (bleibt gueltig).

---

## Nachtrag A17 — Mistral-Re-Audit Runde 7 (REJECT, 2 Befunde)

Orchestrator hat den `é`-Fall live reproduziert (done ok statt Chord-Fehler). Uebrige Pruefung unauffaellig: R7-1, R7-3/A15, R7-4 (588 Faelle), 1201 Fuzz-Requests, Lint 0.

### R9-1 (= R8-2, bestaetigt + verschaerft) — Whitespace-Segmente mit Guard-Fortschreibung
Mistral bestaetigt A16/R8-2 vollumfaenglich und verschaerft: LF/CR leert in Blood die Guard-Zeile wie Return (Control-Backspace-Probe faengt danach nicht mehr ab), Tab/Space veraendern sie ebenfalls; zusaetzlich `tools.ts:173` trimmt diese Zeichen in der Planner-Schicht (literal LF/CR ist dort nicht `enter`, keine Enter-Sperre allein daraus). Matrixbeleg: 98 direkt mappbare, nicht getrimmte Einzelzeichen (Oracle-Konstruktion ueber alle Unicode-Skalare) vs. 102 in Blood — exakt die vier Extras U+0009, U+000A, U+000D, U+0020. A16/R8-2-Entscheid gilt unveraendert; die Matrix der direkt mappbaren Einzelzeichen ist als Regressionstest zu verankern (98er-Menge), inkl. der 20 Varianten (Padding/Shift/Ctrl/Whitespace als Modifier oder letztes Segment).

### R9-2 (mittel, neu) — Nicht direkt mappbare Einzelzeichen fallen als `Other` durch
`planner.blood:205, 1735, 1753`. Repro (Orchestrator-bestaetigt fuer `é`): `key "é"` → Blood `hard_guard_blocked:false` mit Run, `done` ok. Erwartet: Chord-Fehler. Die XKB-Konstruktion liefert fuer `é` den Keysym `eacute`, aber kein direkt drueckbares Tasten-Mapping (`find()` in input.rs:813–828 lehnt ab). Ebenso U+0000 (`NoSymbol`) und U+0001 (kein Mapping).
Ursache: Fallback in `key_spec()` uebernimmt das (kleingeschriebene) Zeichen als ID, `legacy_stroke()` klassifiziert als `Other` — eine bestaetigbare Ausfuehrung ohne Oracle-Entsprechung.
**Verallgemeinerter Entscheid (Orchestrator):** Jede Chord-Auflosung verlangt ein direktes Mapping aus der Konstruktion (`find()`-Semantik): Segment (Name oder Einzelzeichen) ohne Eintrag in der (Layout, Keysym)->Code-Tabelle macht den GANZEN Chord unguelitg (wie R8-2: kein Run-Commit, keine Guard-Fortschreibung, done verweigert). Der `Other`-Fallback fuer unaufloesbare Segmente wird entfernt. Regressionstests: `é`, U+0000, U+0001 als alleiniges Segment und in Kombinationen (`ctrl+é`), dazu Positiv-Kontrollen direkt mappbarer Zeichen (`ä`, `ß`, USD-Zeichen der 98er-Menge).

---

## Nachtrag A18 — Astra-#2-Re-Audit Runde 8 (REJECT, 3 Hoch-Befunde, eine Ursache: Kleinschreibung)

Orchestrator hat alle drei Faelle live reproduziert. Alle uebrigen Pruefbereiche (434 Codes, 454 Namen, 98 Einzelzeichen, Whitespace 1118, Sync 618, Rust-Trim 175) bestaetigt. Mistral hat Runde 8 bereits APPROVE gegeben; sein Urteil deckt diese Unicode-Kleinschreibungsfaelle nicht ab (seine Matrix enthielt die mutierten Namen/Vergleiche nicht) — Gate 2 bleibt bis zum APPROVE beider Seiten offen.

### R10-1 (hoch) — Ungueltige Chord-Namen mit U+0130 werden bestaetigt
`planner.blood:220, 1912`. Repro (Orchestrator-bestaetigt): Terminal-`type "a"` bestaetigt → `key "Lİnefeed"` (İ=U+0130) → Blood Run + `done` ok, Terminalzeile geloest. Erwartet: Chord-Fehler, kein Run, done verweigert, Zeile bleibt.
Beleg: Rusts `str::to_lowercase()` (input.rs:926) bildet U+0130 vollstaendig auf `i\u0307` ab; `keysym_from_name("li\u0307nefeed")` ergibt 0, fuer `linefeed` 0xff0a. Blood nutzt einfache Kleinschreibung (İ->i) und loest falsch auf. Auditor-Matrix: 177 entsprechend mutierte Tabellennamen — 177 Runs, 176 Commits (inkl. `hold "Shİft_L"` mit falschem Shift-Zustand, `KP_Multİply` schreibt `*` in die Guard-Zeile).
Fix: Namens-Normalisierung fuer die Chord-Aufloesung mit voller Kleinschreibung (U+0130 -> `i` + U+0307; Final-Sigma-Regel wie Rust/JS) statt einfacher; danach Tabellen-Lookup wie bisher (kein Treffer -> ungueltiger Chord gemaess A17). Gilt fuer die Daemon-Schicht (`symbol()`-Aequivalent) UND die Planner-Schicht (`split()` in tools.ts:173 nutzt JS-`toLowerCase` auf dem ganzen Keys-String vor dem Split — Submit-/Alias-Erkennung analog). Die gueltige Einzelzeichen-Sonderregel (Einzelzeichen-Segment `İ` via utf32_to_keysym, z. B. `ctrl+İ`) bleibt erhalten und ist per Test zu sichern.
Regressionstests: `Lİnefeed`-Fall mit Guard-/Terminalzeilen-Probe, `hold "Shİft_L"` (kein Shift-Zustand), `KP_Multİply` (kein `*` in der Zeile), Matrix der 177 mutierten Namen aus der Konstruktion.

### R10-2 (hoch) — `plain()`-Vergleich: falsche Fokus-Uebernahme und falsche Ablehnung korrekter Paare
`planner.blood:129, 1983`. Repro (Orchestrator-bestaetigt): `click {target:"İ"}` bestaetigt → `begin` → `type {target:"i"}` unplatziert → Blood uebernimmt `[1,5]` und gibt frei; erwartet Fehler + refusing/refused gesetzt. Ebenso `ΟΣ` vs. `οσ` faelschlich gleich; die korrekten Paare `İ`/`i\u0307` und `ΟΣ`/`ος` werden umgekehrt abgewiesen. In safe und full reproduziert.
Beleg: `plain()` ist in tools.ts:423 JS-`toLowerCase` (Voll-Mapping: İ -> `i\u0307`, kontextsensitives Final-Sigma Σ->ς am Wortende) plus Trim/Collapse; Vergleich in tools.ts:272–277. Bloods einfache Kleinschreibung bildet İ->i und Σ->σ ausnahmslos.
Fix: `plain()` mit voller JS-Kleinschreibung implementieren: pro Zeichen einfache Lowercase-Zuordnung, AUSNAHME U+0130 -> zweizeichiges `i\u0307`, und U+03A3 (Σ) -> U+03C2 (ς) wenn ein cased letter vorangeht und kein cased letter folgt (jeweils unter Ignorieren case-ignorabler Zeichen, JS-Spezifikation Final_Sigma). Uebrige Normalisierung (Trim, Whitespace-Collapse) unveraendert.

### R10-3 (hoch) — Abgelehnter Text wird durch Kleinschreibungs-Differenz nicht erkannt
`planner.blood:1844` (stdio dont), `planner_decline {unplaced_texts:["İ"]}` → `type {text:"i\u0307", target/x/y gesetzt}` → Blood kein `ask`, Commit erfolgreich; erwartet `ask: "You declined this text before."` (loop.ts:414–421, declined-Text-Vergleich ueber `plain()`; Anwendung loop.ts:506). Ebenso `ΟΣ`/`ος`. Beide Modi betroffen.
Fix: Durch R10-2 (`plain()` mit Voll-Kleinschreibung) mitbehandelt — declined_texts- und typed.text-Vergleich nutzen ausschliesslich `plain()`. Regressionstests fuer beide Paare in beiden Richtungen (decline `İ` / type `i\u0307` und umgekehrt; decline `ΟΣ` / type `οσ` muss NICHT matchen, type `ος` muss matchen).

Gemeinsamer Fix-Kern: eine `full_lower`-Praenormierung (U+0130-Expansion + Final-Sigma) als einzige Kleinschreibungs-Quelle fuer Chord-Namen (beide Schichten) und `plain()`; die Rust-Trim-Semantik (R8-1) und JS-Trim-Semantik (plain) bleiben getrennt.
