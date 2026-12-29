#!/usr/bin/env bash
# Run with Flatpak, Flatpak Builder, elfutils and freedesktop SDK+Platform 25.08.
# JPEG8 binary and copyright come from Ubuntu 24.04 libjpeg-turbo8 2.1.5-2ubuntu2.
set -euo pipefail
[ $# -eq 5 ] || { echo 'Usage: build-flatpak.sh 0.9.6.deb lab8-source.tar.gz libjpeg.so.8.2.2 jpeg-copyright OUT.flatpak' >&2; exit 2; }
DEB=$(realpath "$1"); SRC=$(realpath "$2"); JPEG=$(realpath "$3"); LICENSE=$(realpath "$4"); OUT=$(realpath -m "$5"); HERE=$(cd "$(dirname "$0")" && pwd)
[ ! -e "$OUT" ] || { echo 'Output exists' >&2; exit 1; }
printf '%s  %s\n' 558de7ff8a447e14780616320ef1fca98bb031511f32fa1a76e30a20caed32e0 "$DEB" d9474b0345ff51400db9fb53888b964a25d0f552113428b7e6dc6a629e431431 "$SRC" ac09f2cd6f8a3b8e3cb123999ce275f9bcbe31c6cf9e20212c8f297772591d15 "$JPEG" | sha256sum -c -
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; mkdir -p "$W/extracted" "$W/source" "$W/recipe"
dpkg-deb -x "$DEB" "$W/extracted"; tar xzf "$SRC" -C "$W/source" source/launcher/src
cp -a "$W/extracted/opt/pvz-native-game" "$W/recipe/input"; cp -a "$W/source/source/launcher/src" "$W/recipe/input/launcher-src"
sed -i -e 's@#define PVZ_ENGINE_DEFAULT "/usr/lib/" PVZ_APP_NAME "/engine/pvz-portable"@#define PVZ_ENGINE_DEFAULT "/app/lib/pvz-native/engine/pvz-portable"@' -e 's/#define PVZ_VERSION   "0.9.2"/#define PVZ_VERSION   "0.9.6"/' "$W/recipe/input/launcher-src/pvznative.h"
cp "$JPEG" "$W/recipe/input/libjpeg.so.8.2.2"; cp "$LICENSE" "$W/recipe/input/libjpeg-copyright.txt"
cp -a "$W/extracted/usr/share/doc/pvz-native-game" "$W/recipe/input/doc"; cp "$W/extracted/usr/share/icons/hicolor/256x256/apps/pvz-native-game.png" "$W/recipe/icon.png"
cp "$HERE/io.github.katon17.PvzNativeGame.yml" "$HERE/io.github.katon17.PvzNativeGame.desktop" "$HERE/pvz-native-flatpak" "$W/recipe/"
(cd "$W/recipe" && flatpak-builder --user --force-clean --disable-rofiles-fuse --jobs=2 --default-branch=stable --state-dir="$W/state" --repo="$W/repo" "$W/build" io.github.katon17.PvzNativeGame.yml)
flatpak build-bundle --arch=x86_64 --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo "$W/repo" "$OUT" io.github.katon17.PvzNativeGame stable
sha256sum "$OUT"
