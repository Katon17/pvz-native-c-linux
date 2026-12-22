#!/bin/sh
# pvz-native-linux — pembungkus launcher di dalam sandbox Flatpak.
# Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
#
# Sama seperti AppRun AppImage: bila X11/XWayland tersedia, paksa SDL2 memakai
# driver X11 supaya kanvas 16:9 tidak tergambar sebagai 4:3 di jendela lebar.
if [ -n "${DISPLAY:-}" ]; then
    export SDL_VIDEODRIVER=x11
fi
exec /app/bin/pvz-native-bin "$@"
