<!--
  ┌───────────────────────────────────────────────────────────────────────┐
  │  pvz-native-linux-c — Copyright (C) 2026 Katon Bagaskoro              │
  │  Licensed under GNU GPL-3.0-or-later. See LICENSE.                    │
  │  Jangan hapus pemberitahuan ini. Jangan unggah ulang dengan nama lain.│
  └───────────────────────────────────────────────────────────────────────┘
-->

[![build](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/build.yml/badge.svg)](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/build.yml)
[![attribution](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/attribution.yml/badge.svg)](https://github.com/Katon17/pvz-native-linux-c/actions/workflows/attribution.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-x86__64%20Linux-informational)](docs/SPECIFICATIONS.id.md)
[![Launcher](https://img.shields.io/badge/launcher-C%2C%20tanpa%20interpreter-555.svg)](src/)
[![Engine](https://img.shields.io/badge/engine-PvZ--Portable%200.2.7-green.svg)](https://github.com/wszqkzqk/PvZ-Portable)
[![Assets](https://img.shields.io/badge/aset-tidak%20disertakan-critical.svg)](#legal)

# Plants vs. Zombies — Launcher Linux native (C murni)

🇬🇧 **English**: [README.md](README.md)

Launcher dan pengelola aset Linux untuk **build native Plants vs. Zombies: Game
of the Year tanpa emulator**, di atas engine open source
[PvZ-Portable](https://github.com/wszqkzqk/PvZ-Portable).

Arahkan ke game milikmu sendiri yang legal — ISO, folder, atau ZIP — dan launcher
membaca datanya langsung dari situ, menuliskan aset ke home directory, memasang
entri menu dengan ikon yang benar, lalu menjalankan game sebagai **program Linux
native biasa**. Tanpa Wine, tanpa Proton, tanpa emulator, tanpa mount, tanpa
root.

```
┌─────────────────────────────────────────────────────────────┐
│  ISO / folder / ZIP milikmu                                 │
│            │                                                │
│            ▼                                                │
│  launcher (C, ~95 KB, tanpa interpreter)                     │
│    ├── pembaca ISO9660 + Joliet   (src/iso.c)               │
│    ├── pembaca ZIP, deflate       (src/zip.c)               │
│    ├── pembaca/pengekstrak PACK   (src/pak.c)               │
│    └── emulator registry          (src/regemu.c)            │
│            │                                                │
│            ▼                                                │
│  ~/.local/share/pvz-native/assets                           │
│            │                                                │
│            ▼                                                │
│  engine PvZ-Portable (ber-patch)  ──►  SDL2 + OpenGL        │
└─────────────────────────────────────────────────────────────┘
```

---

## Edisi Skin Animation 0.9.3

Edisi terpisah **PvZ Native - Skin Animation** menambahkan dukungan skin
PVZ2PAK karya [JiangNanGame](https://github.com/jiangnangame/PVZ2PAK):

- Memuat animasi dan gambar skin, termasuk perbaikan Dancing Zombie dan Backup
  Dancer yang sudah dikonfirmasi pengguna di dalam game.
- Menyesuaikan tata letak Options dan menyembunyikan overlay layar loading yang
  bertabrakan khusus untuk animasi skin yang cocok.
- Paket DEB dan AppImage yang telah disiapkan menyertakan skin, sehingga tidak
  perlu import terpisah. Aset game asli tetap harus disediakan sendiri.
- Memakai profil terpisah agar aset dan save game asli tidak ditimpa. Skin
  yang sudah ada dan pilihan Skin ON/OFF sebelumnya tetap dipertahankan.

Edisi ini telah dicoba pengguna di Linux Mint dan melalui pengujian headless
terbatas; gameplay lengkap dan semua distro belum diverifikasi. Launcher biasa
di repository ini tetap versi **0.9.2**: CI dan workflow rilis standarnya
**belum** membangun edisi skin. Source engine dan perubahan launcher didokumentasikan
di [skin-animation/](skin-animation/). Commit ini tidak berarti paket edisi
skin sudah diterbitkan sebagai release yang dapat diunduh.

Karya dan lisensi PVZ2PAK milik pembuatnya, bukan GPL proyek ini; lihat
[lisensinya](https://github.com/jiangnangame/PVZ2PAK/blob/master/LICENSE-ENGLISH.md).
Pastikan izin distribusi dan ketentuan lisensi sebelum memublikasikan paket
berisi skin. Aset game asli tidak disertakan di repository ini.

## PvZ Native 0.9.6 — Cuaca Dinamis

Edisi 0.9.6 menambahkan pergantian kondisi siang dan malam: cerah, mendung,
hujan, badai, petir, dan kabut klasik PvZ. Cuaca dipilih sekitar setiap 30 detik
pada laju permainan normal. Kondisi siang dibuat lebih sering, sedangkan badai
gelap gulita tetap jarang. Tanaman dan zombie dapat tampil di depan papan kartu.
Kabut dapat memengaruhi visibilitas permainan.

| Atap saat cerah | Hujan dan kabut di atap |
|---|---|
| [![Atap saat cerah](docs/screenshots/weather-roof-sunny.jpg)](docs/screenshots/weather-roof-sunny.jpg) | [![Hujan dan kabut](docs/screenshots/weather-roof-rain-fog.jpg)](docs/screenshots/weather-roof-rain-fog.jpg) |

Tangkapan gameplay diberikan oleh pengguna. Karya PvZ dan mod tetap milik
pemegang hak masing-masing, bukan aset proyek berlisensi GPL. Aset game asli
tetap disediakan pemain. Paket DEB, AppImage, dan Flatpak sudah disiapkan secara
terpisah; commit source ini tidak otomatis menerbitkan aset release untuk diunduh.
Pengguna telah mencoba edisi ini, tetapi gameplay lengkap, audio, GPU, dan semua
distribusi belum terverifikasi. Kilatan petir dapat memengaruhi pemain
fotosensitif. Detail build dan profil: [weather-0.9.6](weather-0.9.6/README.md).
CI standar masih membangun launcher biasa, bukan edisi ini.

## Preview Sunlight & Moonlight 0.9.4

Edisi eksperimen terpisah menambahkan sinar hangat dan perkiraan bayangan animasi
pada siang hari, serta sinar bulan biru pada malam hari. Pengguna telah mencoba
permainan siang dan malam di Linux Mint; performa dan seluruh distro belum diuji.
Skin disertakan, aset game asli tetap disediakan pengguna, dan profilnya terpisah.
Efek dapat dimatikan dengan `PVZ_SUNLIGHT_PREVIEW=0`. Patch dan catatan build ada
di [skin-animation/sunlight](skin-animation/sunlight/).

| Sinar matahari | Sinar bulan |
|---|---|
| [![Sinar matahari](docs/screenshots/sunlight-day.jpg)](docs/screenshots/sunlight-day.jpg) | [![Sinar bulan](docs/screenshots/sunlight-night.jpg)](docs/screenshots/sunlight-night.jpg) |

Screenshot diberikan pengguna; karya seni PvZ dan mod tetap milik pemegang hak
masing-masing dan tidak berlisensi GPL.

### Tangkapan layar Skin Animation

| Menu utama | Almanac |
|---|---|
| [![Menu utama Skin Animation](docs/screenshots/skin-animation-menu.jpg)](docs/screenshots/skin-animation-menu.jpg) | [![Almanac Skin Animation](docs/screenshots/skin-animation-almanac.jpg)](docs/screenshots/skin-animation-almanac.jpg) |

Tangkapan layar dari pengguna ini untuk dokumentasi; karya seni PvZ dan mod
adalah milik pemegang hak masing-masing dan tidak berlisensi GPL.

---

## Tangkapan layar

Keduanya dari ThinkPad X270 yang sama, Linux Mint 22.3 XFCE, 1366×768, dengan
**Fill Screen (16:9)** aktif — tanpa bilah hitam, tanpa Wine.

| Menu utama | Options: tautan Tentang + Cheats |
|---|---|
| [![Menu utama](docs/screenshots/menu.jpg)](docs/screenshots/menu.jpg) | [![Options](docs/screenshots/about.jpg)](docs/screenshots/about.jpg) |

**Tentang** dan **Cheats** adalah tautan asli di dalam dialog Options milik
engine, digambar oleh `patches/widescreen.patch` — bukan jendela GTK terpisah.
Panel Tentang memuat kredit penulis dan tombol donasi Saweria & Ko-fi yang bisa
diklik.

> **Tangkapan layar ini memuat karya seni Plants vs. Zombies, © Electronic Arts
> Inc.** Ditampilkan sebagai bukti faktual perangkat lunak yang berjalan, untuk
> dokumentasi dan peninjauan saja. **Bukan** bagian dari paket, **tidak**
> berlisensi GPL, dan **bukan** tawaran untuk mendistribusikan aset game. Lihat
> [NOTICE](NOTICE). Untuk kontribusi, hanya tangkapan gameplay asli yang
> diterima — jangan pernah kirim karya seni, isi `main.pak`, atau berkas aset.

---

## Cheats

Di dalam game: **Options → Cheats**, tautan tepat di bawah *Tentang / About*.
Panel modal dengan dua toggle yang langsung berlaku, tanpa mengulang level:

| Toggle | Efek |
|---|---|
| **Sun tak terbatas** | Sun diisi ulang ke 9990 setiap frame (batas milik engine) |
| **Tanpa cooldown** | Paket benih yang sedang recharge langsung siap |

Cheat mati secara default. Saat satu diaktifkan, label tautannya berubah menjadi
**Cheats (ON)** selama sesi itu, jadi selalu terlihat bahwa bantuan sedang aktif.

Selagi panel terbuka, kontrol opsi di bawahnya **disembunyikan** — bukan sekadar
ditutupi — karena engine menggambar widget anak setelah badan dialog. Tutup
dengan klik di luar panel atau tekan **Esc**.

**Yang TIDAK disentuh cheat:**

- **Progres.** Sun bersifat per-level (`mSunMoney` ada di board) dan di-reset
  tiap level. Saldo koin, world terbuka, dan progres levelmu aman.
- **Achievement.** Engine tidak punya gerbang cheat untuk achievement. Catatan:
  dengan sun tak terbatas, *Sunny Days* (kumpulkan 8000 sun) praktis otomatis —
  itu memang efek toggle-nya, bukan bug.
- **Flag cheat bawaan engine.** Toggle sengaja **tidak** menyetel `mCheatKeys`:
  flag itu milik cheat pilih level bawaan dan punya efek samping tak
  berhubungan (tombol "Random" di pemilih benih, klik survival melewati stage).

Jejak satu-satunya adalah penanda `mHasUsedCheatKeys` yang ditulis engine ke
profilmu; efeknya cuma mengubah satu kata pada pesan log kalau ada reanim yang
gagal dimuat. Tidak ada yang lain.

---

## Pasang

**Syarat:** Linux x86_64, glibc ≥ 2.34. Dibangun dan diuji di Linux Mint 22.3
(basis Ubuntu 24.04) dan Debian 13. Angka lengkapnya di
[docs/SPECIFICATIONS.id.md](docs/SPECIFICATIONS.id.md).

1. Unduh `pvz-native_0.9.2_amd64.deb` dari
   [Releases](https://github.com/Katon17/pvz-native-linux-c/releases).
2. Pasang:

   ```bash
   sudo apt install ./pvz-native_0.9.2_amd64.deb
   ```

   `apt` menarik dependensinya. Tidak ada dependensi `libjpeg`: engine menautkan
   libjpeg secara statis, dan itulah yang memperbaiki kegagalan
   `error while loading shared libraries: libjpeg.so.62` pada build lama.
3. Jalankan **Plants vs. Zombies** dari menu aplikasi. Saat pertama dibuka,
   wizard setup muncul; arahkan ke ISO, folder, atau ZIP milikmu.
4. Mau menghapus? `sudo apt remove pvz-native`. Asetmu di
   `~/.local/share/pvz-native` tidak dihapus.

### Arch Linux / distro non-Debian — AppImage

Paket `.deb` hanya untuk Debian/Ubuntu/Mint. Di Arch/CachyOS (dan distro lain)
bisa memakai AppImage: launcher, engine, dan GTK3 dalam satu berkas. Engine di
dalamnya harus sudah ber-patch agar widescreen dan panel Cheats muncul.

```bash
chmod +x pvz-native-0.9.2-x86_64.AppImage
./pvz-native-0.9.2-x86_64.AppImage
```

Belum ada AppImage-nya? Buat sendiri — di Arch cukup
`sudo pacman -S --needed base-devel gtk3 zlib patchelf`, lalu
`./build-appimage.sh` (panduan: [docs/BUILDING.id.md](docs/BUILDING.id.md)
bagian 8).

Verifikasi unduhan sebelum memasang:

```bash
sha256sum -c pvz-native_0.9.2_amd64.deb.sha256
```

### Flatpak (semua distro)

Bundle Flatpak mandiri tersedia untuk distro yang punya Flatpak. Launcher,
engine ber-patch (PvZ-Portable 0.2.7 + patch widescreen), libopenmpt, dan
cabextract semuanya dibangun dari sumber yang dipin; aset game tetap tidak
disertakan.

```bash
flatpak install --user ./pvz-native-0.9.2-x86_64.flatpak
flatpak run io.github.katon17.pvz-native
```

Bundle membutuhkan `org.freedesktop.Platform//26.08` dari Flathub dan
mengarahkan Flatpak ke Flathub agar runtime bisa dipasang bila belum ada.
Saat pertama dibuka, wizard setup muncul. Sandbox diberi `--filesystem=home`
supaya wizard bisa membaca ISO, ZIP, installer, atau folder Steam milikmu.

Mau membuat bundle sendiri? Lihat
[docs/BUILDING.id.md](docs/BUILDING.id.md) bagian 9. Data pengguna Flatpak
tetap di dalam sandbox:
`~/.var/app/io.github.katon17.pvz-native/data/pvz-native/` untuk aset, save,
dan log, serta
`~/.var/app/io.github.katon17.pvz-native/config/pvz-native/` untuk pengaturan.

### Lokasi berkas

| Apa | Path |
|---|---|
| Aset hasil ekstraksi | `~/.local/share/pvz-native/assets` |
| Data simpan (emulasi registry) | `~/.local/share/pvz-native/saves/registry.regemu` |
| Log | `~/.local/share/pvz-native/logs` |
| Preferensi widescreen | `~/.config/pvz-native/widescreen` |
| State launcher | `~/.config/pvz-native/state.conf` |

---

## Kenapa perlu launcher

Engine upstream hanya bilang "taruh `main.pak` dan `properties/` di sebelah
binernya". Masuk akal buat developer; tidak masuk akal buat orang yang cuma mau
main. Proyek ini mengurus bagian yang rawan salah:

| Masalah yang akan kamu temui | Yang dilakukan launcher |
|---|---|
| "`main.pak` ditaruh di mana?" | Wizard first-run membaca sumbermu dan menulis asetnya |
| Mount ISO butuh `fuse`, `7z`, atau root | **Pembaca ISO9660 + Joliet bawaan** — tanpa alat luar, tanpa mount, tanpa root |
| CD ritel berupa *installer*, bukan berkas lepas | Membaca CAB **di dalam** installer, jadi `main.pak` keluar tanpa Wine |
| Build lama mati dengan `libjpeg.so.62` | Engine menautkan libjpeg **statis**; build menolak rilis kalau tidak |
| Pillarbox 4:3 di panel 1366×768 | **Fill Screen (16:9)** di dalam Options, plus panel Tentang & Cheats in-game |

---

## C murni, tanpa interpreter

Sejak 0.7.0 launcher adalah satu biner C ~95 KB. Tidak ada Python yang jalan di
mesin pengguna — tanpa `python3-gi`, tanpa import graph, tanpa module path yang
bisa salah. Python hanya muncul di `tests/`, untuk *menggerakkan* uji terhadap
biner hasil kompilasi.

| Sumbermu | Cara dibaca | Alat luar |
|---|---|---|
| **ISO** (`.iso`) | Pembaca ISO9660 + Joliet bawaan (`src/iso.c`) | **tidak ada** |
| **ZIP** | Pembaca ZIP bawaan, deflate lewat zlib (`src/zip.c`) | **tidak ada** |
| **Folder** (Steam / EA App / instalasi lama) | Akses filesystem biasa | **tidak ada** |
| **Installer** (`.exe`) → CAB | subprocess `cabextract` (`src/assets.c`) | **`cabextract`** |

Installer PvZ GOTY 1.2.0.1073 memakai kompresi **LZX**. Menulis dekoder LZX
sendiri tidak sepadan risikonya untuk jalur yang dipakai sekali, jadi kasus itu
tetap diserahkan ke `cabextract` — yang merupakan dependensi paket, jadi `apt`
memasangnya otomatis. Sumber ISO, ZIP, dan folder tidak pernah memanggilnya.

### Apa yang sebenarnya ditautkan paket ini

Daftar jujur, karena "sepenuhnya statis" itu bohong:

| Komponen | Dependensi runtime |
|---|---|
| Launcher (`usr/bin/pvz-native`) | GTK 3, zlib, glibc |
| Engine (`usr/lib/pvz-native/engine/pvz-portable`) | SDL2, libpng16, libopenmpt, zlib, glibc, libstdc++, libgcc_s — **libjpeg statis** |

`build-deb.sh` menegakkan daftar itu dengan daftar putih dan membatalkan build
kalau engine menumbuhkan dependensi di luarnya.

---

## Bangun dari sumber

```bash
git clone https://github.com/Katon17/pvz-native-linux-c.git
cd pvz-native-linux-c

# 1. launcher
sudo apt install build-essential pkg-config libgtk-3-dev zlib1g-dev
make -C src CFLAGS="-O2 -Werror"
./src/pvz-native --doctor

# 2. engine: PvZ-Portable 0.2.7 upstream + patches/widescreen.patch
#    (panduan lengkap, termasuk libjpeg statis, di docs/BUILDING.id.md)
sudo apt install cmake ninja-build libsdl2-dev libpng-dev libjpeg-dev \
                 libopenmpt-dev zlib1g-dev
git clone --depth 1 --branch 0.2.7 https://github.com/wszqkzqk/PvZ-Portable \
    /tmp/PvZ-Portable
cd /tmp/PvZ-Portable
patch -p1 < /path/ke/pvz-native-linux-c/patches/widescreen.patch
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DJPEG_LIBRARY=/usr/lib/x86_64-linux-gnu/libjpeg.a
cmake --build build -j2
strip -o /path/ke/pvz-native-linux-c/lib/pvz-native/engine/pvz-portable \
      build/pvz-portable

# 3. paket
cd /path/ke/pvz-native-linux-c
./build-deb.sh                     # -> release/pvz-native_<versi>_amd64.deb

# Alternatif untuk Arch/distro non-Debian: satu berkas AppImage
./build-appimage.sh                # -> release/pvz-native-<versi>-x86_64.AppImage

# Bundle Flatpak (semua distro; butuh flatpak + flatpak-builder)
./build-flatpak.sh                 # -> release/pvz-native-<versi>-x86_64.flatpak
```

`-DJPEG_LIBRARY=<path ke libjpeg.a>` adalah satu-satunya cara yang bekerja;
`CMAKE_EXE_LINKER_FLAGS="-Wl,-Bstatic -ljpeg"` **tidak**, karena posisi flag
yang dipasang CMake. Ini pernah menghasilkan satu rilis rusak — lihat
[CHANGELOG](CHANGELOG.md) 0.7.0 dan 0.8.0.

Test tidak butuh aset game — suite membuat `main.pak`, ISO, dan ZIP sintetis:

```bash
python3 tests/test_c_parsers.py     # pak, ISO9660, ZIP, registry round-trip
python3 tests/test_c_launcher.py    # setup, verify, launch engine, jalur gagal
```

---

## Dokumentasi

Setiap dokumen tersedia dalam **English** (default) dan **Indonesia** (`.id.md`).

| Dokumen | Isi |
|---|---|
| [docs/SPECIFICATIONS.id.md](docs/SPECIFICATIONS.id.md) · [🇬🇧](docs/SPECIFICATIONS.md) | Spesifikasi minimum & rekomendasi — CPU, RAM, GPU, disk, driver |
| [docs/BUILDING.id.md](docs/BUILDING.id.md) · [🇬🇧](docs/BUILDING.md) | Membangun engine dan paket dari nol |
| [docs/ARCHITECTURE.id.md](docs/ARCHITECTURE.id.md) · [🇬🇧](docs/ARCHITECTURE.md) | Alur data, patch engine, keputusan desain |
| [docs/PROTECTION.id.md](docs/PROTECTION.id.md) · [🇬🇧](docs/PROTECTION.md) | Lisensi, hak cipta, aturan memakai ulang karya ini |
| [AUTHORS/ai-assistance.id.md](AUTHORS/ai-assistance.id.md) · [🇬🇧](AUTHORS/ai-assistance.md) | **Pengakuan AI lengkap** — penulis manusia, model yang dipakai, artinya |
| [SECURITY.id.md](SECURITY.id.md) · [🇬🇧](SECURITY.md) | Melaporkan kerentanan |
| [CONTRIBUTING.id.md](CONTRIBUTING.id.md) · [🇬🇧](CONTRIBUTING.md) | Aturan kontribusi & gaya commit |
| [CHANGELOG.md](CHANGELOG.md) | Riwayat perubahan |
| [NOTICE](NOTICE) | Pernyataan legal lengkap |

---

## Legal

**Paket ini tidak memuat aset game.** Tidak ada satu byte pun karya seni, audio,
atau data PopCap/EA yang ikut di dalam `.deb`.

- Kamu harus menyediakan `main.pak` dan `properties/` dari salinan **milikmu
  sendiri** (Steam app 3590, EA App, atau CD asli).
- Wizard aset hanya menyalin berkas dari penyimpananmu ke home directory-mu.
  Tidak ada yang diunggah ke mana pun.
- Engine yang dibundel (`PvZ-Portable`) adalah reimplementasi open source
  independen karya Zhou Qiankang, berlisensi **LGPL-3.0-or-later**.
- "Plants vs. Zombies" adalah merek dagang Electronic Arts Inc. Ini proyek
  kompatibilitas tidak resmi dan non-komersial, tidak berafiliasi dengan dan
  tidak didukung oleh EA atau PopCap.

Pernyataan lengkap di [NOTICE](NOTICE).

---

## Kredit

**Penulis dan pemelihara: [Katon Bagaskoro (@Katon17)](https://github.com/Katon17)**
— launcher, wizard aset, patch engine, packaging, dokumentasi, dan setiap
keputusan soal apa yang dirilis.

Dukung proyek ini:

[![Saweria](https://img.shields.io/badge/Saweria-saweria.co%2FKabako-orange.svg)](https://saweria.co/Kabako)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-ko--fi.com%2Fkatonbagaskoro-blue.svg)](https://ko-fi.com/katonbagaskoro)

### Berdiri di atas karya orang lain

| Siapa | Apa |
|---|---|
| **Zhou Qiankang** ([@wszqkzqk](https://github.com/wszqkzqk)) | [PvZ-Portable](https://github.com/wszqkzqk/PvZ-Portable) — reimplementasinya yang sebenarnya. Proyek ini launcher dan patch di atasnya. |
| **Kontributor PvZ-Portable** | Reimplementasi SexyAppFramework, pembaca PACK/reanim, lapisan platform |
| **PopCap** | SexyAppFramework asli, dirilis dengan lisensi permisif |
| **Larry Ewing** | Tux, maskot Linux (CC-BY-SA 3.0) — dipakai di badge ikon aplikasi |
| **SDL, libpng, libopenmpt, libjpeg-turbo, zlib** | Pustaka yang ditautkan engine |
| **Model di [AUTHORS/ai-assistance.id.md](AUTHORS/ai-assistance.id.md)** | Membantu menulis kode, dokumentasi, dan debugging (Claude, Gemini, GPT, Muse, Qwen, Hy, Kimi, Inkling, Grok, MiMo, DeepSeek, GLM, MiniMax, Step, Mistral, Beam, Spark, Nemotron, Solar, Ergo) |

Ikon aplikasi memakai karya seni Plants vs. Zombies © Electronic Arts sebagai
dasar, dengan badge Tux karya Larry Ewing. Ini penanda proyek penggemar, bukan
klaim dukungan. Rincian di [NOTICE](NOTICE) §3c.

---

## Lisensi

| Komponen | Lisensi |
|---|---|
| Launcher, wizard, packaging, test, patch engine (`src/`, `patches/`, `tests/`, `build-deb.sh`) | **GPL-3.0-or-later** |
| Engine `PvZ-Portable` (biner pihak ketiga, ber-patch) | **LGPL-3.0-or-later** |
| Ikon aplikasi | Karya EA + Tux (CC-BY-SA 3.0) — lihat [NOTICE](NOTICE) §3c |
| Aset game | **© Electronic Arts** — tidak pernah didistribusikan di sini |

Copyright (C) 2026 **Katon Bagaskoro**. Teks lengkap: [LICENSE](LICENSE). Apa
yang boleh dan tidak: [docs/PROTECTION.id.md](docs/PROTECTION.id.md). Pernyataan
legal: [NOTICE](NOTICE).

**Ringkasnya:** pakai, ubah, rilis fork-mu — tapi siapa pun yang mendistribusikan
versi modifikasi **wajib membuka sumbernya** dengan lisensi sama dan **wajib
mempertahankan kredit** penulis asli. Jangan memakai nama atau ikon proyek ini
dengan cara yang membuat orang mengira fork-mu adalah rilis resmi.
