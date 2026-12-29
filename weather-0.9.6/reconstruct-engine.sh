#!/usr/bin/env bash
# Reconstruct the 0.9.6 engine source from the checked Skin Animation lab8 archive.
set -euo pipefail
[ $# -eq 2 ] || { echo 'Usage: bash reconstruct-engine.sh LAB8-SOURCE.tar.gz DESTINATION' >&2; exit 2; }
ARCHIVE=$(realpath "$1"); DEST=$(realpath -m "$2"); HERE=$(cd "$(dirname "$0")" && pwd)
[ ! -e "$DEST" ] || { echo 'Destination exists; refusing to overwrite' >&2; exit 1; }
printf '%s  %s\n' d9474b0345ff51400db9fb53888b964a25d0f552113428b7e6dc6a629e431431 "$ARCHIVE" | sha256sum -c -
mkdir -p "$DEST"; tar xzf "$ARCHIVE" -C "$DEST" source/engine
cd "$DEST/source/engine"
for p in sunlight-preview.patch bundled-default9.patch credits-layout-fix.patch weather-rain.patch weather-switch.patch weather-overcast.patch weather-storm.patch dynamic-weather.patch weather-minute.patch weather-random-fog.patch weather-fog-light.patch weather-approved-sunlight.patch weather-top-plant-layer.patch weather-classic-fog.patch weather-plant-color-fog-chance.patch weather-fog-10-gentle.patch weather-menu-layout.patch weather-level-alignment.patch weather-blackout-storm.patch weather-long-lightning.patch weather-zombies-blackout-chance.patch weather-30sec-day-weight.patch; do
    echo "Applying $p"; patch --batch --forward -p1 < "$HERE/patches/$p"
done
printf '\nEngine source reconstructed at %s/source/engine\n' "$DEST"
