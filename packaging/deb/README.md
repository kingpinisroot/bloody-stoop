# Lokales Testpaket für Ubuntu 26.04 amd64

Stand 31.12.2026, die App meldet `0.2.0-blood`. Das Paket ist auf diesen
Rechner zugeschnitten und kein allgemeines Release.

## Installieren

```sh
sudo apt install ./target/bloody-stoop_0.2.0~blood+local.20270102.1_amd64.deb
```

Das aktualisiert auch eine vorhandene Version 0.1.0. Läuft deren Dienst noch,
zeigt das Fenster „Log out and back in to finish the update“ und nimmt bis zur
nächsten Anmeldung keine Aufgaben an. „Stop everything“ wirkt trotzdem.
Entfernen: `sudo apt remove bloody-stoop`. Einstellungen unter
`~/.config/bloody-stoop` bleiben dabei liegen.

Die App braucht `/usr/local/lib/libwgpu_native.so`, auch für die
Kommandozeile. Die Installation prüft einmalig die SHA-256-Summe
`be0d8270dd9d78e1039eeb413ee21be8a89776a752e56d6b0f57eefbbc2d749c`
(entspricht der lokalen Kopie mit Git-Tag v29.0.1.1) und bricht ohne passende
Datei ab. Herkunft und Lizenz dieser Kopie sind nicht unabhängig belegt,
deshalb liegt sie nicht im Paket. Sie gehört dem Benutzer und ist veränderbar.
Die Programme nie mit sudo oder als anderer Nutzer starten.

## Starten

1. „bloody-stoop“ im App-Menü öffnen. Das Fenster startet den Dienst selbst
   oder benutzt den schon laufenden.
2. Unter **Providers** einen Anbieter einrichten. Schlüssel landen nur in
   `~/.config/bloody-stoop/.env` (Modus 0600).
3. Aufgabe eintippen, Enter. Vor dem ersten Bildschirmfoto an einen entfernten
   Anbieter fragt das Fenster nach und nennt Empfänger und Speicherort der
   Zustimmung. Sie gilt nur für diesen Anbieter und diese Adresse und lässt
   sich unter Providers zurückziehen.
4. In GNOMEs Dialog **Allow Remote Interaction** einschalten, Bildschirm
   wählen, Share. Ohne diesen Schalter wird nichts eingegeben.
5. Riskante Schritte fragen als GNOME-Benachrichtigung einzeln nach. Die
   Zustimmung zu Bildschirmfotos erlaubt keine Aktion.

**Anhalten:** „Stop everything“ oder Strg+K sperren jede Eingabe. Esc bricht
nur die Aufgabe ab. Im App-Menü gibt es per Rechtsklick ebenfalls „Stop
everything“, im Terminal `bloody-stoop-app kill`. Nicht `bloody-stoop kill`:
Das ist der Core, er kann nichts anhalten. Die Sperre übersteht Neustarts von
Fenster und Dienst und wird im Fenster oder mit `bloody-stoop-app unlock`
aufgehoben, frühestens nach 1,5 Sekunden.

## Grenzen

- Nach einer Freigabe mit Bildschirm stellt GNOME sie bis zum Abmelden ohne
  neue Frage wieder her, auch ohne „Remember This Selection“. Reine
  Eingabesitzungen (Sofortbefehle wie „scroll down“) fragen jedes Mal.
- `xdg-desktop-portal` 1.21.1 kann sich selbst blockieren, wenn sich während
  des Sitzungsstarts gerade ein anderes Programm vom D-Bus abmeldet. Dann wird
  nichts eingegeben und das Fenster meldet „GNOME's screen sharing service did
  not respond“. Hilft ein zweiter Versuch nicht: ab- und wieder anmelden.
- Eine Aufgabe zur Zeit. Keine Hintergrundjobs. Tasten oder Maustasten über
  mehrere Schritte halten geht nicht, das Modell bekommt das gesagt.
- Nach einer Ablehnung oder unklarer Eingabe endet die Aufgabe. Es gibt keinen
  automatischen zweiten Versuch.
- Modelltexte zeigt nur das Fenster. CLI, MCP und Sprache geben feste Texte aus.
- Zugriffsmodus und Schalter starten bei jedem Öffnen auf den sicheren
  Standardwerten.
- Das Fenster hört nicht zu. Spracheingabe gibt es mit `bloody-stoop-app voice`:
  „Stoop, scroll down“, immer mit dem Namen vorneweg.
- Sprachmodelle lädt die App nicht herunter. Sie gehören nach
  `~/.local/share/bloody-stoop/models` (`parakeet-ultra-Q8_0.gguf`,
  `silero-vad-v6.2-F32.gguf`, Piper-Stimmen als `.onnx` und `.onnx.json`),
  Piper selbst nach `~/.local/share/bloody-stoop/piper`. Links auf vorhandene
  Dateien reichen. Ohne Piper liest `spd-say` vor.
- `bloody-stoop-app voice --check` zeigt, was fehlt, und hört drei Sekunden zu,
  ob vom Mikrofon etwas ankommt. Dabei wird nichts gespeichert oder gesendet.

## Prüfen

`packages/app/tests/nested/session.sh` startet ein privates GNOME ohne
Verbindung zur eigenen Sitzung. Darin bedienen `window.py SZENARIO` das echte
Fenster samt GNOME-Dialogen mit einem örtlichen Test-Anbieter und `voice.py`
Piper und die Spracherkennung mit Attrappen für Mikrofon und Lautsprecher.
Ein echter Anbieter und der echte Bildschirm sind damit nicht geprüft.

## Erneut bauen

Im Repo-Root als normaler Benutzer `packaging/deb/build.sh` ausführen.
Das Skript nimmt den Projekt-Lock selbst. Es benötigt Blood 0.0.26
(#9278c48e) mit lokalem Paketbestand und Lizenzdateien, die WebGPU-Header
passend zur lokalen Bibliothek, die nativen Entwicklungsdateien des
Workspaces (u.a. GLib/GIO, PipeWire/SPA, X11/Xext/Xrandr, xkbcommon,
Cairo, Pango, HarfBuzz, Wayland, XCB, Fontconfig, FreeType), dpkg-dev,
binutils, util-linux und Python 3. Die generischen statischen Archive
von transcribe-cpp 0.6.0 und ggml werden gegen die lokale SHA256SUMS
geprüft. Falls sie fehlen, mit lokal vorhandenem gepinntem Quellstand
`flock /tmp/bloody-stoop-build.lock bash packages/voice/tools/build-transcribe.sh`
ausführen. Keine nativen CPU-Sonderbuilds verwenden.

Der Build arbeitet in einem neuen Verzeichnis unter target, prüft den
Workspace und baut drei Einstiegspunkte samt Starter und Symbolen. dpkg-shlibdeps ermittelt die
Versionsgrenzen aus den ELF-Symbolen (hier u.a. libc6 >= 2.43).
SOURCE_DATE_EPOCH ist standardmäßig auf den 31.12.2026 UTC gesetzt.
Vor Ausgabe prüft das Skript das entpackte Archiv mit privatem HOME und
XDG-Laufzeitverzeichnis, Core-Initialisierung und Status vor und nach
dem Start eines isolierten Daemons. Es installiert nichts.
