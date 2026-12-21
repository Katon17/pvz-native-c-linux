#!/usr/bin/env bash
# pvz-native-linux
# Copyright (C) 2026 Katon Bagaskoro <cimong2356@gmail.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See LICENSE for the full text.

# build-appimage.sh — bungkus launcher + engine jadi satu berkas AppImage.
#
# Pemakaian:
#   ./build-appimage.sh                     # GTK3 ikut dibundel (portabel)
#   ./build-appimage.sh --no-bundle-gtk     # GTK3 sistem (hanya untuk engine statis)
#   ./build-appimage.sh --engine /path/bin  # pakai biner engine tertentu
#
# Engine harus biner hasil build proyek ini (0.2.7 + patches/widescreen.patch).
# Engine upstream polos ditolak karena tidak punya panel Tentang/Cheats.
# Cara membangun engine: docs/BUILDING.md bagian 3.
#
# Hasil: release/pvz-native-<versi>-x86_64.AppImage (+ .sha256)
#
# Dependensi build (Arch/CachyOS):
#   sudo pacman -S --needed base-devel gtk3 zlib patchelf
# patchelf dipakai untuk memberi DT_RUNPATH setelah linuxdeploy menyalin
# pustaka ke usr/lib; tanpa itu launcher jatuh ke GTK3 sistem.
#
# Alat build (linuxdeploy, plugin GTK, appimagetool, type2-runtime) dipin ke
# versi/commit tetap dan diunduh ke build/appimage-tools/ (folder build/ sudah
# masuk .gitignore). SHA256 setiap alat diverifikasi; kalau tidak cocok, build
# berhenti. `strings` dari binutils wajib ada untuk memeriksa penanda patch.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP="pvz-native"
APP_ID="io.github.katon17.pvz-native"

VERSION="$(tr -d '[:space:]' < "${ROOT}/VERSION" 2>/dev/null || true)"
VERSION="${VERSION:-0.1.0}"

ENGINE_SRC="${ROOT}/lib/${APP}/engine/pvz-portable"
OUT_DIR="${ROOT}/release"
TOOLS_DIR="${ROOT}/build/appimage-tools"
BUNDLE_GTK=1

# Semua alat yang diunduh dipin ke versi/commit tetap dan diverifikasi
# SHA256-nya; jangan memakai URL yang berubah tanpa checksum.
# linuxdeploy belum punya tag rilis yang mendukung section .relr.dyn dari
# binutils Arch terbaru (tag 1-alpha-20251107-1 gagal saat strip). Pin build
# continuous commit 07333c6 lewat SHA256; kalau upstream mengganti aset,
# checksum tidak cocok dan build berhenti.
LINUXDEPLOY_VERSION="continuous-07333c6"
LINUXDEPLOY_URL="https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
LINUXDEPLOY_SHA256="36afdc02a991409fc418c110ecc23b1d0e89b792b437551d64a165c585efb0a1"

GTK_PLUGIN_COMMIT="3b67a1d1c1b0c8268f57f2bce40fe2d33d409cea"
GTK_PLUGIN_URL="https://raw.githubusercontent.com/linuxdeploy/linuxdeploy-plugin-gtk/${GTK_PLUGIN_COMMIT}/linuxdeploy-plugin-gtk.sh"
GTK_PLUGIN_SHA256="b0f4cbc684a0103a9651f0955b635eaea0096b3a66c0f5a2c2aa337960375171"

APPIMAGETOOL_VERSION="1.9.1"
APPIMAGETOOL_URL="https://github.com/AppImage/appimagetool/releases/download/${APPIMAGETOOL_VERSION}/appimagetool-x86_64.AppImage"
APPIMAGETOOL_SHA256="ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0"

TYPE2_RUNTIME_VERSION="20251108"
TYPE2_RUNTIME_URL="https://github.com/AppImage/type2-runtime/releases/download/${TYPE2_RUNTIME_VERSION}/runtime-x86_64"
TYPE2_RUNTIME_SHA256="2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d"

log()  { printf '\033[1;32m==>\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m!!\033[0m %s\n' "$*" >&2; }
die()  { printf '\033[1;31mxx\033[0m %s\n' "$*" >&2; exit 1; }

# linuxdeploy menyalin pustaka ke usr/lib dan (biasanya) mengatur RUNPATH pada
# biner yang ia proses. Karena launcher kita timpa sesudahnya, RUNPATH-nya
# hilang; tanpa perbaikan ini AppImage diam-diam memakai GTK3/libopenmpt
# sistem, bukan yang dibundel.
set_rpath() {
    local bin="$1" rpath="$2"
    [ -f "$bin" ] || return 0
    patchelf --set-rpath "$rpath" "$bin"
}

# ----------------------------------------------------------------- argumen
while [ $# -gt 0 ]; do
    case "$1" in
        --engine)         ENGINE_SRC="$2"; shift 2 ;;
        --no-bundle-gtk)  BUNDLE_GTK=0; shift ;;
        --version)        VERSION="$2"; shift 2 ;;
        --out)            OUT_DIR="$2"; shift 2 ;;
        --tools-dir)      TOOLS_DIR="$2"; shift 2 ;;
        -h|--help)        sed -n '2,22p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *)                die "argumen tidak dikenal: $1" ;;
    esac
done

if [ "$BUNDLE_GTK" -eq 1 ] && ! command -v patchelf >/dev/null 2>&1; then
    die "patchelf tidak ditemukan; dibutuhkan untuk membundel GTK3.
  Arch/CachyOS: sudo pacman -S patchelf
  Debian/Ubuntu: sudo apt install patchelf"
fi

# ------------------------------------------------------------- dependensi
command -v make >/dev/null || die "make tidak ditemukan (sudo pacman -S base-devel)"
command -v cc   >/dev/null || die "cc tidak ditemukan (sudo pacman -S base-devel)"
command -v pkg-config >/dev/null || die "pkg-config tidak ditemukan (sudo pacman -S base-devel)"
command -v sha256sum >/dev/null \
    || die "sha256sum tidak ditemukan (sudo pacman -S coreutils)"
command -v strings >/dev/null \
    || die "strings tidak ditemukan; binutils wajib untuk memeriksa penanda patch engine.
  Arch/CachyOS: sudo pacman -S binutils
  Debian/Ubuntu: sudo apt install binutils"

pkg-config --exists gtk+-3.0 \
    || die "header GTK3 tidak ada. Arch/CachyOS: sudo pacman -S gtk3
Debian/Ubuntu: sudo apt install libgtk-3-dev"
pkg-config --exists zlib \
    || die "header zlib tidak ada. Arch/CachyOS: sudo pacman -S zlib
Debian/Ubuntu: sudo apt install zlib1g-dev"

verify_sha256() { # verify_sha256 <berkas> <sha256> <label>
    local file="$1" want="$2" label="$3" got
    got="$(sha256sum "$file" | awk '{print $1}')"
    if [ "$got" != "$want" ]; then
        die "checksum $label tidak cocok
  berkas  : $file
  diharap : $want
  didapat : $got
Hapus berkas itu atau pakai --tools-dir lain lalu jalankan ulang."
    fi
}

download() { # download <url> <tujuan> <sha256> <label>
    local url="$1" dst="$2" want="$3" label="$4" tmp
    tmp="$(mktemp)"
    log "Mengunduh $label"
    if command -v curl >/dev/null; then
        curl -fL --retry 3 --connect-timeout 20 -o "$tmp" "$url" \
            || { rm -f "$tmp"; die "gagal mengunduh $label"; }
    elif command -v wget >/dev/null; then
        wget -q -O "$tmp" "$url" \
            || { rm -f "$tmp"; die "gagal mengunduh $label"; }
    else
        rm -f "$tmp"; die "butuh curl atau wget untuk mengunduh alat AppImage"
    fi
    verify_sha256 "$tmp" "$want" "$label"
    install -Dm755 "$tmp" "$dst"
    rm -f "$tmp"
}

ensure_tool() { # ensure_tool <tujuan> <url> <sha256> <label>
    local path="$1" url="$2" want="$3" label="$4"
    if [ -f "$path" ]; then
        verify_sha256 "$path" "$want" "$label"
        chmod 0755 "$path"
    else
        download "$url" "$path" "$want" "$label"
    fi
}

# --------------------------------------------------------------- engine
# Tidak ada unduhan otomatis. Artefak "static" upstream TIDAK ber-patch, jadi
# mengunduhnya diam-diam menghasilkan AppImage tanpa widescreen/Cheats.
if [ ! -f "$ENGINE_SRC" ]; then
    die "engine tidak ada di $ENGINE_SRC

Engine untuk AppImage harus hasil build proyek ini (0.2.7 + patches/widescreen.patch),
bukan artefak upstream. Cara membangun: docs/BUILDING.md bagian 3. Lalu:
  ./build-appimage.sh --engine /path/ke/pvz-portable"
fi

# ------------------------------------------------------- penjaga patch engine
# Engine upstream polos tidak punya panel Tentang/Cheats maupun Fill Screen.
# Pemeriksaan strings ini WAJIB: kalau `strings` tidak tersedia, skrip sudah
# berhenti di bagian dependensi, bukan melewati penjaga diam-diam.
check_patched_engine() { # check_patched_engine <biner> <konteks>
    local bin="$1" context="$2" list marker
    list="$(mktemp)"
    if ! strings -a "$bin" > "$list" 2>/dev/null; then
        rm -f "$list"
        die "gagal membaca strings dari $context"
    fi
    for marker in "Tentang / About" "Cheats (ON)" "Fill Screen (16:9)" \
                  "Sun tak terbatas" "Tanpa cooldown"; do
        if ! grep -aFq "$marker" "$list"; then
            rm -f "$list"
            die "$context tidak memuat \"$marker\"; ini engine upstream tanpa
patches/widescreen.patch, jadi widescreen dan panel Cheats tidak akan muncul.

Bangun engine dari sumber (docs/BUILDING.md bagian 3), lalu tunjuk hasilnya:
  ./build-appimage.sh --engine /path/ke/pvz-portable"
        fi
    done
    rm -f "$list"
}

check_patched_engine "$ENGINE_SRC" "engine $ENGINE_SRC"

# Engine statis (libc/libm saja) paling portabel. Engine hasil build sendiri
# biasanya dinamis; pustakanya ikut dibundel linuxdeploy, jadi tetap jalan.
ENGINE_NEEDED=""
if command -v objdump >/dev/null 2>&1; then
    ENGINE_NEEDED="$(objdump -p "$ENGINE_SRC" 2>/dev/null | awk '/NEEDED/{print $2}' | sort -u)"
fi
ENGINE_STATIC=1
if [ -n "$ENGINE_NEEDED" ]; then
    if printf '%s\n' "$ENGINE_NEEDED" \
        | grep -qvE '^(libc\.so\.6|libm\.so\.6|ld-linux-x86-64\.so\.2)$'; then
        ENGINE_STATIC=0
    fi
fi
if [ "$ENGINE_STATIC" -eq 0 ] && [ "$BUNDLE_GTK" -eq 0 ]; then
    printf '%s\n' "$ENGINE_NEEDED" | sed 's/^/    /' >&2
    die "engine ini menautkan pustaka dinamis, jadi tidak bisa dipakai dengan
--no-bundle-gtk. Jalankan tanpa flag itu agar pustakanya ikut dibundel."
fi
if [ "$ENGINE_STATIC" -eq 0 ]; then
    warn "Engine dinamis: pustaka pendukungnya akan ikut dibundel"
fi

log "Launcher  : ${VERSION}"
log "Engine    : $(basename "$ENGINE_SRC") (sha256 $(sha256sum "$ENGINE_SRC" | cut -c1-12)…)"

# ----------------------------------------------------------- build launcher
log "Membangun launcher C"
make -C "${ROOT}/src" -j"$(nproc 2>/dev/null || echo 2)" >/dev/null

APPDIR="${ROOT}/build/AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib/${APP}/engine"

# Engine dipasang SEBELUM linuxdeploy: langkah "deploy dependencies for files
# already in AppDir" akan menyalin pustaka engine (kalau dinamis) dan mengatur
# rpath-nya.
install -Dm755 "$ENGINE_SRC" "$APPDIR/usr/lib/${APP}/engine/pvz-portable"
printf '%s\n' "$VERSION" > "$APPDIR/usr/lib/${APP}/VERSION"

ICON_SRC="${ROOT}/icons/${APP}-256.png"
# linuxdeploy/appimagetool mencari ikon berdasarkan nama di desktop entry
# (Icon=pvz-native), jadi berkasnya harus bernama persis pvz-native.png.
ICON="${ROOT}/build/${APP}.png"
DESKTOP_SRC="${ROOT}/packaging/debian/${APP}.desktop"
[ -f "$ICON_SRC" ] || die "ikon hilang: $ICON_SRC (jalankan python3 icons/make_icons.py)"
[ -f "$DESKTOP_SRC" ] || die "desktop entry hilang: $DESKTOP_SRC"
mkdir -p "${ROOT}/build"
install -Dm644 "$ICON_SRC" "$ICON"

# --------------------------------------------------------------- AppDir
if [ "$BUNDLE_GTK" -eq 1 ]; then
    mkdir -p "$TOOLS_DIR"
    LINUXDEPLOY="${TOOLS_DIR}/linuxdeploy"
    GTK_PLUGIN="${TOOLS_DIR}/linuxdeploy-plugin-gtk.sh"
    ensure_tool "$LINUXDEPLOY" "$LINUXDEPLOY_URL" "$LINUXDEPLOY_SHA256" \
        "linuxdeploy ${LINUXDEPLOY_VERSION}"
    ensure_tool "$GTK_PLUGIN" "$GTK_PLUGIN_URL" "$GTK_PLUGIN_SHA256" \
        "linuxdeploy-plugin-gtk ${GTK_PLUGIN_COMMIT:0:12}"

    log "Menyiapkan AppDir + pustaka GTK3 (linuxdeploy)"
    ARCH=x86_64 DEPLOY_GTK_VERSION=3 PATH="${TOOLS_DIR}:${PATH}" \
        APPIMAGE_EXTRACT_AND_RUN=1 \
        "$LINUXDEPLOY" --appdir "$APPDIR" \
            --executable "${ROOT}/src/${APP}" \
            --desktop-file "$DESKTOP_SRC" \
            --icon-file "$ICON" \
            --plugin gtk >/dev/null 2>"${ROOT}/build/linuxdeploy.log" \
        || { tail -n 30 "${ROOT}/build/linuxdeploy.log" >&2;
             die "linuxdeploy gagal (lihat build/linuxdeploy.log)" ; }

    [ -f "$APPDIR/AppRun" ] || die "linuxdeploy tidak membuat AppRun"
else
    warn "GTK3 tidak dibundel: mesin tujuan harus punya GTK3 (Arch: pacman -S gtk3)"
    install -Dm755 "${ROOT}/src/${APP}" "$APPDIR/usr/bin/${APP}"
    install -Dm644 "$ICON" "$APPDIR/${APP}.png"
    install -Dm644 "$ICON" \
        "$APPDIR/usr/share/icons/hicolor/256x256/apps/${APP}.png"
    install -Dm644 "$DESKTOP_SRC" "$APPDIR/usr/share/applications/${APP}.desktop"
    ln -sf "usr/share/applications/${APP}.desktop" "$APPDIR/${APP}.desktop"
    cat > "$APPDIR/AppRun" <<'EOF'
#!/bin/sh
# AppRun minimal: launcher C menemukan engine sendiri lewat /proc/self/exe.
HERE="$(dirname "$(readlink -f "$0")")"
exec "$HERE/usr/bin/pvz-native" "$@"
EOF
    chmod 0755 "$APPDIR/AppRun"
fi

# Launcher lama mungkin sudah ada di AppDir (dibuat linuxdeploy); timpa dengan
# hasil build supaya versi di AppImage selalu yang baru dikompilasi.
install -Dm755 "${ROOT}/src/${APP}" "$APPDIR/usr/bin/${APP}"

# RUNPATH harus diatur ULANG setelah penimpaan di atas. Launcher memakai
# usr/lib untuk GTK3; engine (kalau dinamis) memakai usr/lib lewat ../..
if command -v patchelf >/dev/null 2>&1; then
    set_rpath "$APPDIR/usr/bin/${APP}" '$ORIGIN/../lib'
    if [ "$ENGINE_STATIC" -eq 0 ]; then
        set_rpath "$APPDIR/usr/lib/${APP}/engine/pvz-portable" '$ORIGIN/../..'
    fi
else
    warn "patchelf tidak ada: AppImage akan memakai pustaka sistem"
fi

# --- AppRun: default ke X11 (XWayland) bila tersedia ---------------------
# Khusus AppImage. SDL2 di Wayland menggambar kanvas 4:3 di dalam jendela
# 16:9; X11/XWayland merender seluruh layar. Launcher dan paket .deb tidak
# diubah — ini hanya pembungkus AppImage.
if ! grep -q 'PVZ_APPIMAGE_X11' "$APPDIR/AppRun"; then
    APP_RUN_TMP="$(mktemp)"
    awk '
        /^exec / && !done {
            print "# PVZ_APPIMAGE_X11: pilih X11/XWayland bila tersedia"
            print "if [ -z \"${SDL_VIDEODRIVER:-}\" ] && [ -n \"${DISPLAY:-}\" ]; then"
            print "    export SDL_VIDEODRIVER=x11"
            print "fi"
            done = 1
        }
        { print }
    ' "$APPDIR/AppRun" > "$APP_RUN_TMP"
    install -Dm755 "$APP_RUN_TMP" "$APPDIR/AppRun"
    rm -f "$APP_RUN_TMP"
fi

# --- ikon semua ukuran (linuxdeploy hanya menyalin satu)
for size in 48 64 128 256 512; do
    src="${ROOT}/icons/${APP}-${size}.png"
    [ -f "$src" ] || continue
    install -Dm644 "$src" \
        "$APPDIR/usr/share/icons/hicolor/${size}x${size}/apps/${APP}.png"
done

# --- desktop entry: buang kunci non-standar yang ditolak appimagetool
DESKTOP_OUT="$APPDIR/usr/share/applications/${APP}.desktop"
grep -v -E '^(Developer|X-Developer)=' "$DESKTOP_SRC" > "$DESKTOP_OUT"
sed -i -E "s|^Exec=.*|Exec=${APP} %f|" "$DESKTOP_OUT"
if [ ! -e "$APPDIR/${APP}.desktop" ] || [ -L "$APPDIR/${APP}.desktop" ]; then
    ln -sf "usr/share/applications/${APP}.desktop" "$APPDIR/${APP}.desktop"
fi

# --------------------------------------------------------- bangun AppImage
mkdir -p "$TOOLS_DIR"
APPIMAGETOOL="${TOOLS_DIR}/appimagetool"
TYPE2_RUNTIME="${TOOLS_DIR}/runtime-x86_64"
ensure_tool "$APPIMAGETOOL" "$APPIMAGETOOL_URL" "$APPIMAGETOOL_SHA256" \
    "appimagetool ${APPIMAGETOOL_VERSION}"
ensure_tool "$TYPE2_RUNTIME" "$TYPE2_RUNTIME_URL" "$TYPE2_RUNTIME_SHA256" \
    "type2-runtime ${TYPE2_RUNTIME_VERSION}"

mkdir -p "$OUT_DIR"
OUT="${OUT_DIR}/${APP}-${VERSION}-x86_64.AppImage"
log "Membuat $(basename "$OUT")"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 \
    "$APPIMAGETOOL" --runtime-file "$TYPE2_RUNTIME" "$APPDIR" "$OUT" >/dev/null
chmod 0755 "$OUT"
( cd "$OUT_DIR" && sha256sum "$(basename "$OUT")" > "$(basename "$OUT").sha256" )

# ------------------------------------------------------------------ uji
log "Menguji AppImage"
TEST_HOME="$(mktemp -d)"
trap 'rm -rf "$TEST_HOME"' EXIT

appimage_run() {
    XDG_DATA_HOME="$TEST_HOME" XDG_CONFIG_HOME="$TEST_HOME/config" \
        "$OUT" "$@" 2>/dev/null \
        || XDG_DATA_HOME="$TEST_HOME" XDG_CONFIG_HOME="$TEST_HOME/config" \
           APPIMAGE_EXTRACT_AND_RUN=1 "$OUT" "$@"
}

WHERE="$(appimage_run --where)" || die "uji gagal: launcher tidak bisa dijalankan"
printf '%s\n' "$WHERE" | sed 's/^/    /'
printf '%s\n' "$WHERE" | grep -q '^saves  *: ' \
    || die "uji gagal: --where tidak mencetak direktori saves"

( cd "$TEST_HOME" && "$OUT" --appimage-extract >/dev/null 2>&1 ) \
    || die "uji gagal: AppImage tidak bisa diekstrak"
EXTRACTED_ENGINE="$TEST_HOME/squashfs-root/usr/lib/${APP}/engine/pvz-portable"
[ -x "$EXTRACTED_ENGINE" ] \
    || die "uji gagal: engine tidak ada di dalam AppImage"
check_patched_engine "$EXTRACTED_ENGINE" "engine dalam AppImage"

log "Selesai."
printf '   AppImage : %s\n' "$OUT"
printf '   ukuran   : %s\n' "$(du -h "$OUT" | cut -f1)"
printf '   sha256   : %s\n' "$(cut -d' ' -f1 "${OUT}.sha256")"
echo
printf 'Coba langsung : %s\n' "$OUT"
printf 'Integrasi menu: pakai appimaged/AppImageLauncher, atau jalankan berkasnya langsung.\n'
