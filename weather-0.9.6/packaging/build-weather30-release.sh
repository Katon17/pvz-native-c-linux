#!/usr/bin/env bash
set -euo pipefail
[ $# -eq 2 ] || { echo 'Usage: bash build-weather30-release.sh RELEASE-0.9.5.deb OUTPUT.deb' >&2; exit 2; }
HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
IN="$(realpath -- "$1")"; OUT="$(realpath -m -- "$2")"; [ ! -e "$OUT" ] || { echo 'Output exists' >&2; exit 1; }
printf '%s  %s\n' 04ba1f2e23107343ca3d5f1cdd2223618ede7ff38bd74e1bb2c6e01e194faf7e "$IN" 9cd098c06acb7a224b1fd0e86b1cef4283e94ed6d74cdfc31f13563022734922 "$HERE/pvz-portable-weather30-ubuntu2404" | sha256sum -c -
[ "$(dpkg-deb -f "$IN" Package)" = pvz-native-095 ]; [ "$(dpkg-deb -f "$IN" Version)" = 0.9.5 ]
T="$(mktemp -d -t pvz-weather30.XXXXXXXX)"; trap 'rm -rf -- "$T"' EXIT
mkdir "$T/root"; R="$T/root"; dpkg-deb -R "$IN" "$R"
install -m 755 "$HERE/pvz-portable-weather30-ubuntu2404" "$R/opt/pvz-native-095/lib/pvz-native/engine/pvz-portable"
sed -i 's/^Version: 0\.9\.5$/Version: 0.9.5+cuaca30.1/' "$R/DEBIAN/control"
install -m 644 "$HERE/weather-30sec-day-weight.patch" "$R/usr/share/doc/pvz-native-095/weather-30sec-day-weight.patch"
install -m 644 "$HERE/README-weather30.md" "$R/usr/share/doc/pvz-native-095/README-weather30.md"
install -m 644 "$HERE/README-weather30.md" "$R/usr/share/doc/pvz-native-095/README-release.txt"
# Replace the old preview readme to avoid contradicting the new interval.
if [ -f "$R/usr/share/doc/pvz-native-095/README-dynamic.md" ]; then install -m 644 "$HERE/README-weather30.md" "$R/usr/share/doc/pvz-native-095/README-dynamic.md"; fi
mkdir -p "$(dirname "$OUT")"; dpkg-deb --root-owner-group -b "$R" "$T/out.deb"; install -m 644 "$T/out.deb" "$OUT"; sha256sum "$OUT"
