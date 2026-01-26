````markdown
# Zuma Deluxe HD — Linux build 🇬🇧

![Language](https://img.shields.io/badge/language-C-blue)
![Platform](https://img.shields.io/badge/platform-Linux-orange)
![Status](https://img.shields.io/badge/status-experimental-yellow)

Short instructions to compile and run the *Zuma Deluxe HD* fork on Linux. The steps are intentionally compact — concrete commands and notes appear below.

There are currently no prebuilt binaries or packages available; the project is still in an early phase. Any release information will be noted here.

Table of Contents
- [Short description](#short-description)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [Important fixes](#important-fixes)
````markdown
# Zuma Deluxe HD — Linux build 🇬🇧

![Language](https://img.shields.io/badge/language-C-blue)
![Platform](https://img.shields.io/badge/platform-Linux-orange)
![Status](https://img.shields.io/badge/status-experimental-yellow)

Short instructions to compile and run the *Zuma Deluxe HD* fork on Linux. The steps are intentionally compact — concrete commands and notes appear below.

There are currently no prebuilt binaries or packages available; the project is still in an early phase. Any release information will be noted here.

Table of Contents
- [Short description](#short-description)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [Important fixes](#important-fixes)
- [CMake](#cmake)
- [Build & Run](#build--run)
- [Project layout](#project-layout)
- [License](#license)

## Short description

This repository contains the source code of *Zuma Deluxe HD* with adjustments for Linux. The original project is available at https://github.com/GalaxyShad/Zuma-Deluxe-HD/

## Requirements

Install the required system packages (Debian/Ubuntu):

## Zuma Deluxe HD — Build & Dependencies (Linux)

Quick guide to build and run the project on Linux. Focused on CMake/make and required libraries.

## Prerequisites (Debian/Ubuntu)

Install the packages below:

```bash
sudo apt update
sudo apt install -y build-essential cmake git libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libexpat1-dev libjpeg-dev libpng-dev
```

Additionally, the project requires the proprietary BASS audio library (not available in distribution repositories):

- `libbass` (BASS) — audio engine by un4seen. Download the appropriate Linux package from https://www.un4seen.com/files/ and place the files into `lib/bass/`.
- `libbass_fx` (optional) — BASS-FX extensions (recommended for music/effects). Place these files into `lib/bass-fx/`.

Example download & extract commands:

```bash
mkdir -p lib
wget https://www.un4seen.com/files/bass24-linux.zip -O lib/bass-linux.zip
unzip lib/bass-linux.zip -d lib/bass
wget https://www.un4seen.com/files/bass_fx-linux.zip -O lib/bass-fx-linux.zip
unzip lib/bass-fx-linux.zip -d lib/bass-fx
```

Note: filenames and links may change; check the un4seen website.

## Build (CMake + make)

Recommended steps in the project root:

```bash
# create and enter the build directory
mkdir -p build && cd build

# configure with CMake
cmake ..

# compile (parallel)
make -j$(nproc)

# run the game
````markdown
# Zuma Deluxe HD — Linux build 🇬🇧

![Language](https://img.shields.io/badge/language-C-blue)
![Platform](https://img.shields.io/badge/platform-Linux-orange)
![Status](https://img.shields.io/badge/status-experimental-yellow)

Short instructions to compile and run the *Zuma Deluxe HD* fork on Linux. The steps are intentionally compact — concrete commands and notes appear below.

There are currently no prebuilt binaries or packages available; the project is still in an early phase. Any release information will be noted here.

Table of Contents
- [Short description](#short-description)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [Important fixes](#important-fixes)
- [CMake](#cmake)
- [Build & Run](#build--run)
- [Project layout](#project-layout)
- [License](#license)
- `lib/` — third-party libraries (e.g. `lib/bass`)
- `build/` — build output

## License

See file: [LICENSE](LICENSE)

---


````
