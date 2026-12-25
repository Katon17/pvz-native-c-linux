#!/usr/bin/env bash
# Construct a separate sunlight preview DEB; never install or modify existing data.
set -euo pipefail
HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
[ "$#" -le 2 ] || { echo "Pemakaian: $0 [DEB-0.9.3] [OUTPUT.deb]" >&2; exit 2; }
OUT="$(realpath -m -- "${2:-$PWD/pvz-native-sunlight-preview_0.4-allmaps1_amd64.deb}")"
[ ! -e "$OUT" ] || { echo "Output sudah ada: $OUT" >&2; exit 1; }
for tool in dpkg-deb sha256sum realpath; do command -v "$tool" >/dev/null || { echo "Tidak ada: $tool" >&2; exit 1; }; done
for file in pvz-portable-ubuntu2404 pvz-native-launcher-ubuntu2404 pvz-sunlight-preview sunlight-preview.patch bundled-default9.patch credits-layout-fix.patch; do [ -f "$HERE/$file" ] || { echo "Tidak ada $HERE/$file" >&2; exit 1; }; done
printf '%s  %s\n' cf57afaa83a3eb38e1bb985071dcb9ac66b938ca0b9c710d9310355ae014ed66 "$HERE/pvz-portable-ubuntu2404" 7d78d1b7dbb8345eb8ba5f5e7b713a9e7f2e97da5d6cf186ae3de09bc7fb25a7 "$HERE/pvz-native-launcher-ubuntu2404" | sha256sum -c -
W="$(mktemp -d -t pvz-sunlight-package.XXXXXXXX)"
trap 'rm -rf -- "$W"' EXIT
if [ "$#" -ge 1 ] && [ -n "$1" ]; then
  DEB="$(realpath -- "$1")"
else
  command -v curl >/dev/null || { echo 'Pasang curl atau berikan file DEB 0.9.3 sebagai argumen.' >&2; exit 1; }
  DEB="$W/skin.deb"
  curl --fail --location --proto '=https' --proto-redir '=https' --retry 3 -o "$DEB" 'https://github.com/Katon17/pvz-native-c-linux/releases/download/skin-animation-0.9.3/pvz-native-skin-animation_0.9.3.deb'
fi
printf '%s  %s\n' 6b3144e4150b3d7659f0f95c7c1f79e362382679f0091c80f048d7a46c437a11 "$DEB" | sha256sum -c -
mkdir "$W/root"
dpkg-deb -R "$DEB" "$W/root"
ROOT="$W/root"
[ -d "$ROOT/opt/pvz-native-skin-animation-lab/share/skin-pvz2/reanim" ] || { echo 'Isi paket dasar tidak sesuai.' >&2; exit 1; }
mv "$ROOT/opt/pvz-native-skin-animation-lab" "$ROOT/opt/pvz-native-sunlight-preview"
P="$ROOT/opt/pvz-native-sunlight-preview"
# The upstream bundle's skin directory is mode 700. After installation it is
# root-owned, so ordinary desktop users need read/traverse access to the skin.
find "$P/share/skin-pvz2" -type d -exec chmod 755 {} +
find "$P/share/skin-pvz2" -type f -exec chmod a+r {} +
install -m 755 "$HERE/pvz-portable-ubuntu2404" "$P/lib/pvz-native/engine/pvz-portable"
install -m 755 "$HERE/pvz-native-launcher-ubuntu2404" "$P/bin/pvz-native"
install -m 755 "$HERE/pvz-sunlight-preview" "$P/bin/pvz-skin-animation-preview"
rm -f "$ROOT/usr/share/applications/pvz-native-skin-animation-lab.desktop"
cat > "$ROOT/usr/share/applications/pvz-native-sunlight-preview.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=PvZ Native - Sunlight Preview
Comment=Pratinjau pencahayaan terpisah, belum teruji untuk seluruh permainan
Exec=/opt/pvz-native-sunlight-preview/bin/pvz-skin-animation-preview
Icon=pvz-native-sunlight-preview
Terminal=false
Categories=Game;
DESKTOP
mv "$ROOT/usr/share/icons/hicolor/256x256/apps/pvz-native-skin-animation-lab.png" "$ROOT/usr/share/icons/hicolor/256x256/apps/pvz-native-sunlight-preview.png"
mv "$ROOT/usr/share/doc/pvz-native-skin-animation-lab" "$ROOT/usr/share/doc/pvz-native-sunlight-preview"
DOC="$ROOT/usr/share/doc/pvz-native-sunlight-preview"
install -m 644 "$HERE/sunlight-preview.patch" "$DOC/sunlight-preview.patch"
install -m 644 "$HERE/bundled-default9.patch" "$DOC/bundled-default9.patch"
install -m 644 "$HERE/credits-layout-fix.patch" "$DOC/credits-layout-fix.patch"
cat > "$DOC/SUNLIGHT-PREVIEW.txt" <<'TEXT'
Sunlight preview is experimental. Separate package and separate profile.
The bundled skin and its license notices remain included. Original game assets
are not included. Close the game and back up saves before the first launch.
First launch copies assets and saves from the existing skin profile when found,
or from the original profile otherwise. Preview saves never sync back.
Warm rays and glow use a procedural GLSL screen-space shader, not occlusion.
Animated projected sprite shadows are approximate and not blurred; particles
are not implemented. The daytime backdrop is dimmed slightly.
Adventure day, pool and roof have warm light; night, fog and boss use blue.
Special garden, aquarium and tree scenes have subdued light without projected
shadows. Actual gameplay, all scenes, graphics drivers and performance untested.
Set PVZ_SUNLIGHT_PREVIEW=0 when starting the wrapper to turn the effect off.
TEXT
cat > "$ROOT/DEBIAN/control" <<'CONTROL'
Package: pvz-native-sunlight-preview
Version: 0.4~allmaps2
Section: games
Priority: optional
Architecture: amd64
Maintainer: Katon Bagaskoro <cimong2356@gmail.com>
Depends: libc6 (>= 2.38), libstdc++6 (>= 13.1), libgcc-s1, libgtk-3-0t64 | libgtk-3-0, libsdl2-2.0-0, libpng16-16t64 | libpng16-16, libjpeg8, libopenmpt0t64 | libopenmpt0, zlib1g, cabextract, zenity, util-linux
Recommends: libgl1-mesa-dri
Homepage: https://github.com/Katon17/pvz-native-c-linux
Description: Separate experimental PvZ Native sunlight preview
 Includes converted PVZ2PAK skin; requires separate original game assets.
 Light and projected shadow effects are a prototype; full gameplay unverified.
CONTROL
# dpkg preserves modes of existing directories on upgrade; fix the package's
# skin directory on configure, including upgrades from sunlight1/sunlight2.
cat > "$ROOT/DEBIAN/postinst" <<'POSTINST'
#!/bin/sh
set -e
if [ "$1" = configure ]; then
    for p in /opt/pvz-native-sunlight-preview /opt/pvz-native-sunlight-preview/share /opt/pvz-native-sunlight-preview/share/skin-pvz2; do
        if [ -L "$p" ]; then
            echo "Sunlight Preview: refusing to change permissions through symlink: $p" >&2
            exit 1
        fi
    done
    dir=/opt/pvz-native-sunlight-preview/share/skin-pvz2
    if [ -d "$dir" ]; then chmod 755 "$dir"; fi
fi
exit 0
POSTINST
chmod 755 "$ROOT/DEBIAN/postinst"
mkdir -p -- "$(dirname -- "$OUT")"
dpkg-deb --root-owner-group --build "$ROOT" "$W/output.deb"
# Atomic no-clobber publication, even if another process created OUT meanwhile.
if ! ln -- "$W/output.deb" "$OUT" 2>/dev/null; then
  # Cross-filesystem: noclobber also refuses an existing path.
  ( set -o noclobber; cat "$W/output.deb" > "$OUT" ) || { echo 'Tidak dapat membuat output tanpa menimpa.' >&2; exit 1; }
fi
sha256sum "$OUT"
echo "Dibuat: $OUT"
