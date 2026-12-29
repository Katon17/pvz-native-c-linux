#!/usr/bin/env bash
# Convert the verified 0.9.5 weather update into release 0.9.6.
# The existing test profile path is intentionally kept unchanged.
set -euo pipefail
[ $# -eq 2 ] || { echo 'Usage: bash build-release-096.sh CUACA30.deb OUTPUT.deb' >&2; exit 2; }
IN="$(realpath -- "$1")"; OUT="$(realpath -m -- "$2")"
[ ! -e "$OUT" ] || { echo 'Output exists' >&2; exit 1; }
printf '%s  %s\n' e0c97813c76b46a739689a16e0483818daed7d87e9eb0a54c3ef91774d6037bb "$IN" | sha256sum -c -
[ "$(dpkg-deb -f "$IN" Package)" = pvz-native-095 ]; [ "$(dpkg-deb -f "$IN" Version)" = '0.9.5+cuaca30.1' ]
T="$(mktemp -d -t pvz-native-096.XXXXXXXX)"; trap 'rm -rf -- "$T"' EXIT
mkdir "$T/root"; R="$T/root"; dpkg-deb -R "$IN" "$R"
mv "$R/opt/pvz-native-095" "$R/opt/pvz-native-game"
mv "$R/opt/pvz-native-game/bin/pvz-native-095" "$R/opt/pvz-native-game/bin/pvz-native-game"
sed -i 's/PvZ Native 0\.9\.5/PvZ Native 0.9.6/g' "$R/opt/pvz-native-game/bin/pvz-native-game"
mv "$R/usr/share/applications/pvz-native-095.desktop" "$R/usr/share/applications/pvz-native-game.desktop"
sed -i -e 's/PvZ Native 0\.9\.5/PvZ Native 0.9.6/g' -e 's@/opt/pvz-native-095/bin/pvz-native-095@/opt/pvz-native-game/bin/pvz-native-game@g' -e 's/^Icon=pvz-native-095$/Icon=pvz-native-game/' "$R/usr/share/applications/pvz-native-game.desktop"
mv "$R/usr/share/icons/hicolor/256x256/apps/pvz-native-095.png" "$R/usr/share/icons/hicolor/256x256/apps/pvz-native-game.png"
mv "$R/usr/share/doc/pvz-native-095" "$R/usr/share/doc/pvz-native-game"
sed -i -e 's/PvZ Native 0\.9\.5/PvZ Native 0.9.6/g' -e 's/`pvz-native-095` versi `0\.9\.5+cuaca30\.1`/`pvz-native-game` versi `0.9.6`/g' "$R/usr/share/doc/pvz-native-game/README-weather30.md" "$R/usr/share/doc/pvz-native-game/README-release.txt"
sed -i -e 's/^Package: pvz-native-095$/Package: pvz-native-game/' \
 -e 's/^Version: 0\.9\.5+cuaca30\.1$/Version: 0.9.6/' \
 -e 's/^Conflicts: pvz-native-weather-preview$/Conflicts: pvz-native-095, pvz-native-weather-preview/' \
 -e 's/^Replaces: pvz-native-weather-preview$/Replaces: pvz-native-095, pvz-native-weather-preview/' \
 -e 's/^Description: PvZ Native 0\.9\.5/Description: PvZ Native 0.9.6/' "$R/DEBIAN/control"
sed -i 's@/opt/pvz-native-095@/opt/pvz-native-game@g' "$R/DEBIAN/postinst"
mkdir -p "$(dirname "$OUT")"; dpkg-deb --root-owner-group -b "$R" "$T/out.deb"; install -m 644 "$T/out.deb" "$OUT"; sha256sum "$OUT"
