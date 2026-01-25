# Zuma Deluxe HD — Linux build

![Language](https://img.shields.io/badge/language-C-blue)
![Platform](https://img.shields.io/badge/platform-Linux-orange)
![Status](https://img.shields.io/badge/status-experimental-yellow)

Kurze Anleitung, um den Fork von *Zuma Deluxe HD* unter Linux zu kompilieren und auszuführen. Die Schritte sind bewusst kompakt gehalten — weiter unten sind Befehle und Hinweise.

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

```bash
# Paketlisten aktualisieren
sudo apt update
# Benötigte Pakete installieren
sudo apt install -y cmake libsdl2-dev libsdl2-image-dev libexpat1-dev git unzip wget
```

Für andere Distributionen passen die Paketnamen ggf. an.

## Schnellstart

1. Repo klonen

```bash
# In das Home-Verzeichnis wechseln
cd ~
# Repository klonen
git clone https://github.com/19nkn80/Zuma-Deluxe-HD.git
cd Zuma-Deluxe-HD
# Optional: Release-Tag auschecken
git checkout release-v0.1.0
```

2. BASS-Bibliotheken herunterladen (Audio)

```bash
# Bibliotheksverzeichnis anlegen
mkdir -p lib
# BASS herunterladen und entpacken
wget http://www.un4seen.com/files/bass24-linux.zip -O lib/bass-linux.zip
unzip lib/bass-linux.zip -d lib/bass
# BASS-FX herunterladen und entpacken
wget http://www.un4seen.com/files/z/0/bass_fx24-linux.zip -O lib/bass-fx-linux.zip
unzip lib/bass-fx-linux.zip -d lib/bass-fx
```

## Wichtige Korrekturen

Einige einfache automatische Korrekturen, die oft nötig sind:

```bash
# SDL_Image.h -> SDL_image.h (Groß-/Kleinschreibung)
find src/ -type f \( -name "*.c" -o -name "*.h" \) -exec sed -i 's/SDL_Image\.h/SDL_image.h/g' {} +

# Fehlt das min() Makro: in die betroffene Datei einfügen (Beispiel)
sed -i '1i #ifndef min\n#define min(a,b) ((a) < (b) ? (a) : (b))\n#endif\n' src/menu/MenuMgr.c

# Windows-Pfade (\\) -> Unix-Pfade (/)
find src/ -type f -name "*.c" -exec sed -i 's|\\\\|/|g' {} +
```

## CMake

Falls kein CMake vorhanden ist, siehe oben. Eine minimale `CMakeLists.txt` wird im Repo angeboten — für Anpassungen an Pfade zu lokalen `lib/bass` und `lib/bass-fx` prüfen.

> TIPP: Wenn Linker-Fehler zu mehrfachen Definitionen auftreten, hilft oft der Flag `-fcommon` in den C-Flags.

## Build & Start

```bash
# Build-Verzeichnis anlegen und betreten
mkdir -p build && cd build
# CMake-Konfiguration erzeugen
cmake ..
# Kompilieren (parallel mit allen Kernen)
make -j$(nproc)

# In das Ausgabeverzeichnis wechseln und Spiel starten
cd bin
./ZumaHD
```

Wenn Inhalte fehlen, können symbolische Links auf `content/` im Projekt-Root helfen:

```bash
# In build/bin wechseln und symbolische Links zu content erstellen
cd build/bin
for dir in ../../content/*/; do
  ln -s "$dir" "$(basename "$dir")"
done
```

## Ordnerstruktur (Kurz)

- `src/` — Quellcode
- `content/` — Spielinhalte (Levels, Bilder, Sounds)
- `lib/` — Drittanbieter-Bibliotheken (BASS, BASS-FX)
- `build/` — Build-Ausgabe

## Lizenz

Siehe Datei: [LICENSE](LICENSE)

---

Wenn du willst, kann ich noch:
- Screenshots oder GIFs in die README einfügen
- Badges für CI / Releases ergänzen

Sage kurz, ob du noch mehr Deko (z. B. farbige Emojis oder zusätzliche Badges) möchtest.


