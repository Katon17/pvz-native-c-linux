#!/usr/bin/env bash
# pvz-native-linux
# Copyright (C) 2026 Katon Bagaskoro <cimong2356@gmail.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See LICENSE for the full text.

# build-flatpak.sh — bangun Flatpak pvz-native dari sumber.
#
# Pemakaian:
#   ./build-flatpak.sh                 # bangun + ekspor bundle ke release/
#   ./build-flatpak.sh --install       # sekalian pasang ke Flatpak pengguna
#   ./build-flatpak.sh --jobs 2        # paralel (butuh RAM cukup)
#   ./build-flatpak.sh --out DIR       # tulis hasil ke direktori lain
#   ./build-flatpak.sh --check-engine FILE
#                                      # hanya cek penanda patch engine
#
# Manifest ada di packaging/flatpak/io.github.katon17.pvz-native.yml.
# Launcher, engine PvZ-Portable 0.2.7 + patches/widescreen.patch, libopenmpt,
# dan cabextract semuanya dibangun dari sumber yang dipin SHA-256 di manifest;
# flatpak-builder memverifikasi checksum setiap arsip yang diunduh.
#
# Hasil: release/pvz-native-<versi>-x86_64.flatpak (+ .sha256)

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP="pvz-native"
APP_ID="io.github.katon17.pvz-native"
MANIFEST="${ROOT}/packaging/flatpak/${APP_ID}.yml"

VERSION="$(tr -d '[:space:]' < "${ROOT}/VERSION" 2>/dev/null || true)"
VERSION="${VERSION:-0.1.0}"

OUT_DIR="${ROOT}/release"
BUILD_DIR="${ROOT}/build/flatpak"
JOBS=1
DO_INSTALL=0
CHECK_ENGINE=""

RUNTIME="org.freedesktop.Platform"
RUNTIME_VERSION="26.08"
SDK="org.freedesktop.Sdk"
RUNTIME_REPO_URL="https://flathub.org/repo/flathub.flatpakrepo"

log()  { printf '\033[1;32m==>\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m!!\033[0m %s\n' "$*" >&2; }
die()  { printf '\033[1;31mxx\033[0m %s\n' "$*" >&2; exit 1; }

while [ $# -gt 0 ]; do
    case "$1" in
        --install) DO_INSTALL=1; shift ;;
        --jobs)    JOBS="$2"; shift 2 ;;
        --version) VERSION="$2"; shift 2 ;;
        --out)     OUT_DIR="$2"; shift 2 ;;
        --check-engine) CHECK_ENGINE="$2"; shift 2 ;;
        -h|--help) sed -n '2,25p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *)         die "argumen tidak dikenal: $1" ;;
    esac
done

command -v strings >/dev/null \
    || die "strings tidak ditemukan; binutils wajib untuk memeriksa penanda patch engine."

# Pemeriksaan strings ini WAJIB. Engine upstream polos tidak punya panel
# Tentang/Cheats maupun Fill Screen; kalau penanda tidak lengkap, build berhenti
# alih-alih menghasilkan Flatpak tanpa patch secara diam-diam.
check_patched_engine() { # check_patched_engine <biner> <konteks>
    local bin="$1" context="$2" list marker
    [ -f "$bin" ] || die "$context tidak ditemukan: $bin"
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

Bangun engine dari sumber lewat manifest Flatpak atau docs/BUILDING.md bagian 3."
        fi
    done
    rm -f "$list"
}

if [ -n "${CHECK_ENGINE}" ]; then
    check_patched_engine "${CHECK_ENGINE}" "engine ${CHECK_ENGINE}"
    log "Engine ber-patch: ${CHECK_ENGINE}"
    exit 0
fi

command -v flatpak >/dev/null || die "flatpak tidak ditemukan (Arch: sudo pacman -S flatpak)"
command -v flatpak-builder >/dev/null \
    || die "flatpak-builder tidak ditemukan (Arch: sudo pacman -S flatpak-builder)"
command -v sha256sum >/dev/null || die "sha256sum tidak ditemukan (coreutils)"

flatpak_ref_installed() { # flatpak_ref_installed <ref>
    flatpak info "$1" >/dev/null 2>&1 || flatpak info --user "$1" >/dev/null 2>&1
}

if ! flatpak_ref_installed "${RUNTIME}//${RUNTIME_VERSION}"; then
    die "runtime ${RUNTIME}//${RUNTIME_VERSION} belum terpasang.
  flatpak remote-add --if-not-exists flathub ${RUNTIME_REPO_URL}
  flatpak install --user flathub ${RUNTIME}//${RUNTIME_VERSION}"
fi
if ! flatpak_ref_installed "${SDK}//${RUNTIME_VERSION}"; then
    die "SDK ${SDK}//${RUNTIME_VERSION} belum terpasang.
  flatpak remote-add --if-not-exists flathub ${RUNTIME_REPO_URL}
  flatpak install --user flathub ${SDK}//${RUNTIME_VERSION}"
fi

mkdir -p "${BUILD_DIR}/repo" "${BUILD_DIR}/state" "${OUT_DIR}"

BUILD_TREE="${BUILD_DIR}/files"
APP_FILES="${BUILD_TREE}/files"

STATE_ARGS=()
HELP_TEXT="$(flatpak-builder --help 2>&1 || true)"
case "${HELP_TEXT}" in
    *--state-dir*) STATE_ARGS=(--state-dir="${BUILD_DIR}/state") ;;
    *) warn "flatpak-builder lama tanpa --state-dir; memakai .flatpak-builder di direktori kerja" ;;
esac

log "Membangun Flatpak ${APP_ID} (jobs=${JOBS})"
flatpak-builder --user --force-clean --disable-rofiles-fuse \
    --jobs="${JOBS}" \
    --default-branch=stable \
    --repo="${BUILD_DIR}/repo" \
    "${STATE_ARGS[@]}" \
    "${BUILD_TREE}" "${MANIFEST}"

ENGINE="${APP_FILES}/lib/${APP}/engine/pvz-portable"
[ -x "${ENGINE}" ] || die "engine tidak ditemukan di ${ENGINE}"

log "Memeriksa penanda patch engine"
check_patched_engine "${ENGINE}" "engine ${ENGINE}"

# Jangan pernah mengemas aset game milik PopCap/EA.
if find "${APP_FILES}" \( -name 'main.pak' -o -name 'LawnStrings*' \
        -o -path '*/properties' \) -print -quit | grep -q .; then
    die "ada aset game di dalam build Flatpak — ini tidak boleh."
fi

log "Mengekspor bundle"
BUNDLE="${OUT_DIR}/${APP}-${VERSION}-x86_64.flatpak"
flatpak build-bundle --arch=x86_64 --runtime-repo="${RUNTIME_REPO_URL}" \
    "${BUILD_DIR}/repo" "${BUNDLE}" "${APP_ID}" stable

( cd "${OUT_DIR}" && sha256sum "$(basename "${BUNDLE}")" \
    > "$(basename "${BUNDLE}").sha256" )

if [ "${DO_INSTALL}" -eq 1 ]; then
    log "Memasang Flatpak ke pengguna"
    flatpak install --user -y --reinstall "${BUNDLE}"
fi

log "Selesai."
printf '   bundle : %s\n' "${BUNDLE}"
printf '   ukuran : %s\n' "$(du -h "${BUNDLE}" | cut -f1)"
printf '   sha256 : %s\n' "$(cut -d' ' -f1 "${BUNDLE}.sha256")"
echo
echo "Pasang   : flatpak install --user ${BUNDLE}"
echo "Jalankan : flatpak run ${APP_ID}"
echo "Setup    : flatpak run ${APP_ID} --setup"
