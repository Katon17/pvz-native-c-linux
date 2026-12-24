# Membangun dari Sumber

Panduan lengkap untuk membangun ulang **paket launcher** dan **engine** dari nol.

> **English**: see [BUILDING.md](BUILDING.md)

> **Untuk pengguna biasa:** kamu tidak perlu dokumen ini. Cukup
> `sudo apt install ./pvz-native_*_amd64.deb`.

---

## 1. Membangun paket launcher saja

Ini cara tercepat. Butuh ~10 detik dan tidak mengompilasi engine.

```bash
git clone https://github.com/Katon17/pvz-native-linux.git
cd pvz-native-linux

# Butuh biner engine sudah ada di lib/pvz-native/engine/pvz-portable
chmod +x build-deb.sh
./build-deb.sh
```

Hasil di `release/`:

```
pvz-native_0.5.2_amd64.deb
pvz-native_0.5.2_amd64.deb.sha256
pvz-native-0.5.2-x86_64.tar.gz
pvz-native-0.5.2-x86_64.tar.gz.sha256
```

### Kalau engine belum ada

```bash
./build-deb.sh --fetch-engine
```

Ini mengunduh rilis resmi PvZ-Portable dan memverifikasinya terhadap
`ENGINE_SHA256` yang dipin di skrip. Lihat §3.7.

### Opsi

| Flag | Efek |
|---|---|
| `--fetch-engine` | Unduh engine upstream bila belum ada |
| `--engine PATH` | Pakai biner engine hasil build sendiri |
| `--version X.Y.Z` | Timpa versi dari file `VERSION` |
| `--out DIR` | Tulis artefak ke direktori lain, bukan `release/` |

---

## 2. Dependensi build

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

Ruang disk yang dibutuhkan: **~2 GB** (source + build engine).

---

## 3. Membangun engine (PvZ-Portable + patch)

Ini bagian yang paling lama: **~25–40 menit** pada 2 core. Hanya perlu kalau
kamu mengubah kode engine — lihat §3.7 untuk jalur yang dipakai rilis resmi.

### 3.1 Ambil sumber

```bash
cd ~
git clone https://github.com/wszqkzqk/PvZ-Portable.git pvz-src
cd pvz-src
```

### 3.2 Terapkan patch proyek ini

```bash
cd ~/pvz-src
patch -p1 --dry-run --fuzz=3 < ~/pvz-native-linux/patches/widescreen.patch  # lihat dulu
patch -p1 --fuzz=3           < ~/pvz-native-linux/patches/widescreen.patch  # terapkan
```

> **Pakai `patch`, bukan `git apply`.** Patch ditulis terhadap pohon upstream
> yang lebih lama; `git apply` menolaknya dengan *"patch does not apply"* karena
> konteks `Window.cpp` sudah berubah dan `git apply` tidak punya mode fuzz.
> `patch` dengan `--fuzz=3` menerapkannya dengan bersih. Ini wajar, bukan tanda
> patch-nya rusak.

Setelah diterapkan, patch menyentuh 10 berkas: `Board.{h,cpp}`,
`SeedPacket.cpp`, `NewOptionsDialog.{h,cpp}`, `LawnApp.cpp`,
`SexyAppBase.cpp`, `GLInterface.{h,cpp}`, dan `platform/default/Window.cpp`.

### 3.3 SDL3 (statis)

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

> `-DSDL_X11_XTEST=OFF` wajib: tanpa itu build gagal di lingkungan tanpa
> header XTest.

### 3.4 SDL3_mixer (statis)

Semua tag 3.2.x membutuhkan SDL3 ≥ 3.4.0 — itulah alasan versi SDL di atas.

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

### 3.5 Shim `MPG123::mpg123`

CMake upstream mencari target `MPG123::mpg123` yang tidak diekspor distro
Debian. Buat `/tmp/mpg123_fix.cmake`:

```cmake
if(NOT TARGET MPG123::mpg123)
  add_library(MPG123::mpg123 SHARED IMPORTED)
  set_target_properties(MPG123::mpg123 PROPERTIES
    IMPORTED_LOCATION "/usr/lib/x86_64-linux-gnu/libmpg123.so"
    INTERFACE_INCLUDE_DIRECTORIES "/usr/include")
endif()
```

### 3.6 Kompilasi engine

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
cmake --build build -j1          # -j1 penting: hemat RAM (~1 GB/core)
strip -o /tmp/pvz-portable build/pvz-portable
```

### 3.7 Pasang ke repo & perbarui checksum

Ada dua jalur. **Jalur A** adalah yang dipakai rilis resmi; **jalur B** hanya
kalau kamu sengaja mengubah kode engine.

#### Jalur A — engine rilis upstream (dipakai rilis resmi)

Tidak perlu kompilasi sama sekali. `build-deb.sh --fetch-engine` mengunduh
artefak resmi dan memverifikasi checksum yang sudah dipin di skrip:

```bash
cd ~/pvz-native-linux
./build-deb.sh --fetch-engine
```

Patokan saat ini (diperbarui 2026-11-14):

```
ENGINE_VERSION = 0.2.7
ENGINE_ASSET   = pvz-portable-linux-static-x86_64
ENGINE_SHA256  = add5bc1b68d6c2a7deba6e8195a1c55c342d6d5ef4bf13af99751b8ed65aa8d9
```

Verifikasi manual kapan saja:

```bash
curl -sL https://github.com/wszqkzqk/PvZ-Portable/releases/download/0.2.7/pvz-portable-linux-static-x86_64 \
  | sha256sum
```

> **Penting:** widescreen **tidak** dihasilkan dengan menambal biner. Launcher
> menulis nilai ke `registry.regemu` sebelum engine dijalankan (lihat
> `src/regemu.c`). Karena itu biner engine bisa memakai artefak
> resmi apa adanya — dan itu membuat checksum bisa diaudit siapa pun.

#### Jalur B — engine hasil build sendiri

Kalau kamu memodifikasi engine, checksum upstream tidak berlaku lagi:

```bash
cp /tmp/pvz-portable ~/pvz-native-linux/lib/pvz-native/engine/pvz-portable
chmod +x ~/pvz-native-linux/lib/pvz-native/engine/pvz-portable

SHA=$(sha256sum /tmp/pvz-portable | awk '{print $1}')
cd ~/pvz-native-linux
sed -i "s/^ENGINE_SHA256=.*/ENGINE_SHA256=\"$SHA\"/" build-deb.sh
git diff build-deb.sh     # pastikan hanya baris checksum yang berubah
```

Konsekuensinya: `--fetch-engine` akan **menolak** biner itu (checksum beda), dan
pengguna tidak bisa lagi mencocokkan biner dengan rilis upstream. Untuk build
lokal, lebih bersih pakai `./build-deb.sh --engine /path/ke/pvz-portable` tanpa
mengubah `ENGINE_SHA256`.

**Jangan pernah** mengganti biner tanpa memperbarui checksum di commit yang
sama. Ini satu-satunya jaring pengaman terhadap biner tak dikenal.

---

## 4. Verifikasi hasil build

```bash
# 1. Test suite
make -C src CFLAGS="-O2 -Werror"
python3 tests/test_c_parsers.py
python3 tests/test_c_launcher.py

# 2. Paket terbentuk dan checksum cocok
cd release && sha256sum -c ./*.sha256

# 3. Tidak ada aset game yang bocor ke paket
dpkg-deb -c pvz-native_*.deb | grep -iE 'main\.pak|LawnStrings|properties/' \
  && echo "GAGAL: ada aset game!" || echo "OK: bersih"

# 4. Biner di paket = biner yang diharapkan
rm -rf /tmp/v && mkdir /tmp/v && dpkg-deb -x pvz-native_*.deb /tmp/v
sha256sum /tmp/v/usr/lib/pvz-native/engine/pvz-portable
grep ENGINE_SHA256 ../build-deb.sh     # harus sama

# 5. Smoke test tanpa GUI
XDG_DATA_HOME=/tmp/xdg /tmp/v/usr/bin/pvz-native --where
XDG_DATA_HOME=/tmp/xdg /tmp/v/usr/bin/pvz-native --doctor || true
```

---

## 5. Menjalankan test

```bash
make -C src CFLAGS="-O2 -Werror"
python3 tests/test_c_parsers.py
python3 tests/test_c_launcher.py
```

Tanpa butuh aset game asli — pak, ISO, dan ZIP dibuat sintetis di dalam test.
Aman dijalankan di CI publik.

| Berkas | Cakupan |
|---|---|
| `tests/test_c_parsers.py` | `main.pak` (biasa + XOR), ISO9660, ZIP, registry round-trip |
| `tests/test_c_launcher.py` | setup dari ZIP, `--verify`, jalankan engine tiruan, jalur gagal OpenGL, wizard tanpa aset |

---

## 6. CI/CD

`.github/workflows/build.yml` menjalankan tiga tahap:

1. **test** — membangun launcher C dengan `-Werror`, menjalankan uji parser
   pak/ISO/ZIP sintetis dan uji end-to-end launcher.
2. **package** — build `.deb`, verifikasi checksum, pastikan **tidak ada aset
   game** terpaket, smoke test biner hasil ekstrak.
3. **release** — saat tag `v*` di-push, unggah `.deb` + `.sha256` ke GitHub
   Releases.

### Merilis versi baru

```bash
echo "0.9.2" > VERSION
# perbarui CHANGELOG.md
git add -A
git commit -m "chore: rilis 0.9.2"
git tag -a v0.9.2 -m "pvz-native 0.9.2"
git push origin main --follow-tags
```

Tag memicu CI membangun dan menerbitkan rilis otomatis.

---

## 7. Masalah build yang sering muncul

| Gejala | Penyebab | Solusi |
|---|---|---|
| `Target MPG123::mpg123 not found` | Debian tidak mengekspor target | Pasang shim `/tmp/mpg123_fix.cmake` (§3.5) |
| `SDL3 >= 3.4.0 required` | SDL3 terlalu lama | Pakai `release-3.4.20` |
| Build engine kehabisan memori | `-j` terlalu tinggi | Pakai `-j1` |
| `XTest.h: No such file` | Butuh XTest | `-DSDL_X11_XTEST=OFF` |
| `ENGINE_SHA256 mismatch` | Biner beda dari yang dipin | Pakai jalur A (§3.7), atau build ulang lalu perbarui checksum (§3.7 jalur B) |
| `gtk/gtk.h` tidak ditemukan | header GTK3 belum ada | `sudo apt install libgtk-3-dev` |
| `cmake --build` sukses tapi perilaku beda | Biner lama masih terpasang | `strip -o` ulang, ganti file, cek `sha256sum` |

---

## 8. Arch Linux / CachyOS dan AppImage

Launcher C ini tidak memakai apa pun yang khusus Debian. Di Arch cukup:

```bash
sudo pacman -S --needed base-devel gtk3 zlib
make -C src CFLAGS="-O2 -Werror"
./src/pvz-native --doctor
```

Engine untuk AppImage harus **sudah memuat `patches/widescreen.patch`**. Skrip
menolak engine upstream polos karena tidak punya panel Tentang/Cheats. Kalau
belum punya biner ber-patch, bangun engine sesuai §3 (patch diterapkan di
§3.2), lalu tunjuk dengan `--engine /path/ke/pvz-portable`. Biner engine tidak
di-commit (lihat `.gitignore`).

Jalur AppImage ini terpisah dari `build-deb.sh`; paket `.deb` tetap memakai
alur yang sudah ada.

### Membuat AppImage

```bash
sudo pacman -S --needed patchelf    # hanya kalau belum ada
./build-appimage.sh
```

Hasil: `release/pvz-native-<versi>-x86_64.AppImage` (+ `.sha256`), sekitar 40 MB.
GTK3 ikut dibundel, jadi mesin tujuan tidak perlu memasang GTK3.

`patchelf` wajib saat GTK dibundel: linuxdeploy menyalin pustaka lalu launcher
ditimpa hasil build baru, sehingga RUNPATH-nya harus diatur ulang.

AppRun AppImage otomatis memakai `SDL_VIDEODRIVER=x11` bila `DISPLAY` tersedia
(XWayland), karena driver Wayland SDL2 menggambar kanvas 4:3 di jendela 16:9.
Ini hanya pembungkus AppImage; launcher dan paket `.deb` tidak berubah.

| Flag | Efek |
|---|---|
| `--no-bundle-gtk` | Jangan bundel GTK3 (≈6 MB). Hanya untuk engine statis; engine ber-patch dari sumber biasanya dinamis, jadi flag ini bisa ditolak |
| `--engine PATH` | Pakai biner engine ber-patch tertentu |
| `--out DIR` | Tulis hasil ke direktori lain |
| `--version X.Y.Z` | Timpa versi dari file `VERSION` |

Skrip memakai alat build yang dipin: `linuxdeploy` snapshot `continuous-07333c6`,
plugin GTK commit `3b67a1d1c1b0`, `appimagetool` `1.9.1`, dan type2-runtime
`20251108`. Alat diunduh ke `build/appimage-tools/` dan checksum SHA256-nya
diverifikasi sebelum dipakai; kalau tidak cocok, build berhenti. Skrip juga
mewajibkan `strings` (binutils) dan menolak engine yang tidak memuat penanda
widescreen/Cheats, jadi engine tanpa patch tidak bisa lolos diam-diam.
Checksum yang dipin ada di `build-appimage.sh`.

### Menjalankan

```bash
chmod +x pvz-native-0.9.2-x86_64.AppImage
./pvz-native-0.9.2-x86_64.AppImage
```

Bila Arch belum punya `libfuse2`, mount AppImage gagal. Jalankan dengan ekstrak:

```bash
APPIMAGE_EXTRACT_AND_RUN=1 ./pvz-native-0.9.2-x86_64.AppImage
```

Data pengguna tetap di `~/.local/share/pvz-native` dan `~/.config/pvz-native`,
di luar AppImage — aman saat berkas AppImage diganti versi baru.

Catatan portabilitas: AppImage yang membundel GTK3 memakai pustaka dari distro
pembuatnya. Dibangun di Arch rolling, ia cocok untuk Arch/CachyOS saat itu; untuk
mesin yang lebih tua, build ulang di distro target atau pakai `--no-bundle-gtk`.

---

## 9. Flatpak

Manifest Flatpak ada di
`packaging/flatpak/io.github.katon17.pvz-native.yml`. Semuanya dibangun dari
sumber: libopenmpt 0.8.11, cabextract 1.12, PvZ-Portable 0.2.7 dengan
`patches/widescreen.patch`, dan launcher C. Semua arsip sumber dipin SHA-256 di
manifest, dan aset game tidak pernah ikut dikemas.

### Dependensi

Di Arch/CachyOS:

```bash
sudo pacman -S --needed flatpak flatpak-builder
flatpak remote-add --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install --user flathub org.freedesktop.Platform//26.08 org.freedesktop.Sdk//26.08
```

Di Debian/Ubuntu: `sudo apt install flatpak flatpak-builder`, lalu tambahkan
Flathub dan pasang runtime/SDK yang sama.

### Membuat Flatpak

```bash
./build-flatpak.sh            # -> release/pvz-native-<versi>-x86_64.flatpak
./build-flatpak.sh --jobs 2   # build paralel bila RAM mesin cukup
./build-flatpak.sh --install  # sekalian pasang untuk pengguna saat ini
```

Skrip menjalankan `flatpak-builder --user` dengan `--disable-rofiles-fuse`
(bisa jalan tanpa FUSE), memeriksa penanda strings widescreen/Cheats di engine
(pemeriksaan wajib yang sama bisa dijalankan sendiri lewat
`--check-engine FILE`), menolak build yang berisi `main.pak`, `LawnStrings*`,
atau `properties/`, lalu mengekspor bundle satu berkas beserta `.sha256`. Semua
arsip sumber dipin SHA-256 di manifest, jadi `flatpak-builder` menolak unduhan
yang checksum-nya tidak cocok.

| Flag | Efek |
|---|---|
| `--install` | Pasang bundle hasil build untuk pengguna saat ini |
| `--jobs N` | Job kompilasi paralel (default 1; libopenmpt rakus memori) |
| `--version X.Y.Z` | Timpa versi dari file `VERSION` |
| `--out DIR` | Tulis artefak ke direktori lain |
| `--check-engine FILE` | Hanya verifikasi penanda strings patch wajib pada biner engine |

### Menjalankan dan tata letak

```bash
flatpak install --user release/pvz-native-0.9.2-x86_64.flatpak
flatpak run io.github.katon17.pvz-native
```

Pembungkus di `/app/bin/pvz-native` memasang `SDL_VIDEODRIVER=x11` bila
`DISPLAY` tersedia (workaround XWayland yang sama dengan AppRun AppImage), lalu
menjalankan `/app/bin/pvz-native-bin`. Engine berada di
`/app/lib/pvz-native/engine/pvz-portable`; launcher dikompilasi dengan
`PVZ_ENGINE_DEFAULT` yang menunjuk ke sana.

Data pengguna Flatpak berada di
`~/.var/app/io.github.katon17.pvz-native/data/pvz-native/` (aset, save, log)
dan `~/.var/app/io.github.katon17.pvz-native/config/pvz-native/`
(pengaturan). Manifest meminta `--filesystem=home` supaya wizard setup bisa
membaca berkas game dari home directory.
