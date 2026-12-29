#!/usr/bin/env bash
# Build inside Ubuntu 24.04 x86_64 with GTK3 development files, patchelf,
# cabextract, libmspack, desktop-file-utils and the pinned tools directory.
set -euo pipefail
[ $# -eq 4 ] || { echo 'Usage: build-appimage.sh 0.9.6.deb lab8-source.tar.gz TOOLS_DIR OUTPUT.AppImage' >&2; exit 2; }
DEB=$(realpath "$1"); SRC=$(realpath "$2"); TOOLS=$(realpath "$3"); OUT=$(realpath -m "$4"); [ ! -e "$OUT" ] || { echo 'Output exists' >&2; exit 1; }
printf '%s  %s\n' 558de7ff8a447e14780616320ef1fca98bb031511f32fa1a76e30a20caed32e0 "$DEB" d9474b0345ff51400db9fb53888b964a25d0f552113428b7e6dc6a629e431431 "$SRC" 36afdc02a991409fc418c110ecc23b1d0e89b792b437551d64a165c585efb0a1 "$TOOLS/linuxdeploy" b0f4cbc684a0103a9651f0955b635eaea0096b3a66c0f5a2c2aa337960375171 "$TOOLS/linuxdeploy-plugin-gtk.sh" ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0 "$TOOLS/appimagetool" 2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d "$TOOLS/runtime" | sha256sum -c -
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; mkdir -p "$W/extracted" "$W/source" "$W/AppDir/usr/bin" "$W/AppDir/usr/lib/pvz-native/engine" "$W/AppDir/usr/share/skin-pvz2"
dpkg-deb -x "$DEB" "$W/extracted"; tar xzf "$SRC" -C "$W/source" source/launcher/src
sed -i 's/#define PVZ_VERSION   "0.9.2"/#define PVZ_VERSION   "0.9.6"/' "$W/source/source/launcher/src/pvznative.h"
make -C "$W/source/source/launcher/src" -j2
P="$W/extracted/opt/pvz-native-game"; A="$W/AppDir"
cp "$P/lib/pvz-native/engine/pvz-portable" "$A/usr/lib/pvz-native/engine/"; cp "$P/bin/pvz-native-game" "$A/usr/bin/"; cp -a "$P/share/skin-pvz2/." "$A/usr/share/skin-pvz2/"
mkdir -p "$A/usr/share/doc"; cp -a "$W/extracted/usr/share/doc/pvz-native-game" "$A/usr/share/doc/pvz-native-game"
cp "$W/extracted/usr/share/icons/hicolor/256x256/apps/pvz-native-game.png" "$W/pvz-native-game.png"; cp "$W/extracted/usr/share/applications/pvz-native-game.desktop" "$W/pvz-native-game.desktop"; sed -i 's@^Exec=.*@Exec=pvz-native-game@g' "$W/pvz-native-game.desktop"
ARCH=x86_64 DEPLOY_GTK_VERSION=3 PATH="$TOOLS:$PATH" APPIMAGE_EXTRACT_AND_RUN=1 "$TOOLS/linuxdeploy" --appdir "$A" --executable "$W/source/source/launcher/src/pvz-native" --desktop-file "$W/pvz-native-game.desktop" --icon-file "$W/pvz-native-game.png" --plugin gtk
install -m755 "$W/source/source/launcher/src/pvz-native" "$A/usr/bin/pvz-native"; install -m755 "$(command -v cabextract)" "$A/usr/bin/cabextract"
MSPACK=$(ldconfig -p | awk '/libmspack\.so\.0 / && !found++ {print $NF}'); [ -n "$MSPACK" ]; cp -L "$MSPACK" "$A/usr/lib/libmspack.so.0"
patchelf --set-rpath '$ORIGIN/../lib' "$A/usr/bin/pvz-native"; patchelf --set-rpath '$ORIGIN/../lib' "$A/usr/bin/cabextract"; patchelf --set-rpath '$ORIGIN/../..' "$A/usr/lib/pvz-native/engine/pvz-portable"
cat > "$A/AppRun" <<'RUN'
#!/usr/bin/env bash
set -e
this_dir="$(readlink -f "$(dirname "$0")")"
source "$this_dir/apprun-hooks/linuxdeploy-plugin-gtk.sh"
export PATH="$this_dir/usr/bin:$PATH"
if [ -z "${SDL_VIDEODRIVER:-}" ] && [ -n "${DISPLAY:-}" ]; then export SDL_VIDEODRIVER=x11; fi
exec "$this_dir/usr/bin/pvz-native-game" "$@"
RUN
chmod 755 "$A/AppRun"; ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$TOOLS/appimagetool" --runtime-file "$TOOLS/runtime" "$A" "$OUT"; chmod 755 "$OUT"; sha256sum "$OUT"
