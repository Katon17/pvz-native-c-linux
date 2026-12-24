# Building from Source

A complete guide to rebuilding the **launcher package** and the **engine** from
scratch.

> **Bahasa Indonesia**: lihat [BUILDING.id.md](BUILDING.id.md)

> **For regular users:** you do not need this document. Just run
> `sudo apt install ./pvz-native_*_amd64.deb`.

---

## 1. Building just the launcher package

This is the fastest route. Takes ~10 seconds and does not compile the engine.

```bash
git clone https://github.com/Katon17/pvz-native-linux.git
cd pvz-native-linux

# Requires an engine binary at lib/pvz-native/engine/pvz-portable
chmod +x build-deb.sh
./build-deb.sh
```

Output in `release/`:

```
pvz-native_0.5.2_amd64.deb
pvz-native_0.5.2_amd64.deb.sha256
pvz-native-0.5.2-x86_64.tar.gz
pvz-native-0.5.2-x86_64.tar.gz.sha256
```

### If the engine is not there yet

```bash
./build-deb.sh --fetch-engine
```

This downloads the official PvZ-Portable release and verifies it against the
`ENGINE_SHA256` pinned in the script. See §3.7.

### Options

| Flag | Effect |
|---|---|
| `--fetch-engine` | Download the upstream engine if missing |
| `--engine PATH` | Use an engine binary you built yourself |
| `--version X.Y.Z` | Override the version from the `VERSION` file |
| `--out DIR` | Write artifacts somewhere other than `release/` |

---

## 2. Build dependencies

```bash
sudo apt update
sudo apt install -y \
    build-essential cmake ninja-build git \
    dpkg-dev curl cabextract \
    pkg-config libgtk-3-dev \
    libopenmpt-dev libmpg123-dev libvorbis-dev libogg-dev zlib1g-dev \
    libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev libxi-dev \
    libxcursor-dev libxfixes-dev libxss-dev libwayland-dev \
    libxkbcommon-dev libegl1-mesa-dev libgles2-mesa-dev
```

Disk space needed: **~2 GB** (source + engine build).

---

## 3. Building the engine (PvZ-Portable + patch)

This is the slow part: **~25–40 minutes** on 2 cores. Only needed if you modify
engine code — see §3.7 for the route the official release uses.

### 3.1 Fetch the source

```bash
cd ~
git clone https://github.com/wszqkzqk/PvZ-Portable.git pvz-src
cd pvz-src
```

### 3.2 Apply this project's patch

```bash
cd ~/pvz-src
patch -p1 --dry-run --fuzz=3 < ~/pvz-native-linux/patches/widescreen.patch  # inspect
patch -p1 --fuzz=3           < ~/pvz-native-linux/patches/widescreen.patch  # apply
```

> **Use `patch`, not `git apply`.** The patch was written against an older
> upstream tree; `git apply` refuses it with *"patch does not apply"* because
> the `Window.cpp` context changed and `git apply` has no fuzz mode. `patch`
> with `--fuzz=3` applies it cleanly. This is expected, not a sign of a broken
> patch.

After applying, the patch touches 10 files: `Board.{h,cpp}`,
`SeedPacket.cpp`, `NewOptionsDialog.{h,cpp}`, `LawnApp.cpp`,
`SexyAppBase.cpp`, `GLInterface.{h,cpp}`, and `platform/default/Window.cpp`.

### 3.3 SDL3 (static)

```bash
cd ~
git clone --depth 1 --branch release-3.4.20 https://github.com/libsdl-org/SDL.git SDL-src
cmake -S SDL-src -B SDL-src/build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=$HOME/sysroot \
    -DSDL_SHARED=OFF -DSDL_STATIC=ON \
    -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
    -DSDL_X11_XTEST=OFF
cmake --build SDL-src/build -j1
cmake --install SDL-src/build
```

> `-DSDL_X11_XTEST=OFF` is required: without it the build fails in an
> environment lacking the XTest headers.

### 3.4 SDL3_mixer (static)

Every 3.2.x tag requires SDL3 ≥ 3.4.0 — that is why the SDL version above
matters.

```bash
git clone --depth 1 https://github.com/libsdl-org/SDL_mixer.git sdl3-mixer-src
cmake -S sdl3-mixer-src -B sdl3-mixer-src/build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=$HOME/sysroot \
    -DCMAKE_PREFIX_PATH=$HOME/sysroot \
    -DBUILD_SHARED_LIBS=OFF \
    -DSDLMIXER_TESTS=OFF -DSDLMIXER_EXAMPLES=OFF
cmake --build sdl3-mixer-src/build -j1
cmake --install sdl3-mixer-src/build
```

### 3.5 `MPG123::mpg123` shim

Upstream CMake looks for an `MPG123::mpg123` target that Debian does not export.
Create `/tmp/mpg123_fix.cmake`:

```cmake
if(NOT TARGET MPG123::mpg123)
  add_library(MPG123::mpg123 SHARED IMPORTED)
  set_target_properties(MPG123::mpg123 PROPERTIES
    IMPORTED_LOCATION "/usr/lib/x86_64-linux-gnu/libmpg123.so"
    INTERFACE_INCLUDE_DIRECTORIES "/usr/include")
endif()
```

### 3.6 Compile the engine

```bash
cd ~/pvz-src
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$HOME/sysroot;/usr" \
    -DCMAKE_PROJECT_INCLUDE=/tmp/mpg123_fix.cmake \
    -DBUILD_STATIC=ON \
    -DDO_FIX_BUGS=ON \
    -DOPENMPT_LIBRARY=/usr/lib/x86_64-linux-gnu/libopenmpt.so \
    -DOPENMPT_INCLUDE_DIR=/usr/include
cmake --build build -j1          # -j1 matters: keeps RAM use at ~1 GB/core
strip -o /tmp/pvz-portable build/pvz-portable
```

### 3.7 Install into the repo & update the checksum

There are two routes. **Route A** is what the official release uses; **route B**
only applies if you deliberately changed engine code.

#### Route A — build it yourself (this is what releases use since 0.9.2)

Since 0.9.2 the shipped engine is **not** the stock upstream artifact: the patch
adds real code (About panel, Fill Screen toggle, Cheats panel). Build it with
§3.1–3.6 above, then:

```bash
strip -o /tmp/pvz-portable ~/pvz-src/build/pvz-portable
cp /tmp/pvz-portable ~/pvz-native-linux/lib/pvz-native/engine/pvz-portable
chmod +x ~/pvz-native-linux/lib/pvz-native/engine/pvz-portable

SHA=$(sha256sum /tmp/pvz-portable | awk '{print $1}')
cd ~/pvz-native-linux
sed -i "s/^ENGINE_SHA256=.*/ENGINE_SHA256=\"$SHA\"/" build-deb.sh
git diff build-deb.sh    # only the checksum line should change
```

Current pinned value (2026-11-15):
`b587ec9e1a8da7807974b4a19f6c41522c9fe4e418bd088aca39a8f6c3671f25`

> The binary links against **SDL2 at runtime**, exactly like the upstream
> artifact. `packaging/debian/control` declares `libsdl2-2.0-0`, `libpng16-16`
> and `libjpeg62-turbo`; do not drop those or the package will not start on a
> clean machine.

#### Route B — stock upstream engine (no patches, no extra features)

If you want the unmodified upstream build instead — no About panel, no Fill
Screen toggle, no Cheats — download it and point the build at it:

```bash
curl -fLo /tmp/pvz-upstream \
  https://github.com/wszqkzqk/PvZ-Portable/releases/download/0.2.7/pvz-portable-linux-static-x86_64

./build-deb.sh --engine /tmp/pvz-upstream
```

Use `--engine` rather than editing `ENGINE_SHA256`: the pinned checksum stays
valid for the patched build, and you can still reproduce releases.

**Never** swap the shipped binary without updating `ENGINE_SHA256` in the same
commit. That check is the only safety net against an unknown binary.

---

## 4. Verifying the build

```bash
# 1. Launcher builds without warnings, then the test drivers run
make -C src CFLAGS="-O2 -Werror"
python3 tests/test_c_parsers.py
python3 tests/test_c_launcher.py

# 2. Package produced and checksum matches
cd release && sha256sum -c ./*.sha256

# 3. No game assets leaked into the package
dpkg-deb -c pvz-native_*.deb | grep -iE 'main\.pak|LawnStrings|properties/' \
  && echo "FAIL: game assets present!" || echo "OK: clean"

# 4. Binary in the package = the expected binary
rm -rf /tmp/v && mkdir /tmp/v && dpkg-deb -x pvz-native_*.deb /tmp/v
sha256sum /tmp/v/usr/lib/pvz-native/engine/pvz-portable
grep ENGINE_SHA256 ../build-deb.sh     # must match

# 5. Smoke test without a GUI
XDG_DATA_HOME=/tmp/xdg /tmp/v/usr/bin/pvz-native --where
XDG_DATA_HOME=/tmp/xdg /tmp/v/usr/bin/pvz-native --doctor || true
```

---

## 5. Running the tests

```bash
make -C src clean && make -C src CFLAGS="-O2 -Werror"
python3 tests/test_c_parsers.py
python3 tests/test_c_launcher.py
```

68 tests, no real game assets required — ISOs and CABs are synthesised inside
the tests. Safe to run on public CI.

| File | Coverage |
|---|---|
| `tests/test_c_parsers.py` | `main.pak` (plain + XOR), ISO9660, ZIP, registry round-trip |
| `tests/test_c_launcher.py` | setup from ZIP, `--verify`, launch with a fake engine, OpenGL failure path, wizard with no assets |

---

## 6. CI/CD

`.github/workflows/build.yml` runs three stages:

1. **test** — builds the C launcher with `-Werror`, runs the synthetic
   pak/ISO/ZIP parser tests and the end-to-end launcher tests.
2. **package** — builds the `.deb`, verifies checksums, ensures **no game
   assets** are packaged, smoke-tests the extracted binary.
3. **release** — on a pushed `v*` tag, uploads the `.deb` + `.sha256` to GitHub
   Releases.

### Releasing a new version

```bash
echo "0.9.2" > VERSION
# update CHANGELOG.md
git add -A
git commit -m "chore: release 0.9.2"
git tag -a v0.9.2 -m "pvz-native 0.9.2"
git push origin main --follow-tags
```

The tag triggers CI to build and publish the release automatically.

---

## 7. Common build problems

| Symptom | Cause | Fix |
|---|---|---|
| `Target MPG123::mpg123 not found` | Debian does not export the target | Add the shim `/tmp/mpg123_fix.cmake` (§3.5) |
| `SDL3 >= 3.4.0 required` | SDL3 too old | Use `release-3.4.20` |
| Engine build runs out of memory | `-j` too high | Use `-j1` |
| `XTest.h: No such file` | XTest required | `-DSDL_X11_XTEST=OFF` |
| `ENGINE_SHA256 mismatch` | Binary differs from the pin | Use route A (§3.7), or rebuild and update the checksum (§3.7 route B) |
| `gtk/gtk.h: No such file` | GTK3 dev headers missing | `sudo apt install libgtk-3-dev` |
| `cmake --build` succeeds but behaviour differs | An old binary is still installed | Re-run `strip -o`, replace the file, check `sha256sum` |

---

## 8. Arch Linux / CachyOS and AppImage

The C launcher uses nothing Debian-specific. On Arch:

```bash
sudo pacman -S --needed base-devel gtk3 zlib
make -C src CFLAGS="-O2 -Werror"
./src/pvz-native --doctor
```

The engine used by the AppImage must **already contain
`patches/widescreen.patch`**. The script rejects a stock upstream engine
because it has no About/Cheats panel. If you do not have a patched binary yet,
build the engine as in §3 (the patch is applied in §3.2), then point to it with
`--engine /path/to/pvz-portable`. The engine binary is not committed (see
`.gitignore`).

This AppImage route is separate from `build-deb.sh`; the `.deb` package keeps
its existing flow.

### Building the AppImage

```bash
sudo pacman -S --needed patchelf    # only if not installed yet
./build-appimage.sh
```

Output: `release/pvz-native-<version>-x86_64.AppImage` (+ `.sha256`), about
40 MB. GTK3 is bundled, so target machines do not need GTK3 installed.

`patchelf` is required when GTK is bundled: linuxdeploy copies libraries and
then the launcher is overwritten with the newly built binary, so its RUNPATH
must be set again.

The AppImage AppRun automatically uses `SDL_VIDEODRIVER=x11` when `DISPLAY` is
available (XWayland), because SDL2's Wayland driver draws a 4:3 canvas inside a
16:9 window. This is only the AppImage wrapper; the launcher and `.deb` package
are unchanged.

| Flag | Effect |
|---|---|
| `--no-bundle-gtk` | Do not bundle GTK3 (≈6 MB). Only for a static engine; a patched engine built from source is usually dynamic, so this flag may be rejected |
| `--engine PATH` | Use a specific patched engine binary |
| `--out DIR` | Write artifacts elsewhere |
| `--version X.Y.Z` | Override the version from `VERSION` |

The script uses pinned build tools: `linuxdeploy` snapshot `continuous-07333c6`,
`linuxdeploy-plugin-gtk` commit `3b67a1d1c1b0`, `appimagetool` `1.9.1`, and
type2-runtime `20251108`. They are downloaded into `build/appimage-tools/` and
their SHA256 checksums are verified before use; a mismatch stops the build.
The script also requires `strings` (binutils) and refuses any engine that does
not contain the widescreen/Cheats markers, so an unpatched engine cannot slip
through silently. The pinned checksums live in `build-appimage.sh`.

### Running

```bash
chmod +x pvz-native-0.9.2-x86_64.AppImage
./pvz-native-0.9.2-x86_64.AppImage
```

If Arch has no `libfuse2`, mounting fails. Run it extracted instead:

```bash
APPIMAGE_EXTRACT_AND_RUN=1 ./pvz-native-0.9.2-x86_64.AppImage
```

User data stays in `~/.local/share/pvz-native` and `~/.config/pvz-native`,
outside the AppImage — safe when the AppImage is replaced.

Portability note: a GTK3-bundling AppImage uses libraries from the distro that
built it. Built on Arch rolling, it matches Arch/CachyOS at that point in time;
for older machines, rebuild on the target distro or use `--no-bundle-gtk`.

---

## 9. Flatpak

The Flatpak manifest is
`packaging/flatpak/io.github.katon17.pvz-native.yml`. It builds everything from
source: libopenmpt 0.8.11, cabextract 1.12, PvZ-Portable 0.2.7 with
`patches/widescreen.patch`, and the C launcher. Every source archive is pinned
by SHA-256 in the manifest, and game assets are never bundled.

### Dependencies

On Arch/CachyOS:

```bash
sudo pacman -S --needed flatpak flatpak-builder
flatpak remote-add --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install --user flathub org.freedesktop.Platform//26.08 org.freedesktop.Sdk//26.08
```

On Debian/Ubuntu: `sudo apt install flatpak flatpak-builder`, then add Flathub
and install the same runtime/SDK.

### Building the Flatpak

```bash
./build-flatpak.sh            # -> release/pvz-native-<version>-x86_64.flatpak
./build-flatpak.sh --jobs 2   # parallel build if the machine has enough RAM
./build-flatpak.sh --install  # also install for the current user
```

The script runs `flatpak-builder --user` with `--disable-rofiles-fuse` (works
without FUSE), checks that the engine contains the widescreen/Cheats string
markers (the same mandatory check can be run alone with `--check-engine FILE`),
rejects any build containing `main.pak`, `LawnStrings*`, or `properties/`, and
exports a single-file bundle plus `.sha256`. Every source archive is pinned by
SHA-256 in the manifest, so `flatpak-builder` rejects a download whose checksum
does not match.

| Flag | Effect |
|---|---|
| `--install` | Install the resulting bundle for the current user |
| `--jobs N` | Parallel compile jobs (default 1; libopenmpt is memory-hungry) |
| `--version X.Y.Z` | Override the version from `VERSION` |
| `--out DIR` | Write artifacts elsewhere |
| `--check-engine FILE` | Only verify the mandatory patch string markers on an engine binary |

### Running and layout

```bash
flatpak install --user release/pvz-native-0.9.2-x86_64.flatpak
flatpak run io.github.katon17.pvz-native
```

The wrapper at `/app/bin/pvz-native` sets `SDL_VIDEODRIVER=x11` when `DISPLAY`
is available (the same XWayland workaround as the AppImage AppRun) and then
execs `/app/bin/pvz-native-bin`. The engine lives at
`/app/lib/pvz-native/engine/pvz-portable`; the launcher is compiled with
`PVZ_ENGINE_DEFAULT` pointing there.

Flatpak user data lives under
`~/.var/app/io.github.katon17.pvz-native/data/pvz-native/` (assets, saves,
logs) and `~/.var/app/io.github.katon17.pvz-native/config/pvz-native/`
(settings). The manifest requests `--filesystem=home` so the setup wizard can
read game files from your home directory.
