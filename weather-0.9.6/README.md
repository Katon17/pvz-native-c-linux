# PvZ Native 0.9.6 — cuaca dinamis

Kode edisi cuaca dipelihara sebagai patch terhadap source Skin Animation lab8.
Repo tidak menyertakan aset game asli atau biner engine hasil build. Edisi ini
memiliki cuaca siang/malam acak setiap 3.000 tick (sekitar 30 detik pada laju
normal), dengan bobot siang lebih besar. Petir gelap gulita terpilih 5% per
pemilihan yang memenuhi syarat; fase yang sama tidak langsung berulang. Kabut
klasik memiliki peluang 10% saat memenuhi syarat setelah Plantern terbuka dan
tidak mulai langsung setelah siang cerah. Kabut mengubah visibilitas permainan.
Cuaca dinamis termasuk kilatan terang yang dapat memengaruhi fotosensitivitas.

## Susun ulang source engine

Dari root repository, gunakan Ubuntu 24.04 x86_64 atau lingkungan build yang
kompatibel. Arsip lab8 yang sudah ada di repo diverifikasi sebelum dipakai:

```sh
bash weather-0.9.6/reconstruct-engine.sh skin-animation/engine-lab8-source.tar.gz /tmp/pvz-096-src
cmake -S /tmp/pvz-096-src/source/engine -B /tmp/pvz-096-build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/pvz-096-build -j2
```

Build memerlukan toolchain C/C++, CMake, Ninja, SDL2, GTK3, libpng, libjpeg,
libopenmpt, zlib dan library pengembangan terkait. Hasil dapat berbeda biner
menurut versi toolchain; tidak ada janji build bit-for-bit. Patch diterapkan
berurutan oleh skrip dan setiap patch juga tersedia untuk audit di `patches/`.

Tes unit cuaca menggunakan header hasil rekonstruksi:

```sh
g++ -std=c++11 -O2 -I/tmp/pvz-096-src/source/engine/src/Lawn \
  weather-0.9.6/tests/test-weather-30-day-weight.cpp -o /tmp/test-cuaca
/tmp/test-cuaca
python3 weather-0.9.6/tests/test-zombie-layer-wiring.py /tmp/pvz-096-src/source/engine
```

## Paket dan profil

Skrip kemasan dalam `packaging/` mendokumentasikan pembuatan paket yang telah
disiapkan. Skrip memeriksa hash input dan bergantung pada DEB hasil build
sebelumnya; **clone repository saja tidak menyediakan semua input kemasan**.
Skrip AppImage/Flatpak menggunakan DEB 0.9.6 yang sudah dibuat, arsip lab8 dan
alat build tambahan; Flatpak juga memerlukan JPEG ABI 8 Ubuntu 24.04. Lihat
header masing-masing skrip. CI standar repository belum membangun edisi cuaca.

DEB, AppImage, dan Flatpak yang disiapkan menggunakan profil pengujian di
`~/.local/share/pvz-native-weather-preview/xdg-data/pvz-native` pada lokasi
XDG default. Nama folder lama sengaja dipertahankan agar progres sebelumnya
tidak hilang; profil dan instalasi asli tetap terpisah. Tutup game dan cadangkan
profil sebelum mengganti paket. Flatpak membutuhkan runtime Freedesktop 25.08 dan
meminta akses baca-tulis luas ke home untuk profil dan pemilihan aset. Pemasangan
DEB baru menggantikan paket edisi sebelumnya, bukan paket `pvz-native` asli.
Ketiga format membutuhkan aset game asli yang disediakan sendiri oleh pemain.

Pengguna telah mencoba edisi cuaca; tes sintetik memeriksa probabilitas, shader,
dan beberapa jalur launcher. Ini bukan pengujian lengkap seluruh level, audio,
GPU, atau distribusi. Kode, lisensi pihak ketiga dan catatan hak cipta berlaku
sesuai file proyek dan dependensi; gambar gameplay di README bukan aset GPL.
