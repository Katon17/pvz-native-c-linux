<!--
  ┌───────────────────────────────────────────────────────────────────────┐
  │  pvz-native-linux-c — Copyright (C) 2026 Katon Bagaskoro              │
  │  Licensed under GNU GPL-3.0-or-later. See LICENSE.                    │
  │  Do NOT remove this notice. Do not re-upload under a different name.  │
  └───────────────────────────────────────────────────────────────────────┘
-->

[![build](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/build.yml/badge.svg)](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/build.yml)
[![attribution](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/attribution.yml/badge.svg)](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/attribution.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-x86__64%20Linux-informational)](docs/SPECIFICATIONS.md)
[![Launcher](https://img.shields.io/badge/launcher-C%2C%20no%20interpreter-555.svg)](src/)
[![Engine](https://img.shields.io/badge/engine-PvZ--Portable%200.2.7-green.svg)](https://github.com/wszqkzqk/PvZ-Portable)
[![Assets](https://img.shields.io/badge/assets-not%20included-critical.svg)](#legal)

# Plants vs. Zombies — Native Linux launcher (pure C)

🇮🇩 **Bahasa Indonesia**: [README.id.md](README.id.md)

A Linux launcher and asset manager for a **native, emulator-free build of
Plants vs. Zombies: Game of the Year**, built on the open source
[PvZ-Portable](https://github.com/wszqkzqk/PvZ-Portable) engine.

Point it at your own legally owned game — an ISO, a folder, or a ZIP — and it
reads the data straight out of it, writes the assets into your home directory,
installs a desktop entry with a proper icon, and runs the game as a **normal
native Linux program**. No Wine, no Proton, no emulator, no mounting, no root.

```
┌─────────────────────────────────────────────────────────────┐
│  your ISO / folder / ZIP                                    │
│            │                                                │
│            ▼                                                │
│  launcher (C, ~95 KB, no interpreter)                        │
│    ├── ISO9660 + Joliet reader   (src/iso.c)                │
│    ├── ZIP reader, deflate       (src/zip.c)                │
│    ├── PACK reader/extractor     (src/pak.c)                │
│    └── registry emulator         (src/regemu.c)             │
│            │                                                │
│            ▼                                                │
│  ~/.local/share/pvz-native/assets                           │
│            │                                                │
│            ▼                                                │
│  PvZ-Portable engine (patched)  ──►  SDL2 + OpenGL          │
└─────────────────────────────────────────────────────────────┘
```

---

## Skin Animation edition 0.9.3

A separate **PvZ Native - Skin Animation** edition adds support for the
PVZ2PAK skin by [JiangNanGame](https://github.com/jiangnangame/PVZ2PAK):

- Loads converted animation definitions and skin images, including the Dancing
  Zombie and Backup Dancer fixes; the user has confirmed these in-game.
- Adjusts the options layout and suppresses a conflicting loading-screen
  overlay for the matching skin animation.
- The prepared DEB and AppImage contain the skin, so a separate import is not
  needed. Both still require original game assets supplied by the user.
- Uses a separate profile so original game assets and saves are not overwritten.
  An existing skin and the saved Skin ON/OFF choice are preserved.

This edition has been exercised on Linux Mint by the user and through limited
headless tests; complete gameplay and every distribution have not been verified.
The ordinary launcher in this repository remains version **0.9.2**: the standard
CI and release workflows do **not** currently build the skin edition. Its engine
source and launcher changes are documented in [skin-animation/](skin-animation/).
No downloadable skin-edition release is implied by this commit.

PVZ2PAK's artwork and license belong to its authors, not this project's GPL;
see its [license](https://github.com/jiangnangame/PVZ2PAK/blob/master/LICENSE-ENGLISH.md).
Verify redistribution permissions and license terms before publishing a package
containing the skin. No original game assets are included in this repository.

## PvZ Native 0.9.6 — Dynamic Weather

The 0.9.6 edition adds changing daytime and nighttime conditions, including
clear skies, clouds, rain, storms, lightning and classic PvZ fog. Weather is
selected approximately every 30 seconds at normal game speed. Daytime conditions
are weighted more heavily; the blackout storm remains rare. Plants and zombies
can appear in front of the seed bank. Fog can change gameplay visibility.

| Sunny rooftop | Rain and fog on the rooftop |
|---|---|
| [![Sunny rooftop](docs/screenshots/weather-roof-sunny.jpg)](docs/screenshots/weather-roof-sunny.jpg) | [![Rain and fog](docs/screenshots/weather-roof-rain-fog.jpg)](docs/screenshots/weather-roof-rain-fog.jpg) |

These gameplay captures were supplied by the user. PvZ and mod artwork remains
the property of its respective rightsholders, not GPL-licensed project assets.
The edition requires original game assets supplied by the player. DEB, AppImage
and Flatpak builds have been prepared separately; committing the sources does
not itself publish downloadable release assets. The weather edition has been
exercised by the user, but full gameplay, audio, GPUs and all distributions are
not verified. Flashing lightning can affect photosensitive players. Build and
profile details: [weather-0.9.6](weather-0.9.6/README.md). Standard CI still
builds the ordinary launcher, not this edition.

## Sunlight & Moonlight preview 0.9.4

An experimental, separate edition adds warm rays and approximate animated
shadows by day, with blue moonlight at night. The user has exercised day and
night gameplay on Linux Mint; performance and all distributions are not verified.
It retains the bundled skin, requires your own original game assets, and uses a
separate profile. The effects can be disabled with `PVZ_SUNLIGHT_PREVIEW=0`.
Source patches and build notes are available in [skin-animation/sunlight](skin-animation/sunlight/).

| Daytime sunlight | Nighttime moonlight |
|---|---|
| [![Daytime sunlight](docs/screenshots/sunlight-day.jpg)](docs/screenshots/sunlight-day.jpg) | [![Nighttime moonlight](docs/screenshots/sunlight-night.jpg)](docs/screenshots/sunlight-night.jpg) |

These are user-provided gameplay screenshots; PvZ and mod artwork remain the
property of their respective rightsholders and are not GPL-licensed.

### Skin Animation screenshots

| Main menu | Almanac |
|---|---|
| [![Skin Animation main menu](docs/screenshots/skin-animation-menu.jpg)](docs/screenshots/skin-animation-menu.jpg) | [![Skin Animation Almanac](docs/screenshots/skin-animation-almanac.jpg)](docs/screenshots/skin-animation-almanac.jpg) |

These user-provided screenshots document the edition; PvZ and mod artwork remain
the property of their respective rightsholders and are not GPL-licensed.

---

## Screenshots

Both captures are from the same ThinkPad X270 running Linux Mint 22.3 XFCE at
1366×768, with **Fill Screen (16:9)** enabled — no black bars, no Wine.

| Main menu | Options: About + Cheats links |
|---|---|
| [![Main menu](docs/screenshots/menu.jpg)](docs/screenshots/menu.jpg) | [![Options](docs/screenshots/about.jpg)](docs/screenshots/about.jpg) |

The **About** and **Cheats** entries are real in-game links inside the engine's
own Options dialog, drawn by `patches/widescreen.patch` — not a separate GTK
window. The About panel credits the author and carries clickable Saweria and
Ko-fi buttons.

> **These screenshots contain Plants vs. Zombies artwork, © Electronic Arts
> Inc.** They appear here as factual captures of the software running, for
> documentation and review only. They are **not** part of the package, **not**
> licensed under the GPL, and **not** an offer to distribute game assets. See
> [NOTICE](NOTICE). Only real gameplay captures are accepted as contributions —
> never send artwork, `main.pak` contents, or asset files.

---

## Cheats

In game: **Options → Cheats**, the link directly under *Tentang / About*. It
opens a modal panel with two toggles that take effect immediately, mid-level:

| Toggle | Effect |
|---|---|
| **Sun tak terbatas** | Sun is topped back up to 9990 every frame (the engine's own cap) |
| **Tanpa cooldown** | Recharging seed packets become ready instantly |

Cheats are off by default. Turning one on changes the link label to
**Cheats (ON)** for the rest of the session, so it is always visible that help
is active.

While the panel is open, the option controls underneath it are hidden — not just
covered — because the engine draws child widgets after the dialog body. Click
outside the panel, or press **Esc**, to close it.

**What cheats do *not* touch:**

- **Progress.** Sun is per-level (`mSunMoney` lives in the board) and resets
  every level. Your coin balance, unlocked worlds and level progress are safe.
- **Achievements.** The engine has no cheat gate on achievements. Note that with
  unlimited sun, *Sunny Days* (collect 8000 sun) becomes effectively automatic —
  that is what the toggle does, not a bug.
- **The engine's own cheat flag.** The toggles deliberately do **not** set
  `mCheatKeys`: that flag belongs to the built-in level-select cheat and has
  unrelated side effects (a "Random" button in the seed chooser, survival clicks
  skipping stages).

The only trace is the `mHasUsedCheatKeys` marker the engine writes into your
profile; it changes one word in a log message if a reanimation ever fails to
load. Nothing else.

---

## Install

**Requirements:** x86_64 Linux, glibc ≥ 2.34. Built and tested on Linux Mint
22.3 (Ubuntu 24.04 base) and Debian 13. Full numbers in
[docs/SPECIFICATIONS.md](docs/SPECIFICATIONS.md).

1. Download `pvz-native_0.9.2_amd64.deb` from
   [Releases](https://github.com/Katon17/pvz-native-linux-c/releases).
2. Install it:

   ```bash
   sudo apt install ./pvz-native_0.9.2_amd64.deb
   ```

   `apt` pulls the dependencies in. There is no `libjpeg` dependency: the engine
   links libjpeg statically, which is what fixes the
   `error while loading shared libraries: libjpeg.so.62` failures of earlier
   builds.
3. Launch **Plants vs. Zombies** from your application menu. The first run opens
   a setup wizard; point it at your own ISO, folder, or ZIP.
4. Wish to remove it later? `sudo apt remove pvz-native`. Your assets in
   `~/.local/share/pvz-native` are left alone.

### Arch Linux / non-Debian distros — AppImage

The `.deb` package is for Debian/Ubuntu/Mint only. On Arch/CachyOS (and other
distros) you can use an AppImage: launcher, engine, and GTK3 in one file. Its
engine must already be patched so widescreen and the Cheats panel appear.

```bash
chmod +x pvz-native-0.9.2-x86_64.AppImage
./pvz-native-0.9.2-x86_64.AppImage
```

No AppImage yet? Build one — on Arch just
`sudo pacman -S --needed base-devel gtk3 zlib patchelf`, then
`./build-appimage.sh` (guide: [docs/BUILDING.md](docs/BUILDING.md) section 8).

Verify a download before installing:

```bash
sha256sum -c pvz-native_0.9.2_amd64.deb.sha256
```

### Flatpak (any distro)

A self-contained Flatpak bundle is available for any distro with Flatpak. The
launcher, patched engine (PvZ-Portable 0.2.7 + widescreen patch), libopenmpt,
and cabextract are all built from pinned sources; game assets are still not
included.

```bash
flatpak install --user ./pvz-native-0.9.2-x86_64.flatpak
flatpak run io.github.katon17.pvz-native
```

The bundle requires `org.freedesktop.Platform//26.08` from Flathub and points
Flatpak at Flathub so the runtime can be installed if missing. The first run
opens the setup wizard. The sandbox is granted `--filesystem=home` so the
wizard can read your ISO, ZIP, installer, or Steam folder.

To build the bundle yourself, see
[docs/BUILDING.md](docs/BUILDING.md) section 9. Flatpak user data stays inside
the sandbox: `~/.var/app/io.github.katon17.pvz-native/data/pvz-native/` for
assets, saves, and logs, and
`~/.var/app/io.github.katon17.pvz-native/config/pvz-native/` for settings.

### Where things live

| What | Path |
|---|---|
| Extracted assets | `~/.local/share/pvz-native/assets` |
| Save data (registry emulation) | `~/.local/share/pvz-native/saves/registry.regemu` |
| Logs | `~/.local/share/pvz-native/logs` |
| Widescreen preference | `~/.config/pvz-native/widescreen` |
| Launcher state | `~/.config/pvz-native/state.conf` |

---

## Why a launcher at all

The upstream engine is a binary that says "put `main.pak` and `properties/` next
to it". Fine for a developer; not fine for somebody who just wants to play. This
project handles the error-prone parts:

| Problem you would hit | What this launcher does |
|---|---|
| "Where does `main.pak` go?" | First-run wizard reads your source and writes the assets for you |
| Mounting an ISO needs `fuse`, `7z`, or root | **Built-in ISO9660 + Joliet reader** — no external tool, no mount, no root |
| The retail CD is an *installer*, not loose files | Reads the CAB **inside** the installer, so `main.pak` comes out of it without Wine |
| Old builds died with `libjpeg.so.62` | Engine links libjpeg **statically**; the build refuses to ship otherwise |
| 4:3 pillarbox on a 1366×768 panel | **Fill Screen (16:9)** inside Options, plus an in-game About & Cheats panel |

---

## Pure C, no interpreter

Since 0.7.0 the launcher is a single ~95 KB C binary. Nothing on the user's
machine runs Python — no `python3-gi`, no import graph, no module path to get
wrong. Python appears only in `tests/`, where it *drives* the tests against the
compiled binary.

| Your source | How it is read | External tool |
|---|---|---|
| **ISO** (`.iso`) | Built-in ISO9660 + Joliet reader (`src/iso.c`) | **none** |
| **ZIP** | Built-in ZIP reader, deflate via zlib (`src/zip.c`) | **none** |
| **Folder** (Steam / EA App / existing install) | Plain filesystem access | **none** |
| **Installer** (`.exe`) → CAB | `cabextract` subprocess (`src/assets.c`) | **`cabextract`** |

PopCap's GOTY 1.2.0.1073 installer uses **LZX** compression. Hand-writing an LZX
decoder is not worth the risk for a path used once, so that one case stays
delegated to `cabextract`, which is a declared package dependency — `apt`
installs it automatically. ISO, ZIP and folder sources never invoke it.

### What the package actually links

Honest list, because "fully static" would be a lie:

| Component | Runtime dependencies |
|---|---|
| Launcher (`usr/bin/pvz-native`) | GTK 3, zlib, glibc |
| Engine (`usr/lib/pvz-native/engine/pvz-portable`) | SDL2, libpng16, libopenmpt, zlib, glibc, libstdc++, libgcc_s — **libjpeg static** |

`build-deb.sh` enforces that list with a whitelist and aborts the build if the
engine ever grows a dependency outside it.

---

## Build from source

```bash
git clone https://github.com/Katon17/pvz-native-linux-c.git
cd pvz-native-linux-c

# 1. launcher
sudo apt install build-essential pkg-config libgtk-3-dev zlib1g-dev
make -C src CFLAGS="-O2 -Werror"
./src/pvz-native --doctor

# 2. engine: upstream PvZ-Portable 0.2.7 + patches/widescreen.patch
#    (full walkthrough, including the libjpeg static link, in docs/BUILDING.md)
sudo apt install cmake ninja-build libsdl2-dev libpng-dev libjpeg-dev \
                 libopenmpt-dev zlib1g-dev
git clone --depth 1 --branch 0.2.7 https://github.com/wszqkzqk/PvZ-Portable \
    /tmp/PvZ-Portable
cd /tmp/PvZ-Portable
patch -p1 < /path/to/pvz-native-linux-c/patches/widescreen.patch
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DJPEG_LIBRARY=/usr/lib/x86_64-linux-gnu/libjpeg.a
cmake --build build -j2
strip -o /path/to/pvz-native-linux-c/lib/pvz-native/engine/pvz-portable \
      build/pvz-portable

# 3. package
cd /path/to/pvz-native-linux-c
./build-deb.sh                     # -> release/pvz-native_<ver>_amd64.deb

# Alternative for Arch/non-Debian distros: a single AppImage file
./build-appimage.sh                # -> release/pvz-native-<ver>-x86_64.AppImage

# Flatpak bundle (all distros; needs flatpak + flatpak-builder)
./build-flatpak.sh                 # -> release/pvz-native-<ver>-x86_64.flatpak
```

`-DJPEG_LIBRARY=<path to libjpeg.a>` is the only incantation that works;
`CMAKE_EXE_LINKER_FLAGS="-Wl,-Bstatic -ljpeg"` does **not**, because of where
CMake places the flag. This cost a broken release once — see
[CHANGELOG](CHANGELOG.md) 0.7.0 and 0.8.0.

Tests need no game assets — the suites build synthetic `main.pak`, ISO and ZIP:

```bash
python3 tests/test_c_parsers.py     # pak, ISO9660, ZIP, registry round-trip
python3 tests/test_c_launcher.py    # setup, verify, engine launch, failure paths
```

---

## Documentation

Every document exists in **English** (default) and **Indonesian** (`.id.md`).

| Document | Contents |
|---|---|
| [docs/SPECIFICATIONS.md](docs/SPECIFICATIONS.md) · [🇮🇩](docs/SPECIFICATIONS.id.md) | Minimum & recommended specs — CPU, RAM, GPU, disk, drivers |
| [docs/BUILDING.md](docs/BUILDING.md) · [🇮🇩](docs/BUILDING.id.md) | Building the engine and the package from scratch |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) · [🇮🇩](docs/ARCHITECTURE.id.md) | Data flow, engine patch, design decisions |
| [docs/PROTECTION.md](docs/PROTECTION.md) · [🇮🇩](docs/PROTECTION.id.md) | License, copyright, rules for reusing this work |
| [AUTHORS/ai-assistance.md](AUTHORS/ai-assistance.md) · [🇮🇩](AUTHORS/ai-assistance.id.md) | **Full AI disclosure** — human author, models used, what it means |
| [SECURITY.md](SECURITY.md) · [🇮🇩](SECURITY.id.md) | Reporting vulnerabilities |
| [CONTRIBUTING.md](CONTRIBUTING.md) · [🇮🇩](CONTRIBUTING.id.md) | Contribution rules & commit style |
| [CHANGELOG.md](CHANGELOG.md) | Change history |
| [NOTICE](NOTICE) | Full legal statement |

---

## Legal

**This package contains no game assets.** Not one byte of PopCap/EA artwork,
audio, or data ships in the `.deb`.

- You must supply `main.pak` and `properties/` from a copy **you own** (Steam app
  3590, EA App, or the original CD).
- The asset wizard only copies files from your own storage into your own home
  directory. Nothing is uploaded anywhere.
- The bundled engine (`PvZ-Portable`) is an independent open source
  reimplementation by Zhou Qiankang, licensed **LGPL-3.0-or-later**.
- "Plants vs. Zombies" is a trademark of Electronic Arts Inc. This is an
  unofficial, non-commercial compatibility project, not affiliated with or
  endorsed by EA or PopCap.

See [NOTICE](NOTICE) for the full statement.

---

## Credits

**Author and maintainer: [Katon Bagaskoro (@Katon17)](https://github.com/Katon17)**
— launcher, asset wizard, engine patch, packaging, documentation, and every
decision about what ships.

Support the project:

[![Saweria](https://img.shields.io/badge/Saweria-saweria.co%2FKabako-orange.svg)](https://saweria.co/Kabako)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-ko--fi.com%2Fkatonbagaskoro-blue.svg)](https://ko-fi.com/katonbagaskoro)

### Built on the work of others

| Who | What |
|---|---|
| **Zhou Qiankang** ([@wszqkzqk](https://github.com/wszqkzqk)) | [PvZ-Portable](https://github.com/wszqkzqk/PvZ-Portable) — the actual reimplementation. This project is a launcher and a patch on top of it. |
| **PvZ-Portable contributors** | SexyAppFramework reimplementation, PACK/reanim readers, platform layer |
| **PopCap** | Original SexyAppFramework, released under a permissive license |
| **Larry Ewing** | Tux, the Linux mascot (CC-BY-SA 3.0) — used in the app icon badge |
| **SDL, libpng, libopenmpt, libjpeg-turbo, zlib** | The libraries the engine links |
| **Models listed in [AUTHORS/ai-assistance.md](AUTHORS/ai-assistance.md)** | Helped write code, docs, and debug reports (Claude, Gemini, GPT, Muse, Qwen, Hy, Kimi, Inkling, Grok, MiMo, DeepSeek, GLM, MiniMax, Step, Mistral, Beam, Spark, Nemotron, Solar, Ergo) |

The app icon uses Plants vs. Zombies artwork © Electronic Arts as its base, with
a Tux badge by Larry Ewing. It is a fan project identifier, not a claim of
endorsement. Details in [NOTICE](NOTICE) §3c.

---

## License

| Component | License |
|---|---|
| Launcher, wizard, packaging, tests, engine patch (`src/`, `patches/`, `tests/`, `build-deb.sh`) | **GPL-3.0-or-later** |
| Engine `PvZ-Portable` (third-party binary, patched) | **LGPL-3.0-or-later** |
| App icon | EA artwork + Tux (CC-BY-SA 3.0) — see [NOTICE](NOTICE) §3c |
| Game assets | **© Electronic Arts** — never distributed here |

Copyright (C) 2026 **Katon Bagaskoro**. Full text: [LICENSE](LICENSE). What you
may and may not do: [docs/PROTECTION.md](docs/PROTECTION.md). Legal statement:
[NOTICE](NOTICE).

**In short:** use it, modify it, ship your own fork — but if you distribute a
modified version you **must publish its source** under the same license and
**must keep the credit** to the original author. Do not use this project's name
or icon in a way that makes people think your fork is the official release.
