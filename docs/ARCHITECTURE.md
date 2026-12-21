# Architecture & Data Flow

This document explains **how the parts of the project work together**, for
anyone who wants to modify or audit the code.

> **Bahasa Indonesia**: lihat [ARCHITECTURE.id.md](ARCHITECTURE.id.md)

---

## 1. Big picture

```
┌──────────────────────────────────────────────────────────────────┐
│  User                                                            │
│    ├── Application menu  ──► pvz-native (sh script)              │
│    ├── "Settings" menu   ─► pvz-native --settings                │
│    └── "About" menu      ─► pvz-native --about                   │
└──────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌──────────────────────────────────────────────────────────────────┐
│  /usr/bin/pvz-native      (C, ~90 KB, links libgtk-3 + zlib)     │
│    • parse arguments                                             │
│    • check whether assets are present                            │
│    • export PVZ_WIDESCREEN                                       │
│    • exec the engine, then read its log if it fails              │
└──────────────────────────────────────────────────────────────────┘
        │                              │
        │ assets missing               │ assets present
        ▼                              ▼
┌──────────────────────────┐   ┌──────────────────────────────────┐
│ wizard (same binary)     │   │ /usr/lib/pvz-native/engine/      │
│   • detect ISO/ZIP/EXE   │   │   pvz-portable  (static binary)  │
│   • src/iso.c src/zip.c  │   │   -resdir <assets>/              │
│   • cabextract for LZX   │   │   -savedir <saves>/              │
│   • verify               │   └──────────────────────────────────┘
```

---

## 2. Code layers

| Layer | Location | Language | Responsibility |
|---|---|---|---|
| **Entry point & CLI** | `src/main.c` | C11 | Argument parsing, engine launch, log-based failure diagnosis. |
| **Asset detection** | `src/assets.c` | C11 | ISO/ZIP/folder/installer detection, install, preflight audit. |
| **Format readers** | `src/pak.c`, `src/iso.c`, `src/zip.c` | C11 | `main.pak` table, ISO9660+Joliet, ZIP (deflate via zlib). |
| **Preferences** | `src/regemu.c` | C11 | Reads/writes the engine's `registry.regemu` binary format. |
| **GUI** | `src/gui.c`, `src/settings.c` | C + GTK3 | Wizard dialogs, progress window, Settings, About panel. |
| **Helpers** | `src/util.c`, `src/sha256.c`, `src/proses.c` | C11 | XDG paths, state file, SHA-256, subprocess. |
| **Packaging** | `build-deb.sh`, `packaging/debian/` | sh + dpkg | Builds `.deb` and `.tar.gz`, embeds the engine checksum. |
| **Engine** | `lib/pvz-native/engine/pvz-portable` | C++20 (binary) | PvZ-Portable — built separately, see §5. |
| **Tests** | `tests/test_c_*.py` | Python (driver only) | Synthetic pak/ISO/ZIP + end-to-end launcher runs. |

### Why C and not Python?

Because the launcher is a few thousand lines of binary-format parsing and GTK
calls, and it runs for exactly one second before handing over to the engine.
A Python interpreter start plus `gi` import costs more than the whole launcher.
Since 0.7.0 the package no longer depends on `python3`, `python3-gi`, or
`gir1.2-gtk-3.0` at all.

Python survives only in `tests/`, where it *drives* the C binary — it is not
part of the shipped package.

---

## 3. Asset data flow

Assets are **never** shipped inside the package. The flow is:

```
Source owned by the user         User data
────────────────────────         ──────────
ISO installer        ──┐
ZIP                  ──┤
Game folder          ──┼──► wizard ──► ~/.local/share/pvz-native/
Installer .exe       ──┘   (selective)     ├── assets/
                                            │   ├── main.pak
                                            │   └── properties/
                                            ├── saves/
                                            └── logs/
```

**Only two things are extracted:** `main.pak` and the `properties/` folder.
Everything else (the installer, the rest of the ISO) is neither copied nor
modified.

### Source detection

| Type | How it is detected |
|---|---|
| ISO 9660 | `CD001` magic at offset 0x8001; level-1 uppercase names handled (case-insensitive matching) |
| ZIP | `PK\x03\x04` magic |
| Folder | Check for the presence of `main.pak` + `properties/` |
| Installer `.exe` | CAB payload located via the `MSCF` magic inside the binary, then decoded by the built-in MSCF reader (NONE/MSZIP) or, for LZX/Quantum, by `cabextract -F "*main.pak"` |

**Pitfalls already handled:** a level-1 ISO stores folder names in uppercase
(`PROPERTIES/`), while the code expects `properties/`. All names inside an
archive are matched case-insensitively.

---

## 4. Preferences & state storage

| State | Location | Format |
|---|---|---|
| Assets | `$XDG_DATA_HOME/pvz-native/assets/` | binary (from the user) |
| Save games | `$XDG_DATA_HOME/pvz-native/saves/` | `userdata/` + `registry.regemu` |
| Logs | `$XDG_DATA_HOME/pvz-native/logs/` | text |
| Widescreen preference | `$XDG_CONFIG_HOME/pvz-native/widescreen` | `"1"` / `"0"` |
| Screen mode | `saves/registry.regemu` | custom binary, key `ScreenMode` |

### `registry.regemu` format

```
"REGEMU" | u16 version=1 | u32 numKeys |
  per key: u32 nameLen | name (utf-8) | u8 type | value
```

Type `4` = integer, `2` = float, `1` = empty key. Keys actually written by the
engine: `CustomCursors, InProgress, MusicVolume, Muted, PreferredX, PreferredY,
ScreenMode, SfxVolume, WidescreenStretch, WaitForVSync`.

Modified through `pvznative/display.py` (CLI) and `settings_gui.py` (GUI) — both
use the same functions, so there is no duplicated logic.

---

## 5. Engine patching

The engine is a **third-party binary** (PvZ-Portable, LGPL-3.0). We change
nothing without documenting it.

| File | Contents |
|---|---|
| `patches/widescreen.patch` | Full diff against upstream (886 lines), the source of our LGPL obligation. |
| `ENGINE_SHA256` in `build-deb.sh` | Checksum of the binary allowed into the package. The build fails on mismatch. |

**The rule we hold to:** if the patch changes, the checksum **must** be updated
in the same commit. This prevents an unknown binary from entering the package
without a trace.

> **Note on how the official release is built.** `build-deb.sh` points at the
> **unmodified upstream release** (`0.2.7`), not at a locally patched binary.
> The widescreen behaviour the patch describes is applied at runtime through
> `registry.regemu` and the `PVZ_WIDESCREEN` environment variable, so the
> shipped engine stays byte-identical to what upstream publishes and anyone can
> verify it with `curl | sha256sum`. See `docs/BUILDING.md` §3.7.

### What the patch changes

1. `GLInterface.cpp` — *stretch* branch in `UpdateViewport()` when
   `gWideScreenStretch` is active: the 800×600 canvas is stretched to fill the
   whole window (e.g. `0,0,1366,768`); normal mode keeps the centered 4:3
   viewport (`171,0,1024,768`).
2. `SexyAppBase.cpp` — reads `PVZ_WIDESCREEN` + registry key, default **on**.
3. `NewOptionsDialog.cpp/.h` — the "Fill Screen (16:9)" row, the About panel,
   the Cheats panel, and the donation buttons (`SDL_OpenURL`).
4. `Window.cpp` — syncs `mIsWindowed` with the actual SDL flag.
5. `LawnApp.cpp` — `SwitchScreenMode(..., true)` so mode changes are not ignored.

---

## 6. Render flow (why widescreen works)

```
LawnApp::Init
  mWidth = BOARD_WIDTH (800)
       │
       ▼
GLInterface::Init
  mWidth = mApp->mWidth
  glUniformMatrix4fv(ortho 0..800)        ← logical canvas stays 800×600
       │
       ▼
GLInterface::UpdateViewport()   ← PATCH POINT
  normal mode : viewport 171,0,1024,768   (4:3 pillarbox, centered)
  stretch mode: viewport 0,0,1366,768     (800×600 canvas stretched full 16:9)
       │
       ▼
glViewport(...) every frame
```

Gameplay stays at **5 lanes**. Only the mapping of coordinates to the screen
changes; grid logic, collisions, and lane count are untouched.

**A limitation you should know:** reanimation assets have a fixed 800×600
canvas. Adding lanes is therefore impossible without replacing assets — that
approach was tried and rejected.

---

## 7. GUI flow

```
pvz-native --settings
  └─ gtk_init_check()  (fall back to zenity/terminal if no display)
     ├─ read state: widescreen file, regemu_read_int("ScreenMode")
     ├─ show: 2 checkboxes + About panel + close button
     └─ actions:
          checkbox widescreen  → write ~/.config/pvz-native/widescreen
          checkbox fullscreen  → regemu_write_int("ScreenMode")
          About links          → gtk_show_uri_on_window() (clickable)
          (Tutup)              → exit
```

**Why every GUI function has a fallback:** the launcher must never die because
there is no display. Without `DISPLAY`/`WAYLAND_DISPLAY` it falls back to
zenity, then to plain stdin/stdout prompts.

---

## 8. Testing

| Kind | Command | Coverage |
|---|---|---|
| Parser tests | `python3 tests/test_c_parsers.py` | main.pak (plain + XOR), ISO9660, ZIP, registry round-trip |
| End-to-end tests | `python3 tests/test_c_launcher.py` | setup from ZIP, verify, engine launch with fake engine, OpenGL failure path |
| Compiler warnings | `make -C src CFLAGS="-O2 -Werror"` | zero warnings required |
| Shell syntax | `bash -n build-deb.sh` | syntax |
| Build | `./build-deb.sh` | package produced + checksum matches |
| Integrity | `dpkg-deb -c release/*.deb` | ensures **no** game assets are packaged |

Tests deliberately use **synthetic ISO/CAB** files created inside the test, not
real game assets. That is why the suite can run on public CI without infringing
copyright.

---

## 9. Final design decisions

Recorded so they are not proposed again:

| Decision | Reason |
|---|---|
| **No Wine/Proton** | This is a native port; Wine was rejected from the start. |
| **Assets are never bundled** | Legal obligation; a package without assets is safe to distribute. |
| **Stretch, not extra lanes** | Reanimation assets are locked to 800×600. Extra lanes are impossible without replacing assets. |
| **Launcher in C** | No interpreter startup, no `python3-gi`; ~90 KB binary instead of a Python package. |
| **50 lanes? No.** | Gameplay stays at 5 lanes, per the original design. |
| **Engine binary pinned by checksum** | Prevents an unknown binary from entering a release. |
| **Runtime hooking rejected** | The engine is static with 0 undefined GL/SDL symbols — technically impossible. |
