#!/usr/bin/env bash
set -euo pipefail
[ "$#" = 3 ] || { echo 'Usage: bash build-flatpak.sh <sunlight.deb> <lab8-source.tar.gz> <out.flatpak>' >&2; exit 2; }
DEB=$(realpath "$1"); SRC=$(realpath "$2"); OUT=$(realpath -m "$3"); HERE=$(cd -- "$(dirname "$0")" && pwd)
[ ! -e "$OUT" ] || { echo 'Output exists' >&2; exit 1; }
printf '%s  %s\n' f994f928c5de2b4ae23d302abde4d0330cdaaf26139454e64d6634b79d70de7c "$DEB" d9474b0345ff51400db9fb53888b964a25d0f552113428b7e6dc6a629e431431 "$SRC" | sha256sum -c -
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
mkdir -p "$W/extracted" "$W/source" "$W/recipe"
dpkg-deb -x "$DEB" "$W/extracted"; tar xzf "$SRC" -C "$W/source" source/launcher/src
cp "$HERE/io.github.katon17.PvzNativeSunlight.yml" "$HERE/io.github.katon17.PvzNativeSunlight.desktop" "$HERE/pvz-sunlight-flatpak" "$W/recipe/"
cp -a "$W/extracted/opt/pvz-native-sunlight-preview" "$W/recipe/input"
cp -a "$W/extracted/usr/share/doc/pvz-native-sunlight-preview" "$W/recipe/input/doc"
cp "$W/extracted/usr/share/icons/hicolor/256x256/apps/pvz-native-sunlight-preview.png" "$W/recipe/icon.png"
(cd "$W/source/source/launcher" && patch -p1 < "$HERE/launcher-flatpak-path.patch")
cp -a "$W/source/source/launcher/src" "$W/recipe/input/launcher-src"
(cd "$W/recipe" && flatpak-builder --user --force-clean --disable-rofiles-fuse --jobs=2 --default-branch=stable --state-dir="$W/state" --repo="$W/repo" "$W/build" io.github.katon17.PvzNativeSunlight.yml)
flatpak build-bundle --arch=x86_64 --runtime-repo=https://flathub.org/repo/flathub.flatpakrepo "$W/repo" "$OUT" io.github.katon17.PvzNativeSunlight stable
sha256sum "$OUT"
