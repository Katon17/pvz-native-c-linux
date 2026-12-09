#!/usr/bin/env bash
# pvz-native-linux-c
# Copyright (C) 2026 Katon Bagaskoro <cimong2356@gmail.com>
# GPL-3.0-or-later — lihat LICENSE.
#
# push-to-github.sh — terbitkan repo ini ke GitHub dalam satu perintah.
#
#   ./push-to-github.sh                      # HTTPS, repo Katon17/pvz-native-linux-c
#   ./push-to-github.sh --ssh                # pakai SSH
#   ./push-to-github.sh --repo namalain      # nama repo lain
#   ./push-to-github.sh --no-release         # push + tag saja, tanpa unggah berkas
#   ./push-to-github.sh --url URL            # remote lain (GitHub Enterprise, self-host)
#   ./push-to-github.sh --dry-run            # cek semua, tidak mengubah apa pun
#
# Aman dijalankan berulang: remote yang sudah benar tidak diubah, tag yang
# sudah ada tidak dibuat ulang, rilis yang sudah ada hanya ditambah berkasnya.

set -euo pipefail

# ---------------------------------------------------------------- pengaturan
GITHUB_USER="${GITHUB_USER:-Katon17}"
REPO_NAME="pvz-native-linux-c"
PROTO="https"
DO_RELEASE=1
DRY_RUN=0
ALLOW_DIRTY=0
FORCE_REMOTE=0
REMOTE_OVERRIDE=""
ASSETS=()

# ---------------------------------------------------------------- argumen
while [ $# -gt 0 ]; do
    case "$1" in
        --ssh)          PROTO="ssh" ;;
        --https)        PROTO="https" ;;
        --repo)         REPO_NAME="$2"; shift ;;
        --user)         GITHUB_USER="$2"; shift ;;
        --no-release)   DO_RELEASE=0 ;;
        --dry-run)      DRY_RUN=1 ;;
        --allow-dirty)  ALLOW_DIRTY=1 ;;
        --force-remote) FORCE_REMOTE=1 ;;
        --url)          REMOTE_OVERRIDE="$2"; shift ;;
        -h|--help)      sed -n '7,17p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *)              printf 'argumen tidak dikenal: %s\n' "$1" >&2; exit 2 ;;
    esac
    shift
done

# ---------------------------------------------------------------- util
c()  { printf '\033[%sm%s\033[0m' "$1" "$2"; }
log()  { printf '%s %s\n' "$(c '1;32' '==>')" "$*"; }
step() { printf '%s %s\n' "$(c '1;36' ' •')" "$*"; }
warn() { printf '%s %s\n' "$(c '1;33' '!!')" "$*" >&2; }
die()  { printf '%s %s\n' "$(c '1;31' 'xx')" "$*" >&2; exit 1; }

run() {
    # Menjalankan perintah, atau hanya mencetaknya saat --dry-run.
    if [ "$DRY_RUN" -eq 1 ]; then
        printf '   %s %s\n' "$(c '2' '[dry-run]')" "$*"
    else
        "$@"
    fi
}

# ---------------------------------------------------------------- cek awal
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

log "Memeriksa prasyarat"

command -v git >/dev/null || die "git tidak terpasang"
git rev-parse --git-dir >/dev/null 2>&1 || die "$ROOT bukan repo git"

VERSION="$(tr -d '[:space:]' < VERSION 2>/dev/null || true)"
[ -n "$VERSION" ] || die "berkas VERSION kosong atau tidak ada"
TAG="v${VERSION}"
step "versi ${VERSION}  →  tag ${TAG}"

# Branch yang akan didorong.
BRANCH="$(git rev-parse --abbrev-ref HEAD)"
[ "$BRANCH" = "HEAD" ] && die "sedang detached HEAD — pindah ke branch dulu"
step "branch ${BRANCH}"

# Commit harus ada.
git rev-parse HEAD >/dev/null 2>&1 || die "belum ada commit di repo ini"
step "commit $(git rev-parse --short HEAD) — $(git log -1 --pretty=%s)"

# Perubahan yang belum di-commit: menolak, karena rilis harus dari commit bersih.
if [ -n "$(git status --porcelain)" ]; then
    if [ "$ALLOW_DIRTY" -eq 1 ]; then
        warn "ada perubahan belum di-commit (dilanjutkan karena --allow-dirty)"
    else
        git status --short >&2
        die "masih ada perubahan belum di-commit. Commit dulu, atau pakai --allow-dirty"
    fi
else
    step "working tree bersih"
fi

# ---------------------------------------------------------------- remote
case "$PROTO" in
    ssh)   REMOTE_URL="git@github.com:${GITHUB_USER}/${REPO_NAME}.git" ;;
    https) REMOTE_URL="https://github.com/${GITHUB_USER}/${REPO_NAME}.git" ;;
esac
WEB_URL="https://github.com/${GITHUB_USER}/${REPO_NAME}"

# --url menimpa alamat yang dihitung di atas (GitHub Enterprise, mirror, dsb).
if [ -n "$REMOTE_OVERRIDE" ]; then
    REMOTE_URL="$REMOTE_OVERRIDE"
    # Untuk tampilan akhir: buang ".git" dan bentuk URL web-nya kalau HTTPS.
    WEB_URL="${REMOTE_OVERRIDE%.git}"
    WEB_URL="${WEB_URL/git@github.com:/https://github.com/}"
fi

log "Menyiapkan remote origin"
if git remote get-url origin >/dev/null 2>&1; then
    CURRENT="$(git remote get-url origin)"
    if [ "$CURRENT" = "$REMOTE_URL" ]; then
        step "origin sudah benar: ${CURRENT}"
    elif [ "$FORCE_REMOTE" -eq 1 ]; then
        warn "mengganti origin: ${CURRENT} → ${REMOTE_URL}"
        run git remote set-url origin "$REMOTE_URL"
    else
        die "origin sudah menunjuk ke URL lain:

    sekarang : ${CURRENT}
    diminta  : ${REMOTE_URL}

Kalau memang mau mengganti, jalankan ulang dengan --force-remote.
Kalau repo tujuan berbeda, sebutkan lewat --repo namalain."
    fi
else
    step "menambah origin → ${REMOTE_URL}"
    run git remote add origin "$REMOTE_URL"
fi

# ---------------------------------------------------------------- repo GitHub
log "Memeriksa repo tujuan di GitHub"
HAVE_GH=0
GH_AUTHED=0
if command -v gh >/dev/null 2>&1; then
    HAVE_GH=1
    if gh auth status >/dev/null 2>&1; then
        GH_AUTHED=1
        step "gh terpasang dan sudah login"
    else
        warn "gh terpasang tapi belum login — jalankan: gh auth login"
    fi
else
    warn "gh (GitHub CLI) tidak terpasang — rilis harus diunggah manual nanti"
fi

REPO_EXISTS=0
if [ "$HAVE_GH" -eq 1 ] && [ "$GH_AUTHED" -eq 1 ]; then
    if gh repo view "${GITHUB_USER}/${REPO_NAME}" >/dev/null 2>&1; then
        REPO_EXISTS=1
        step "repo ${GITHUB_USER}/${REPO_NAME} sudah ada"
    else
        warn "repo ${GITHUB_USER}/${REPO_NAME} belum ada di GitHub"
        if [ "$DRY_RUN" -eq 0 ]; then
            printf '   Buat sekarang sebagai repo publik? [y/N] '
            read -r JAWAB || JAWAB="n"
            if [ "${JAWAB,,}" = "y" ]; then
                log "Membuat repo ${GITHUB_USER}/${REPO_NAME}"
                # JANGAN pakai --source/--remote/--push di sini.
                # `origin` sudah kita buat sendiri di langkah sebelumnya, jadi
                # `--remote origin` membuat gh gagal dengan
                #   X Unable to add remote "origin"
                # (bug 0.9.0 — repo terbentuk tapi tidak ada commit yang naik).
                # Cukup buat repo kosongnya; dorongan tetap dilakukan di bawah.
                if [ "$DRY_RUN" -eq 1 ]; then
                    printf '   %s gh repo create %s --public\n' \
                        "$(c '2' '[dry-run]')" "${GITHUB_USER}/${REPO_NAME}"
                else
                    if gh repo create "${GITHUB_USER}/${REPO_NAME}" --public \
                        --description "Native Linux launcher for Plants vs. Zombies GOTY — pure C, no Wine, no emulator, no game assets." >/dev/null
                    then
                        step "repo dibuat — dorongan dilakukan di langkah berikutnya"
                        REPO_EXISTS=1
                    else
                        # Gagal bisa berarti "sudah dibuat orang lain / sudah ada";
                        # periksa ulang daripada menebak.
                        if gh repo view "${GITHUB_USER}/${REPO_NAME}" >/dev/null 2>&1; then
                            step "repo ternyata sudah ada — lanjut"
                            REPO_EXISTS=1
                        else
                            die "gagal membuat repo ${GITHUB_USER}/${REPO_NAME}.

Kemungkinan penyebab:
  - nama itu sudah dipakai akun lain
  - token gh tidak punya scope 'repo'
    perbaiki dengan: gh auth refresh -s repo
  - organisasi memblokir pembuatan repo

Buat manual di https://github.com/new (kosong, tanpa README), lalu ulangi."
                        fi
                    fi
                fi
            fi
        fi
    fi
fi

# ---------------------------------------------------------------- push
    log "Mendorong ${BRANCH} ke origin"
    if [ "$DRY_RUN" -eq 1 ]; then
        run git push -u origin "$BRANCH"
    elif ! git push -u origin "$BRANCH"; then
        cat >&2 <<EOF

$(c '1;31' 'xx') dorongan gagal.

Kemungkinan penyebab:
  1. Repo ${GITHUB_USER}/${REPO_NAME} belum ada di GitHub.
     Buat dulu (kosong, tanpa README) di ${WEB_URL} lalu ulangi.
  2. Belum punya hak tulis / belum login.
     Untuk HTTPS, pakai Personal Access Token sebagai password, atau:
         gh auth login && gh auth setup-git
  3. Untuk SSH, kunci belum terdaftar:
         ssh -T git@github.com    # harus menyapa ${GITHUB_USER}
EOF
        exit 1
    fi

# ---------------------------------------------------------------- tag
log "Menandai rilis ${TAG}"
if git rev-parse "$TAG" >/dev/null 2>&1; then
    step "tag ${TAG} sudah ada, dilewati"
else
    run git tag -a "$TAG" -m "pvz-native ${VERSION}"
fi
if [ "$DRY_RUN" -eq 1 ]; then
    run git push origin "$TAG"
elif git ls-remote --tags origin "$TAG" 2>/dev/null | grep -q "$TAG"; then
    step "tag ${TAG} sudah ada di remote"
else
    git push origin "$TAG"
fi

# ---------------------------------------------------------------- rilis
if [ "$DO_RELEASE" -eq 0 ]; then
    log "Melewati unggah berkas rilis (--no-release)"
else
    log "Menyiapkan berkas rilis"
    for f in \
        "release/pvz-native_${VERSION}_amd64.deb" \
        "release/pvz-native_${VERSION}_amd64.deb.sha256" \
        "release/pvz-native-${VERSION}-x86_64.tar.gz" \
        "release/pvz-native-${VERSION}-x86_64.tar.gz.sha256" \
        "release/pvz-native-linux-c-src-${VERSION}.tar.gz"
    do
        if [ -f "$f" ]; then
            ASSETS+=("$f")
            step "$(basename "$f")  ($(du -h "$f" | cut -f1))"
        else
            warn "belum ada: $f"
        fi
    done
    [ "${#ASSETS[@]}" -gt 0 ] || die "tidak ada berkas rilis — jalankan ./scripts/release.sh dulu"

    # Verifikasi checksum sebelum diunggah: jangan pernah menerbitkan berkas
    # yang tidak cocok dengan .sha256-nya.
    for f in release/*.sha256; do
        [ -f "$f" ] || continue
        if ( cd release && sha256sum -c "$(basename "$f")" >/dev/null 2>&1 ); then
            step "$(basename "$f") cocok"
        else
            die "checksum tidak cocok: $f — bangun ulang dengan ./scripts/release.sh"
        fi
    done

    if [ "$HAVE_GH" -eq 1 ] && [ "$GH_AUTHED" -eq 1 ]; then
        if gh release view "$TAG" --repo "${GITHUB_USER}/${REPO_NAME}" >/dev/null 2>&1; then
            log "Rilis ${TAG} sudah ada — mengunggah/menimpa berkasnya"
            run gh release upload "$TAG" "${ASSETS[@]}" \
                --repo "${GITHUB_USER}/${REPO_NAME}" --clobber
        else
            log "Membuat rilis ${TAG} di GitHub"
            NOTES="$(mktemp)"
            # Ambil hanya bagian changelog untuk versi ini.
            awk -v ver="[${VERSION}]" '
                $0 ~ "^## " ver { flag=1; next }
                /^## \[/ { flag=0 }
                flag
            ' CHANGELOG.md > "$NOTES" || true
            [ -s "$NOTES" ] || printf 'pvz-native %s\n' "$VERSION" > "$NOTES"
            run gh release create "$TAG" "${ASSETS[@]}" \
                --repo "${GITHUB_USER}/${REPO_NAME}" \
                --title "pvz-native ${VERSION}" \
                --notes-file "$NOTES"
            rm -f "$NOTES"
        fi
    else
        warn "Melewati unggah otomatis (gh tidak siap)"
        cat <<EOF

   Unggah manual:
     1. Buka ${WEB_URL}/releases/new
     2. Pilih tag ${TAG}
     3. Unggah berkas berikut dari folder release/:
EOF
        for f in "${ASSETS[@]}"; do printf '          %s\n' "$(basename "$f")"; done
    fi
fi

# ---------------------------------------------------------------- ringkasan
echo
log "Selesai"
cat <<EOF

   Repo    : ${WEB_URL}
   Rilis   : ${WEB_URL}/releases/tag/${TAG}
   Commit  : $(git rev-parse --short HEAD)  (${BRANCH})
   Tag     : ${TAG}

   Periksa setelah beberapa menit:
     - badge build & attribution di README berubah hijau
     - halaman rilis memuat ${#ASSETS[@]} berkas, termasuk .sha256

   Description repo:
     Native Linux launcher for Plants vs. Zombies GOTY — pure C, no Wine,
     no emulator, no game assets.

   Topics:
     plants-vs-zombies, linux, native, c, sdl2, debian, game-port
EOF
