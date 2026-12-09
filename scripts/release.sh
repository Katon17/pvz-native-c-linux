#!/usr/bin/env bash
# pvz-native-linux-c
# Copyright (C) 2026 Katon Bagaskoro <cimong2356@gmail.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See LICENSE for the full text.
#
# release.sh — siapkan semua berkas untuk satu rilis GitHub.
#
# Pemakaian:
#   ./scripts/release.sh            # paket + checksum + tarball sumber
#   ./scripts/release.sh --check    # hanya verifikasi, tidak menulis apa pun
#
# Hasil di release/:
#   pvz-native_<versi>_amd64.deb            paket siap pasang
#   pvz-native_<versi>_amd64.deb.sha256     checksum paket
#   pvz-native-<versi>-x86_64.tar.gz        build portabel (tar)
#   pvz-native-<versi>-x86_64.tar.gz.sha256 checksum tar
#   pvz-native-linux-c-src-<versi>.tar.gz   tarball sumber (tanpa aset/biner)

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(tr -d '[:space:]' < "${ROOT}/VERSION")"
APP="pvz-native"
REL="${ROOT}/release"
CHECK_ONLY=0

[ "${1:-}" = "--check" ] && CHECK_ONLY=1

log() { printf '\033[1;32m==>\033[0m %s\n' "$*"; }
die() { printf '\033[1;31mxx\033[0m %s\n' "$*" >&2; exit 1; }

# --- 1. versi harus konsisten di semua tempat -------------------------------
log "Memeriksa konsistensi versi ${VERSION}"
for f in src/pvznative.h README.md README.id.md; do
    grep -q "${VERSION}" "${ROOT}/${f}" \
        || die "${f} tidak menyebut versi ${VERSION} — perbarui dulu."
done
grep -q "^## \[${VERSION}\]" "${ROOT}/CHANGELOG.md" \
    || die "CHANGELOG.md belum punya entri [${VERSION}]"

# --- 2. paket ---------------------------------------------------------------
if [ "$CHECK_ONLY" -eq 0 ]; then
    log "Membangun paket .deb"
    "${ROOT}/build-deb.sh"
else
    [ -f "${REL}/${APP}_${VERSION}_amd64.deb" ] \
        || die "paket belum ada: jalankan ./build-deb.sh dulu"
fi

DEB="${REL}/${APP}_${VERSION}_amd64.deb"
[ -f "$DEB" ] || die "paket tidak ditemukan: $DEB"

# --- 3. checksum ------------------------------------------------------------
if [ "$CHECK_ONLY" -eq 0 ]; then
    log "Menulis checksum"
    ( cd "$REL" && sha256sum "${APP}_${VERSION}_amd64.deb" > "${APP}_${VERSION}_amd64.deb.sha256" )
    if [ -f "${REL}/${APP}-${VERSION}-x86_64.tar.gz" ]; then
        ( cd "$REL" && sha256sum "${APP}-${VERSION}-x86_64.tar.gz" > "${APP}-${VERSION}-x86_64.tar.gz.sha256" )
    fi
fi

# --- 4. verifikasi isi paket ------------------------------------------------
log "Memverifikasi paket"
( cd "$REL" && sha256sum -c ./*.sha256 )

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
dpkg-deb -x "$DEB" "$TMP"

# Jangan pernah mengirim aset game.
if find "$TMP" | grep -qiE 'main\.pak$|LawnStrings|properties/'; then
    die "paket memuat aset game — ini tidak boleh dirilis."
fi
# Engine harus ada dan libjpeg harus statis.
[ -x "$TMP/usr/lib/${APP}/engine/pvz-portable" ] || die "engine hilang dari paket"
if objdump -p "$TMP/usr/lib/${APP}/engine/pvz-portable" | grep -q libjpeg; then
    die "engine menautkan libjpeg dinamis — akan gagal di mesin pengguna."
fi
[ -x "$TMP/usr/bin/${APP}" ] || die "launcher hilang dari paket"

# --- 5. tarball sumber ------------------------------------------------------
if [ "$CHECK_ONLY" -eq 0 ]; then
    log "Membuat tarball sumber"
    ( cd "$(dirname "$ROOT")" && tar czf "${REL}/${APP}-linux-c-src-${VERSION}.tar.gz" \
        --exclude='*/release' \
        --exclude='*/__pycache__' --exclude='*.pyc' \
        --exclude='*/src/*.o' \
        --exclude='*/src/pvz-native' \
        --exclude='*/lib/pvz-native/engine/pvz-portable' \
        "$(basename "$ROOT")" )
fi

# --- 6. ringkasan -----------------------------------------------------------
echo
log "Siap dirilis — versi ${VERSION}"
for f in "$REL"/*.deb "$REL"/*.tar.gz; do
    [ -f "$f" ] || continue
    printf '   %-46s %s  %s\n' "$(basename "$f")" \
        "$(du -h "$f" | cut -f1)" "$(sha256sum "$f" | cut -c1-16)…"
done
cat <<'EOF'

Unggah ke GitHub:
  git tag -a "v<versi>" -m "pvz-native <versi>"
  git push origin main --tags
  gh release create "v<versi>" release/*.deb release/*.tar.gz release/*.sha256 \
     --title "pvz-native <versi>" --notes-file CHANGELOG.md
EOF
