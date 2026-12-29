#!/usr/bin/env bash
# Repackage the verified dynamic14 engine as a separate named release.
# Never changes profile data; existing preview data is reused at runtime.
set -euo pipefail
[ $# -eq 2 ] || { echo 'Usage: bash build-release-095.sh DYNAMIC14.deb OUTPUT.deb' >&2; exit 2; }
IN="$(realpath -- "$1")"; OUT="$(realpath -m -- "$2")"
[ ! -e "$OUT" ] || { echo 'Output exists; refusing to overwrite' >&2; exit 1; }
printf '%s  %s\n' 12dca4ac7a83895fd7f77493c7c3876ea4d850e1a5f41b0189a018c8b51be6ea "$IN" | sha256sum -c -
T="$(mktemp -d -t pvz-release-095.XXXXXXXX)"; trap 'rm -rf -- "$T"' EXIT
mkdir "$T/root"; R="$T/root"; dpkg-deb -R "$IN" "$R"
[ "$(dpkg-deb -f "$IN" Package)" = pvz-native-weather-preview ]
[ "$(dpkg-deb -f "$IN" Version)" = '0.2~dynamic14' ]
mv "$R/opt/pvz-native-weather-preview" "$R/opt/pvz-native-095"
mv "$R/opt/pvz-native-095/bin/pvz-skin-animation-preview" "$R/opt/pvz-native-095/bin/pvz-native-095"
# Preserve the old profile path and lock: it contains the user's current saves.
# Only user-facing error text changes; no file is migrated or overwritten.
sed -i -e 's/PvZ Native - Weather Preview/PvZ Native 0.9.5/g' \
 -e 's/Preview atau impor skin sedang berjalan/Game atau impor skin sedang berjalan/g' \
 -e 's/profil preview/profil game/g' -e 's/Folder skin preview/Folder skin game/g' \
 -e 's/pengaturan preview/pengaturan game/g' -e 's/Engine eksperimen/Engine game/g' \
 "$R/opt/pvz-native-095/bin/pvz-native-095"
rm "$R/usr/share/applications/pvz-native-weather-preview.desktop"
cat > "$R/usr/share/applications/pvz-native-095.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=PvZ Native 0.9.5
Comment=Plants vs. Zombies Native dengan sistem cuaca dinamis
Exec=/opt/pvz-native-095/bin/pvz-native-095
Icon=pvz-native-095
Terminal=false
Categories=Game;
DESKTOP
mv "$R/usr/share/icons/hicolor/256x256/apps/pvz-native-weather-preview.png" "$R/usr/share/icons/hicolor/256x256/apps/pvz-native-095.png"
mv "$R/usr/share/doc/pvz-native-weather-preview" "$R/usr/share/doc/pvz-native-095"
cat > "$R/usr/share/doc/pvz-native-095/README-release.txt" <<'README'
PvZ Native 0.9.5
Paket ini menggunakan engine dan fitur dari dynamic14. Agar progres pengujian tetap ada, profil yang telah digunakan tetap di ~/.local/share/pvz-native-weather-preview/xdg-data/pvz-native (atau jalur XDG_DATA_HOME yang sesuai). Nama direktori tidak diubah. Profil game asli dan instalasi paket pvz-native sebelumnya tidak diubah oleh paket ini. Salinan profil preview pertama kali diambil dari profil yang tersedia dan setelah itu berkembang sendiri.
Tutup game sebelum instalasi dan simpan cadangan profil. Paket lama pvz-native-weather-preview harus dihapus sebelum pemasangan jika installer tidak menawarkan penggantian; penghapusan paket tidak menghapus data profil di home. Jalankan PvZ Native 0.9.5, bukan shortcut lama. Aset game asli tetap dibutuhkan. Build belum diuji penuh di seluruh level dan perangkat; petir dapat memengaruhi pemain fotosensitif.
README
cat > "$R/DEBIAN/control" <<'CONTROL'
Package: pvz-native-095
Version: 0.9.5
Section: games
Priority: optional
Architecture: amd64
Maintainer: Katon Bagaskoro <cimong2356@gmail.com>
Depends: libc6 (>= 2.38), libstdc++6 (>= 13.1), libgcc-s1, libgtk-3-0t64 | libgtk-3-0, libsdl2-2.0-0, libpng16-16t64 | libpng16-16, libjpeg8, libopenmpt0t64 | libopenmpt0, zlib1g, cabextract, zenity, util-linux
Recommends: libgl1-mesa-dri
Conflicts: pvz-native-weather-preview
Replaces: pvz-native-weather-preview
Homepage: https://github.com/Katon17/pvz-native-c-linux
Description: PvZ Native 0.9.5 with dynamic weather
 Includes converted PVZ2PAK skin; requires separate original game assets.
 Keeps existing testing progress in its existing profile directory.
CONTROL
sed -i 's@/opt/pvz-native-weather-preview@/opt/pvz-native-095@g' "$R/DEBIAN/postinst"
mkdir -p "$(dirname "$OUT")"
dpkg-deb --root-owner-group -b "$R" "$T/out.deb"
install -m 644 "$T/out.deb" "$OUT"
sha256sum "$OUT"
