# Lokales Testpaket für Ubuntu 26.04 amd64

Privater Gate-8b-Teststand vom 31.12.2026. Die App meldet 0.1.0-blood.
Das Paket ist auf diesen Rechner zugeschnitten. Keine Gate-Freigabe.

## Installation und Start

Die App benötigt auch für CLI-Aufrufe die vorhandene Datei
`/usr/local/lib/libwgpu_native.so`. Das Installationsskript prüft vor dem
Entpacken die lokale SHA-256-Summe
`be0d8270dd9d78e1039eeb413ee21be8a89776a752e56d6b0f57eefbbc2d749c`.
Die Datei stimmt mit der lokalen Kopie mit Git-Tag v29.0.1.1 überein.
Für diese Kopie fehlen ein unabhängiger Herkunftsnachweis und vollständige
Lizenzbelege. Sie bleibt außerhalb des Pakets und der Paketverwaltung.
Bei fehlender oder abweichender Datei bricht die Installation ab.
Der Hash prüft den Stand einmalig. Die Bibliothek ist auf diesem Host
benutzereigen und veränderbar. Nur im vertrauenswürdigen lokalen Konto
verwenden, die Programme niemals mit sudo oder als anderer Nutzer starten.

Vom Projektverzeichnis aus installieren und später bei Bedarf entfernen:

```sh
sudo apt install ./target/bloody-stoop_0.1.0~blood+gate8b.20261231.1_amd64.deb
# Nach Beenden des Daemons bei Bedarf
# sudo apt remove bloody-stoop
```

In einem Terminal der GNOME-Wayland-Sitzung als normaler Benutzer starten:

```sh
bloody-stoop-desktop daemon
```

In einem zweiten Terminal derselben Sitzung prüfen:

```sh
bloody-stoop-app status --json
bloody-stoop-app --help
```

Ohne erreichbaren Daemon ist `unavailable` mit Exit 1 zu erwarten, im
Ruhezustand `idle` mit Exit 0. Strg+C im ersten Terminal beendet den Daemon.
Es gibt keinen Autostart. Der Socket liegt in
`$XDG_RUNTIME_DIR/bloody-stoopd/daemon.sock` (0700 für beide Verzeichnisse,
0600 für den Socket). Der NDJSON-Core `/usr/bin/bloody-stoop` liegt neben
der echten App. Alle drei Programme sind reguläre Dateien mit Modus 0755.
Die interne Hilfe nennt die App verkürzt `bloody-stoop`. Für alle dort
gezeigten App-Befehle einschließlich `kill` immer `bloody-stoop-app` verwenden.
Das Paket installiert keine Modelle, Zugangsdaten oder Konfigurationen.

Ohne Argumente verwendet die GUI simulierte Modell- und Desktop-Backends.
Für echte Aufgaben dient die Text-CLI mit separatem Daemon. Desktopzugriff
setzt eine geeignete GNOME-Portal-, PipeWire- und ggf. XWayland-Sitzung
voraus. Mikrofoneingabe benötigt pw-record aus pipewire-bin. Ein externer
Provider kann Bildschirmdaten erhalten. Nur bewusst zustimmen. `--yes`
kann die Zustimmung für Provider und kanonischen Host dauerhaft speichern,
selbst wenn später der Sitzungsstart fehlschlägt. Aktionsfreigaben bleiben
separat. Jobs laufen synchron. Reale Eingaben, Portal, GUI und externe
Provider sind durch den Pakettest nicht geprüft.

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
Workspace und baut drei Einstiegspunkte. dpkg-shlibdeps ermittelt die
Versionsgrenzen aus den ELF-Symbolen (hier u.a. libc6 >= 2.43).
SOURCE_DATE_EPOCH ist standardmäßig auf den 31.12.2026 UTC gesetzt.
Vor Ausgabe prüft das Skript das entpackte Archiv mit privatem HOME und
XDG-Laufzeitverzeichnis, Core-Initialisierung und Status vor und nach
dem Start eines isolierten Daemons. Es installiert nichts.
