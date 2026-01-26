# Zuma Deluxe HD — Linux build

![Language](https://img.shields.io/badge/language-C-blue)
![Platform](https://img.shields.io/badge/platform-Linux-orange)
![Status](https://img.shields.io/badge/status-experimental-yellow)

Kurze Anleitung, um den Fork von *Zuma Deluxe HD* unter Linux zu kompilieren und auszuführen. Die Schritte sind bewusst kompakt gehalten — weiter unten sind Befehle und Hinweise.

Momentan sind noch keine fertigen Downloadbinaries oder Pakete vorhanden, da sich das Spiel noch in einer sehr frühen Phase befindet. Falls es diesbezüglich Änderungen geben sollte, werde ich es hier vermerken.

Inhaltsverzeichnis
- [Kurzbeschreibung](#kurzbeschreibung)
- [Voraussetzungen](#voraussetzungen)
- [Schnellstart](#schnellstart)
- [Wichtige Korrekturen](#wichtige-korrekturen)
- [CMake](#cmake)
- [Build & Start](#build--start)
- [Ordnerstruktur](#ordnerstruktur)
- [Lizenz](#lizenz)

## Kurzbeschreibung

Dieses Repository enthält den Quellcode von *Zuma Deluxe HD* mit Anpassungen für Linux. Das Original ist unter https://github.com/GalaxyShad/Zuma-Deluxe-HD/ zu finden

## Voraussetzungen

Installiere die benötigten Systempakete (Debian/Ubuntu):
# Zuma Deluxe HD — Build & Abhängigkeiten (Linux)

Kurzanleitung, um das Projekt unter Linux zu bauen und auszuführen. Konzentriert auf CMake/make und benötigte Bibliotheken.

## Voraussetzungen (Debian/Ubuntu)

Installiere die benötigten Pakete:

```bash
sudo apt update
sudo apt install -y build-essential cmake git libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libexpat1-dev libjpeg-dev libpng-dev
```

Zusätzlich benötigt das Projekt die proprietäre BASS-Audio-Bibliothek (nicht in Paketquellen):

- `libbass` (BASS) — Audio-Engine von un4seen. Lade das passende Linux-Paket von https://www.un4seen.com/files/ herunter und lege die Dateien in `lib/bass/`.
- `libbass_fx` (optional) — BASS-FX Erweiterungen (empfohlen für Musik/effekte). Ebenfalls in `lib/bass-fx/` ablegen.

Beispiel (Download & Entpacken):

```bash
mkdir -p lib
wget https://www.un4seen.com/files/bass24-linux.zip -O lib/bass-linux.zip
unzip lib/bass-linux.zip -d lib/bass
wget https://www.un4seen.com/files/bass_fx-linux.zip -O lib/bass-fx-linux.zip
unzip lib/bass-fx-linux.zip -d lib/bass-fx
```

Hinweis: Dateinamen und Links können sich ändern; prüfe die un4seen-Webseite.

## Build (CMake + make)

Empfohlene Schritte im Projekt-Root:

```bash
# Erstelle und betrete das Build-Verzeichnis
mkdir -p build && cd build

# Konfiguriere mit CMake
cmake ..

# Kompiliere (parallel)
make -j$(nproc)

# Starte das Spiel
cd bin
./ZumaHD
```

Wenn CMake Linker- oder Include-Fehler wegen `lib/bass` auftreten, passe `CMakeLists.txt` an oder setze `LD_LIBRARY_PATH` auf das entsprechende `lib/bass`-Verzeichnis.

### Optional: Debug / ASan-Build

Für Debugging mit AddressSanitizer kannst du eine Debug-Konfiguration nutzen:

```bash
cmake -DCMAKE_BUILD_TYPE=Debug -DASAN=ON ..
make -j$(nproc)
```

(Die CMake-Optionen hängen von der vorhandenen `CMakeLists.txt` ab; ggf. `CFLAGS`/`CXXFLAGS` erweitern.)

## Wichtige Hinweise

- `content/` enthält Level, Bilder und Sounds. Stelle sicher, dass `engine.contentPath` korrekt auf dieses Verzeichnis zeigt (Standard: `content/`).
- Manche Bilder/Level-Dateien sind im Projekt unter `build/bin/content` erwartet — falls nötig, erzeuge symbolische Links im `build/bin`-Verzeichnis:

```bash
cd build/bin
ln -s ../../content content
```

- Auf einigen Systemen sind zusätzliche dev-Pakete (z.B. `libasound2-dev`) für Audio nötig.

## Fehlerbehebung

- `git pull` vor `git push`: Wenn `git push` abgelehnt wird, führe `git pull --rebase origin main` aus und pushe danach.
- Linker-Fehler: Prüfe, ob `lib/bass` korrekt installiert und in `LD_LIBRARY_PATH` oder `/usr/local/lib` vorhanden ist.

## Ordnerübersicht

- `src/` — Quellcode
- `content/` — Spielinhalte (Levels, Bilder, Sounds)
- `lib/` — Drittanbieter-Bibliotheken (z. B. `lib/bass`)
- `build/` — Build-Ausgabe

## Lizenz

Siehe Datei: [LICENSE](LICENSE)

---

Wenn du möchtest, erstelle ich noch eine kurze Checkliste mit genauen Paketnamen für andere Distributionen (Fedora, Arch).


