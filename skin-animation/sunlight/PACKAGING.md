# Sunlight packaging notes

Sunlight is a separate experimental edition. Original game assets are not bundled.

The DEB preview uses a separate `pvz-native-sunlight-preview` profile. Its package version `0.4~allmaps2` corresponds to the file named 0.9.4 and includes the Credits layout fix. Engine source is lab8 plus `bundled-default9.patch`, `sunlight-preview.patch`, then `credits-layout-fix.patch`. The engine was built on Ubuntu 24.04. No 0.9.3 files or saves are modified by these patches.

Flatpak has ID `io.github.katon17.PvzNativeSunlight`, uses `org.freedesktop.Platform//26.08`, and its own sandbox profile. The recipe `flatpak/build-flatpak.sh` repackages the checksum-pinned Sunlight DEB and lab8 source, builds the launcher, libjpeg-turbo, libopenmpt and cabextract, and includes the skin license. It grants **read/write access to the entire home directory** for asset selection. Check and accept this permission before use.

The AppImage is built from the Ubuntu 24.04 engine and bundles GTK, libraries, launcher, skin, and the preview wrapper. It requires bash, flock, and the external asset setup tools `cabextract` and `zenity` on the host. Both package types need separately supplied game assets and must be tested on the target Linux setup. Synthetic package smoke tests are not full gameplay tests. Close all game instances and back up your saves before migrating or copying data.

Screenshots are user-provided gameplay captures, not GPL-licensed artwork. Skin attribution and terms are included with the skin; distribution permission does not imply rights to other third-party content.
