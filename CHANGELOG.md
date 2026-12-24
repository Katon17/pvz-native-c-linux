# Changelog

Format mengikuti [Keep a Changelog](https://keepachangelog.com/id/1.1.0/),
versi mengikuti [Semantic Versioning](https://semver.org/lang/id/).

## [Belum dirilis]

### Ditambahkan — AppImage & Arch Linux
- `build-appimage.sh`: membungkus launcher + engine ber-patch + GTK3 jadi satu
  berkas `pvz-native-<versi>-x86_64.AppImage`. Engine tanpa
  `patches/widescreen.patch` ditolak agar widescreen dan panel Cheats tidak
  hilang diam-diam.
- AppRun AppImage memakai `SDL_VIDEODRIVER=x11` bila `DISPLAY` tersedia
  (XWayland), supaya SDL2 tidak menggambar kanvas 4:3 di jendela 16:9.
  Launcher dan paket `.deb` tidak diubah.
- `docs/BUILDING.{id,}.md` bagian 8: dependensi Arch/CachyOS (`base-devel gtk3
  zlib patchelf`), cara membuat dan menjalankan AppImage.
- Alat build AppImage dipin (`linuxdeploy` `continuous-07333c6`, plugin GTK
  commit `3b67a1d1c1b0`, `appimagetool` `1.9.1`, type2-runtime `20251108`) dan
  checksum SHA256-nya diverifikasi sebelum dipakai. Pemeriksaan `strings`
  untuk penanda engine ber-patch kini wajib; build berhenti bila `strings`
  tidak tersedia atau penanda tidak lengkap.

### Ditambahkan — Flatpak
- Manifest `packaging/flatpak/io.github.katon17.pvz-native.yml` membangun
  launcher, engine PvZ-Portable 0.2.7 + `patches/widescreen.patch`,
  libopenmpt 0.8.11, dan cabextract 1.12 dari sumber yang dipin SHA-256.
  Runtime `org.freedesktop.Platform//26.08`; aset game tidak pernah dikemas.
- `build-flatpak.sh`: build + ekspor bundle
  `pvz-native-<versi>-x86_64.flatpak` beserta `.sha256`, dengan pemeriksaan
  wajib penanda strings engine ber-patch dan penolakan aset game. Opsi
  `--install`, `--jobs`, `--version`, `--out`, `--check-engine`. CI ikut
  membangun bundle Flatpak, menguji penolakan engine tanpa patch, dan
  memverifikasi SHA-256 sumber PvZ-Portable yang diunduh di semua job build.
- Launcher Flatpak dikompilasi dengan `PVZ_ENGINE_DEFAULT` menunjuk ke
  `/app/lib/pvz-native/engine/pvz-portable`; `src/pvznative.h` kini membungkus
  macro itu dengan `#ifndef` tanpa mengubah default `.deb`/AppImage. Pembungkus
  `/app/bin/pvz-native` memaksa `SDL_VIDEODRIVER=x11` saat `DISPLAY` tersedia,
  sama seperti AppRun AppImage.
- Entri desktop dan metainfo AppStream untuk ID
  `io.github.katon17.pvz-native`, dengan akses `--filesystem=home` agar wizard
  bisa membaca ISO/ZIP/installer/folder Steam.
- `docs/BUILDING.{id,}.md` bagian 9 dan README bagian Flatpak.

### Diperbaiki — tampilan 16:9
- `patches/widescreen.patch`: mode 16:9 kini merentangkan kanvas 800×600 ke
  seluruh jendela, sehingga latar menu tidak lagi menyisakan pita hitam di
  kanan dan tombol Zombatar tidak nyasar. Mode 4:3 tetap letterbox di tengah.

## Skin Animation 0.9.3 — edisi terpisah

- Mendukung gambar dan animasi PVZ2PAK, termasuk penyesuaian Dancing Zombie dan
  Backup Dancer yang dikonfirmasi pengguna.
- Memperbaiki tata letak menu Options dan overlay loading skin tertentu.
- Menyediakan kandidat DEB dan AppImage dengan skin bawaan dan profil terpisah;
  game asli dan asetnya tetap diperlukan. Pengaturan skin dan save yang sudah
  ada di profil terpisah dipertahankan.
- Nama menu aplikasi: **PvZ Native - Skin Animation**. Tambah tangkapan layar
  menu utama dan Almanac dari pengguna.
- Source kandidat tersedia di `skin-animation/`; workflow rilis standar masih
  untuk launcher 0.9.2 dan belum membangun atau menerbitkan edisi ini.
- PVZ2PAK memiliki lisensi tersendiri. Pastikan hak distribusi sebelum
  menerbitkan paket berisi skin. Pengujian penuh semua gameplay belum dilakukan.

## [0.9.2] — 2026-11-14

### Diperbaiki — test gagal di CI karena path absolut
```
FileNotFoundError: [Errno 2] No such file or directory:
    '/home/user/pvz-native-linux/src/pvz-native'
```

Kedua skrip test memakai path absolut mesin pengembang untuk menunjuk biner
launcher. Di mesin itu path-nya ada, jadi test selalu lulus; di runner GitHub
tidak ada, jadi langsung gagal sebelum menguji apa pun.

Sekarang `BIN` dihitung dari lokasi berkas test itu sendiri:
`<repo>/src/pvz-native`, dan bisa ditimpa lewat `PVZ_BIN`. Diuji dari root repo
maupun dari `/tmp` — keduanya lulus.

### Ditambahkan — pencegahan
- Langkah CI baru: kedua skrip test dijalankan **juga dari `/tmp`**, sehingga
  path yang salah ketahuan langsung.
- Pemeriksaan hygiene diperluas: menolak path absolut `/home/<nama>/` yang ikut
  ter-commit (kecuali di CHANGELOG/docs yang memang mencatat bug ini).

### Catatan
Launcher dan engine tidak berubah. Rilis ini hanya menyentuh test dan workflow.

## [0.9.1] — 2026-11-14

### Diperbaiki — CI merah setelah repo terbit
Tiga bug, semuanya di otomasi, bukan di launcher.

1. **`attribution` gagal: `syntax error near unexpected token 'if'`.**
   Langkah "Cek header hak cipta" menulis `for f in build-deb.sh;` tanpa `do`.
   Daftarnya juga diperluas ke `scripts/release.sh` dan `push-to-github.sh`
   supaya skrip baru tidak lolos tanpa header.

2. **`build` gagal: pemeriksaan "no Python" menangkap `#include "pvznative.h"`.**
   Polanya `pvznative\.` — maksudnya menangkap `pvznative.py`, tapi ikut cocok
   dengan header C-nya sendiri. Diganti pola spesifik (`python3`, `python -m`,
   `.py`), dan diuji dua arah: menangkap pelanggaran sungguhan, lolos saat bersih.

3. **`build` gagal: paket dibangun dari engine upstream yang TIDAK ber-patch.**
   `build-deb.sh --fetch-engine` mengunduh biner rilis upstream apa adanya.
   Biner itu tidak memuat panel Tentang maupun Cheats — persis kegagalan yang
   dilaporkan pengguna di 0.8.0. Checksum yang dipin juga milik build sendiri,
   jadi langkahnya gagal; tapi kalau checksum dilonggarkan, CI akan menerbitkan
   build tanpa fitur. Sekarang CI membangun engine sendiri dari upstream 0.2.7
   + `patches/widescreen.patch` dengan `-DJPEG_LIBRARY=.../libjpeg.a`, lalu
   memverifikasi bahwa string `Tentang / About`, `Cheats`, `Sun tak terbatas`,
   dan `Fill Screen (16:9)` benar-benar ada di binernya.

### Catatan
Build engine di CI terbukti reproducible: hasilnya identik byte-per-byte dengan
engine 0.9.0 (`edbef35b…`). Launcher dan engine tidak berubah pada rilis ini;
hanya workflow dan dokumentasi.

Belum diuji pada runner GitHub yang sebenarnya — seluruh langkah dijalankan
lokal dengan `bash -c` memakai skrip yang sama dari berkas workflow.

## [0.9.0] — 2026-11-14

### Repo baru, khusus launcher C
Proyek dipindahkan ke repo tersendiri: **`pvz-native-linux-c`**. Alasannya
sederhana — repo lama masih membawa sisa era Python (`tools/pvznative/`, 14
modul) dan wrapper shell `scripts/pvz-native`, padahal sejak 0.7.0 launcher
sepenuhnya C. Repo baru dimulai bersih, hanya berisi yang benar-benar dipakai.

Yang dibuang dari repo:
- `tools/pvznative/` — launcher Python lama, sudah tidak dipakai sejak 0.7.0.
- `scripts/pvz-native` — wrapper shell yang masih memanggil modul Python.
- `PUSH-GITHUB.md` — catatan pribadi, bukan bagian dari proyek.

Yang ditambahkan:
- `README.md` dan `README.id.md` ditulis ulang: akar repo kini dua bahasa
  sejajar (EN default, ID di `README.id.md`), dengan kredit, tabel dependensi
  jujur, dan bagian AI disclosure.
- `AUTHORS/ai-assistance.md` + `.id.md` — pengakuan terbuka bahwa proyek dibangun
  dengan bantuan model AI, daftar modelnya, dan penjelasan bahwa hak cipta serta
  lisensi tidak berubah karenanya.
- `NOTICE` §3d — pernyataan legal soal bantuan AI.
- `scripts/release.sh` — satu perintah untuk paket + checksum + tarball sumber +
  verifikasi isi paket sebelum dirilis.
- CI: langkah baru yang menggagalkan build kalau `src/` menyebut Python, atau
  kalau ada aset game ter-commit.

### Diperbaiki — dokumentasi yang tidak akurat
- README menyebut engine memakai **SDL3**; yang sebenarnya ditautkan adalah
  **SDL2** (`libSDL2-2.0.so.0`).
- README menyebut engine "tidak butuh apa pun selain `libc`"; kenyataannya
  butuh SDL2, libpng16, libopenmpt, zlib, libstdc++, libgcc_s — dengan libjpeg
  statis. Sekarang ada tabel dependensi per komponen, karena klaim "sepenuhnya
  statis" itu tidak benar.
- README menyebut tautan Cheats "sebaris dengan About"; sejak 0.8.2 letaknya
  **di bawah** About.

### Catatan
Nomor versi naik ke 0.9.0 karena struktur repo berubah (berkas dihapus), bukan
karena ada perubahan pada launcher. Kode launcher dan engine identik dengan
0.8.3.

## [0.8.3] — 2026-11-14

### Diperbaiki — panel Cheats tidak muncul, kontrol Options hilang
Laporan: *"pas ku pencet cheat jadi gini menunya ga ada tombol menu di pengaturan
hilang"*.

Ini regresi yang kuperkenalkan sendiri di 0.8.1. Panel Cheats kupindahkan ke
`NewOptionsDialog::DrawOverlay()` dengan asumsi metode itu dijalankan setelah
widget anak. **Ternyata `DrawOverlay()` hanya dipanggil untuk widget yang
didaftarkan lewat `DeferOverlay()`**, dan di seluruh basis kode PvZ-Portable
tidak ada satu pun pemanggil `DeferOverlay()`. Jadi:

- `DrawOverlay()` tidak pernah dijalankan → panel tidak tergambar sama sekali;
- sementara itu kontrol Options sudah disembunyikan oleh `SetCheatPanelOpen()`
  → layar jadi kosong tanpa slider, checkbox, maupun tombol menu.

Perbaikan:
- Panel Cheats kembali digambar di `Draw()`, satu-satunya tempat yang benar-
  benar dijalankan.
- Penyembunyian kontrol tetap dipertahankan — itu memang yang mencegah slider
  volume menembus panel (bug 0.8.0).
- Penyembunyian sekarang lewat satu helper `SetOptionControlsHidden()` yang
  juga menyimpan dan memulihkan status tombol **View Almanac / Restart / Main
  Menu**. Tombol-tombol itu berada di area yang tertutup panel dan digambar
  setelah panel, jadi sebelumnya akan tampak menembus.
- Status visibilitas disimpan sekali saat panel pertama dibuka dan dipulihkan
  saat ditutup, sehingga tombol yang memang disembunyikan dialog (mis. Restart
  ketika Options dibuka dari pemilih level) tidak ikut dihidupkan.

### Catatan
Belum diuji dengan aset game asli; putaran ini memperbaiki bug yang berasal dari
asumsi salah tentang framework, bukan dari tata letak.

## [0.8.2] — 2026-11-14

### Diperbaiki — posisi tautan Cheats
Laporan: *"menu cheat nya posisinya taruh aja di bawah about / tentang"*.

Tautan **Cheats** dan **Tentang / About** sama-sama memakai `y = 300`: Tentang
rata kanan, Cheats rata kiri. Hasilnya keduanya tampak berdesakan di satu baris
dan tidak terbaca sebagai dua menu terpisah.

Sekarang **Cheats ada tepat 25 px di bawah Tentang**, rata kanan pada kolom
label yang sama (`aCheckboxLabelsX`), sehingga keduanya membentuk satu daftar
vertikal. Area klik ikut digeser. Penanda status ikut disesuaikan menjadi
`Cheats (ON)` supaya tetap terbaca saat salah satu cheat aktif — memakai
karakter ASCII agar tidak bergantung pada glyph font game.

Panel Cheats sendiri tetap berupa dialog overlay dan masih menutupi blok opsi
saat dibuka (perbaikan 0.8.1).

### Catatan
Belum diuji dengan aset game asli.

## [0.8.1] — 2026-11-14

### Diperbaiki — panel Cheats tertembus slider volume
Laporan: *"ketembus sama volume menu cheat nya"*, disertai tangkapan layar.

Panel Cheats digambar di dalam `NewOptionsDialog::Draw()`. Di SexyAppFramework,
`Draw()` milik dialog berjalan **sebelum** widget anaknya — jadi `Slider` volume
Music/Sound FX dan checkbox digambar belakangan dan menimpa panel. Hasilnya
slider volume tampak menembus panel.

Panel sekarang digambar di `DrawOverlay()`, yang menurut `WidgetManager` selalu
dijalankan setelah seluruh widget anak. Selain itu, saat panel terbuka kontrol
di bawahnya benar-benar disembunyikan (`SetVisible(false)`), jadi klik tidak
bisa tembus ke slider.

### Diperbaiki — tata letak panel
- Panel dilebarkan dari 363x132 menjadi **392x196** dan digeser ke (16, 78),
  sehingga menutupi SELURUH blok opsi dengan jarak 16 px dari tepi kiri.
  Sebelumnya panel berhenti di tengah dan sisa slider mengintip di kanan.
- Tinggi baris toggle 26 → 30 px, kotak centang 14 → 16 px supaya tidak
  terlihat mungil.
- Ada baris petunjuk **"Klik di luar panel atau tekan Esc untuk menutup"** di
  dasar panel.
- **Esc** kini menutup panel Cheats lebih dulu; sebelumnya Esc hanya menangani
  panel Tentang dan langsung menutup dialog.
- Klik di dalam badan panel (bukan pada baris toggle) tidak lagi menutup panel.

### Catatan
Belum diuji dengan aset game asli. Yang bisa dipastikan: engine terkompilasi,
`libjpeg` tetap statis (0 entri di `NEEDED`), dan string petunjuk baru ada di
biner.

## [0.8.0] — 2026-11-14

### Diperbaiki — panel Tentang & Cheats kembali ADA di dalam game
Laporan: *"mana about / tentang"* — menu Options hanya menampilkan Music,
Sound FX, 3D Acceleration, dan Full Screen. Itu Options bawaan PvZ.

Penyebabnya keputusan 0.7.1: engine hasil patch dibuang dan diganti artefak
statis upstream, karena build sendiri ketika itu gagal start dengan
`libjpeg.so.62: cannot open shared object file`. Yang hilang bersamanya bukan
cuma perbaikan libjpeg — panel **Tentang** dan **Cheats** ikut lenyap, sebab
keduanya hidup di dalam patch.

Perbaikannya bukan memilih salah satu. Engine sekarang **hasil build sendiri
dengan libjpeg ditautkan statis**:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
          -DJPEG_LIBRARY=/usr/lib/x86_64-linux-gnu/libjpeg.a

Hasilnya engine 4,9 MB yang:
- memuat `Tentang / About`, `Cheats`, `Sun tak terbatas`, `Tanpa cooldown`,
  dan `Fill Screen (16:9)` (diverifikasi dengan `strings`), dan
- **tidak lagi menautkan `libjpeg.so.62`** — `objdump -p` menunjukkan daftar
  `NEEDED` tanpa libjpeg sama sekali.

Sisa dependensinya (`libSDL2`, `libpng16`, `libopenmpt`, `libz`, `libstdc++`)
adalah pustaka yang selalu ada dan resolve normal di Linux Mint 22.3 —
terbukti dari laporan 0.7.1, di mana hanya libjpeg yang dikeluhkan loader.

### Diubah — penjaga build kini memeriksa daftar yang tepat
`build-deb.sh` tidak lagi menuntut engine "hanya libc+libm". Ia punya daftar
pustaka yang diizinkan (libc, libm, loader, libstdc++, libgcc_s, libz, SDL2,
libpng16, libopenmpt) dan **menghentikan build** kalau ada yang di luar daftar
— termasuk libjpeg, yang justru harus statis.

### Catatan
Panel Cheats muncul lagi di versi ini, tapi belum kuuji dengan aset asli.
Yang bisa kupastikan: kodenya terkompilasi, string-nya ada di biner, dan
`ToggleCheat()` tidak menyetel `mCheatKeys` (efek samping yang dulu ditemukan).

## [0.7.2] — 2026-11-14

### Ditambahkan — ikon aplikasi baru dengan logo Tux
Ikon lama (peashooter hasil gambar sendiri) diganti gambar zombi dengan badge
**Tux** di sudut kanan bawah, sebagai penanda port native Linux.

- `icons/make_icons.py` sekarang menyusun ikon dari `icons/source-zombie.png`
  dan `icons/source-tux.png` (Tux oleh Larry Ewing, CC-BY-SA 3.0), lengkap
  dengan cincin, bayangan, dan pemotongan sudut membulat.
- PNG 48/64/128/256/512 ikut dipasang ke `hicolor`. Desktop entry memakai
  `Icon=pvz-native`; nama lama `io.github.katon17.pvz-native` tetap ada sebagai
  symlink supaya pemasangan lama tidak kehilangan ikon.
- `NOTICE` §3c baru: ikon memuat karya EA dan Tux, dan bukan bagian dari aset
  game yang didistribusikan untuk dimainkan.

### Ditambahkan — kredit pembuat & tautan donasi yang lebih jelas
- Panel **Tentang** di jendela Pengaturan kini punya bagian **"Dukung proyek
  ini"** dengan Saweria (QRIS/GoPay/OVO) dan Ko-fi (kartu/PayPal), plus tautan
  situs dan repo. Semua bisa diklik langsung.
- Kredit "Dibuat dan dirawat oleh Katon Bagaskoro (Katon17)" ditulis eksplisit
  di panel, di dialog Tentang GTK, di badge kredit README (EN+ID), dan di
  metadata paket (`Developer=` pada desktop entry, `copyright` untuk ikon).
- `gtk_about_dialog_add_credit_section()` dipakai supaya tautan donasi juga
  terbaca oleh Software Center.

## [0.7.1] — 2026-11-14

### Diperbaiki — game tidak mau terbuka: `libjpeg.so.62: cannot open shared object file`
Laporan: *"gamenya gabisa di buka"*, dengan terminal menampilkan
`/usr/bin/../lib/pvz-native/engine/pvz-portable: error while loading shared
libraries: libjpeg.so.62`.

Penyebabnya bukan launcher, bukan juga Linux Mint. Engine yang dikirim di
0.7.0 adalah **build dinamis** (4,3 MB) hasil kompilasi sendiri: ia menautkan
`libjpeg.so.62`, `libpng16.so.16`, `libsdl2-2.0.so.0`, dan `libopenmpt.so.0`
dari sistem. Di mesin tanpa pustaka itu, engine mati sebelum jendela sempat
dibuat.

Engine sekarang kembali ke **artefak statis resmi upstream**
(`pvz-portable-linux-static-x86_64`, 12,1 MB,
sha256 `add5bc1b…`), yang hanya butuh `libc` dan `libm`. Itu engine yang sama
dengan 0.5.2 — yang memang terbukti jalan.

- `Depends` kembali ringkas: `libc6, libgtk-3-0, zlib1g, cabextract`.
  Tidak ada lagi `libsdl2-2.0-0`, `libpng16-16`, `libjpeg62-turbo`.
- Ukuran `.deb` kembali 3,7 MB (dari 1,4 MB) karena engine statis lebih besar.
  Ini harga yang benar: 2,3 MB tambahan ditukar dengan game yang pasti start.

### Ditambahkan — penjaga di `build-deb.sh` menolak engine dinamis
Akar masalah 0.7.0 adalah tidak ada yang memeriksa hasil build sebelum dirilis.
`build-deb.sh` sekarang menjalankan `objdump -p` pada engine dan **menghentikan
build** kalau ada `NEEDED` di luar `libc.so.6`, `libm.so.6`, dan loader.
Pesan yang keluar langsung menyebut penyebab dan solusinya.

### Catatan
Panel Cheats belum ada di 0.7.x. Versi ini fokus pada satu hal: game harus
bisa dibuka.

## [0.7.0] — 2026-11-14

### Diubah — launcher ditulis ulang dalam C, Python dibuang dari paket
Permintaan: *"aku mau buat ulang pake bahasa c jangan python banyak yang gasuka
bahasa ga ringan jelek"*.

Launcher lama terdiri dari skrip POSIX sh 373 baris + paket Python 4.058 baris
(14 modul). Semuanya diganti oleh satu biner C11 ~93 KB di `/usr/bin/pvz-native`.

| Sebelum | Sesudah |
|---|---|
| `scripts/pvz-native` (sh) + `tools/pvznative/` (14 modul Python) | `src/` (12 berkas C, satu biner) |
| `python3`, `python3-gi`, `gir1.2-gtk-3.0` sebagai dependensi | **tidak ada dependensi Python sama sekali** |
| Pembaca ISO/ZIP/menu di Python | `src/iso.c`, `src/zip.c`, `src/pak.c` |
| Registry.regemu dibaca/ditulis lewat `struct` Python | `src/regemu.c` |
| Dialog GTK lewat PyGObject | GTK3 dipanggil langsung dari C (`src/gui.c`, `src/settings.c`) |
| 68 test Python | 2 penggerak test Python yang menguji **biner C** |

- `tools/pvznative/` dan `scripts/pvz-native` dihapus dari repo dan dari paket.
- `Depends` sekarang: `libc6, libgtk-3-0, zlib1g, cabextract` + pustaka audio/engine.
- Ekstraksi CAB tetap memakai `cabextract`: dekoder LZX ditulis tangan tidak
  sepadan risikonya untuk fitur yang dipakai sekali saat pemasangan.
- Setiap fungsi GUI punya cadangan: GTK → zenity → prompt stdin/stdout, jadi
  launcher tetap bisa dipakai lewat SSH atau saat tidak ada layar.
- Ukuran `.deb` turun dari 3,7 MB (engine statis 0.5.2) menjadi 1,4 MB.

### Ditambahkan — panel Tentang dengan tautan yang bisa diklik
Jendela Pengaturan sekarang memuat panel Tentang lengkap dengan tiga tautan
(Saweria, Ko-fi, situs) yang langsung membuka peramban saat diklik.

### Catatan
Versi ini dibangun di atas 0.5.2 (engine upstream tanpa patch). Panel Cheats
belum ikut — akan menyusul setelah launcher C terbukti stabil.

## [0.6.1] — 2026-11-14

### Diperbaiki — paket gagal dipasang di Linux Mint 22.3 / Ubuntu 24.04
Laporan: *"Kesalahan: Dependency is not satisfiable: libjpeg62-turbo"*.

Penyebabnya bukan mesin pemakai. `libjpeg62-turbo` memang **tidak ada** di
Ubuntu 24.04 (noble) walau pustakanya ada; di sana berkas `libjpeg.so.62`
dipaketkan sebagai `libjpeg-turbo8` dan `libjpeg62` (keduanya universe).
Sementara itu Debian memakai `libjpeg62-turbo`, dan Ubuntu 22.04 memakai
`libjpeg-turbo8`. Satu nama paket tidak cukup untuk keduanya.

`Depends` sekarang:

    libjpeg62-turbo | libjpeg-turbo8 | libjpeg62

Alternatif kedua dan ketiga ini hanya akan dipakai kalau yang pertama tidak
tersedia, jadi Debian tetap memilih `libjpeg62-turbo` seperti biasa.

### Diperbaiki — `Recommends: mesa-vulkan-drivers` dibuang
Engine tidak perlu Vulkan sama sekali. Di Linux Mint paket itu menarik
`libvulkan1` yang bentrok dengan `libvulkan1` milik driver Intel/Mesa kalau
versinya berbeda, dan kegagalan di situ membuat seluruh pemasangan batal —
padahal `libvulkan1` tidak pernah dibutuhkan.

`Recommends` sekarang tinggal `libgl1-mesa-dri`.

## [Unreleased]

### Rencana
- Flatpak manifest (lebih aman untuk aset di sandbox)
- AppImage untuk distro non-Debian
- Dukungan ekstraksi `.cab` untuk ISO disc installer
- Opsi `[GL]`/`2x` scaling (integer scaling) untuk layar resolusi tinggi
- Hotplug gamepad + pemetaan tombol dari launcher

## [0.6.0] — 2026-11-15

### Ditambahkan — panel Cheats di dalam game
Permintaan: "tambahin cheat menu di dalam game bisa di on ataupun off kayak
unlimited sun, no cooldown".

Menu **Options** kini punya tautan **Cheats** di sisi kiri baris yang sama
dengan tautan *Tentang*. Klik membuka panel berisi dua toggle:

| Toggle | Efek |
|---|---|
| **Sun tak terbatas** | `mSunMoney` diisi 9990 tiap frame (batas atas milik engine) |
| **Tanpa cooldown** | Paket benih yang sedang recharge langsung aktif kembali |

- Panel mengikuti pola yang sama seperti panel Tentang: digambar sendiri,
  tidak butuh aset baru, dan klik di luar barisnya menutup panel.
- Toggle berlaku **seketika**, tanpa restart level — flag dibaca tiap frame
  oleh `Board::ApplyCheats()` dan `SeedPacket::Update()`.
- Memakai cheat menandai save dengan `mHasUsedCheatKeys`, sama seperti
  perilaku engine untuk cheat bawaan.
- Kedua panel (Tentang dan Cheats) saling eksklusif: membuka yang satu
  menutup yang lain.

### Penting — dampak cheat terhadap progres & achievement (hasil audit)
Pertanyaan pemilik proyek: "apakah keberadaan menu cheat ini mengganggu
progress dan achievement game?" Jawabannya, setelah menelusuri `src/`:

**Tidak menyentuh progres.** `mSunMoney` adalah variabel **per-level**
(`SaveGame.cpp:1633`, `BOARD_FIELD_SUN_MONEY`) dan di-reset oleh
`Board::_Load` untuk tiap level. `mCoins` (saldo profil) tidak pernah
disentuh. Level, dunia, dan unlock tidak berubah.

**Tidak memengaruhi achievement.** `ReportAchievement` tidak punya gate cheat
sama sekali. Delapan belas dari dua puluh achievement adalah event gameplay
biasa, jadi dengan matahari tak terbatas semuanya tetap bisa diperoleh.

**Flag `mHasUsedCheatKeys` cuma dipakai untuk satu hal:** memilih kata
"Cheater" alih-alih "Non-cheater" di pesan log saat reanim gagal dimuat
(`Reanimator.cpp:1191`). Tidak ada konsekuensi gameplay.

### Diperbaiki — toggle cheat tidak lagi menyentuh `mCheatKeys`
Versi pertama panel Cheats menyetel `mApp->mCheatKeys = true` agar save tahu
pemain pernah memakai cheat. Ternyata flag itu milik sistem cheat bawaan
engine dan membawa tiga efek samping yang tidak diminta:

| Efek | Kalau `mCheatKeys` menyala |
|---|---|
| `SeedChooserScreen.cpp:88` | Tombol **"Random"** muncul di pemilihan benih |
| `Board.cpp:4406` | Klik mouse saat survival **melompati stage berikutnya** |
| `LawnApp.cpp:1151` | Pemeriksaan "satu instance saja" dinonaktifkan |

Ketiganya berasal dari cheat level-select bawaan, bukan dari toggle kita.
Sekarang `ToggleCheat()` **tidak menyentuh `mCheatKeys`**; kedua toggle
berdiri sendiri lewat `gCheatUnlimitedSun` dan `gCheatNoCooldown`.

Sebagai gantinya, panel Options menampilkan penanda kecil **"ON"** di samping
tautan Cheats selama salah satu toggle aktif — pemain selalu tahu level itu
sedang dijalankan dengan bantuan, bahkan setelah panelnya ditutup.

**Catatan jujur:** dengan matahari tak terbatas, achievement seperti
*Sunny Days* (kumpulkan 8000 matahari) praktis otomatis. Itu konsekuensi wajar
dari cheat, bukan bug — dan penanda "ON" membuatnya terlihat.

### Diubah — engine kini hasil build sendiri, bukan artefak upstream
Ini keputusan sadar dan **mengubah model provenance** proyek:

- Sebelumnya `build-deb.sh` menunjuk rilis upstream `0.2.7` apa adanya dan
  checksum-nya bisa dicocokkan siapa pun dengan `curl | sha256sum`.
- Sekarang biner adalah **upstream 0.2.7 + `patches/widescreen.patch`**, karena
  patch menambah fitur di dalam engine (panel Tentang, toggle Fill Screen,
  panel Cheats).
- `ENGINE_SHA256` =
  `b587ec9e1a8da7807974b4a19f6c41522c9fe4e418bd088aca39a8f6c3671f25` (biner
  ter-strip). Cara membangun ulang dan memverifikasi ada di
  `docs/BUILDING.md` §3.
- Biner rilis **terikat dinamis** ke SDL2 (sama seperti artefak upstream),
  jadi `libsdl2-2.0-0`, `libpng16-16`, dan `libjpeg62-turbo` ditambahkan ke
  `Depends`. Tanpa itu paket akan gagal dijalankan di mesin bersih.

### Diperbaiki — patch tidak lagi memakai `git apply`
`patches/widescreen.patch` sekarang diterapkan dengan
`patch -p1 --fuzz=3`, bukan `git apply`. `git apply` menolak dengan
`patch does not apply` karena konteks `Window.cpp`
(`SDL_SetWindowFullscreen(..., (!mIsWindowed ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0))`)
berbeda dari asumsi patch lama, sementara `git apply` tidak punya mode fuzz.
`docs/BUILDING.md` §3.2 sudah disesuaikan.

### Diperbaiki — `SDL_SyncWindow` dijaga untuk SDL2
Panggilan `SDL_SyncWindow()` dibungkus `#if SDL_VERSION_ATLEAST(3, 0, 0)`.
Fungsi itu hanya ada di SDL3; artefak 0.2.7 memakai SDL2 sehingga build gagal
tanpa penjagaan.

## [0.5.2] — 2026-11-14

### Diperbaiki — dua ketidaksinkronan di README
Dilaporkan saat menyiapkan postingan Reddit.

**1. Versi paket di perintah instalasi masih `0.1.0`.** Rilis sudah di `0.5.2`
sejak beberapa versi lalu, tapi blok *Quick install*, perintah verifikasi
checksum, perintah tarball, dan contoh output build di README Inggris maupun
Indonesia masih menyebut `0.1.0`. Siapa pun yang menyalin perintah itu akan
gagal karena berkasnya tidak ada. Kesepuluh tempat sudah diselaraskan ke
`0.5.2`. (`Fixed in 0.2.1` di bagian troubleshooting justru **benar** — itu
menandai versi tempat perbaikan `partner_logo` masuk, bukan versi terkini.)

**2. Klaim "pure Python" vs `cabextract` terkesan kontradiktif.** Penjelasan
dipisah agar jelas jalur mana yang butuh tool:

| Sumber | Pembaca | Tool eksternal |
|---|---|---|
| ISO | ISO9660 murni Python | tidak ada |
| ZIP | `zipfile` | tidak ada |
| Folder | filesystem | tidak ada |
| `.exe` → CAB MSZIP/NONE | MSCF murni Python | tidak ada |
| `.exe` → CAB LZX/Quantum | `cabextract` | `cabextract` |

Baris terakhir yang relevan sehari-hari: **installer PvZ GOTY 1.2.0.1073
memakai LZX**, yang tidak bisa didekode pustaka standar Python. Launcher
mencoba dekoder bawaan dulu, baru jatuh ke `cabextract`. Ditambahkan di
`README.md` dan `README.id.md` sebagai sub-bagian baru, dan tabel deteksi
`.exe` di `docs/ARCHITECTURE.md` (EN + ID) serta tabel dependensi di
`docs/SPECIFICATIONS.md` (EN + ID) ikut dipertegas.

### Ditambahkan — tangkapan layar di README
Permintaan: "tambahin 2 foto ini dong di readme biar orang lihat ga bosan".

- `docs/screenshots/menu.jpg` (189 KB) — menu utama, 1366×768 penuh.
- `docs/screenshots/about.jpg` (155 KB) — panel Tentang in-game dengan tombol
  donasi Saweria & Ko-fi.
- Keduanya diambil di ThinkPad X270 / Linux Mint 22.3 XFCE dengan
  **Fill Screen (16:9)** aktif, jadi sekaligus jadi bukti widescreen berjalan:
  tidak ada pillarbox 4:3, tidak ada Wine atau emulator.
- Galeri ditambahkan ke `README.md` (**Screenshots**) dan `README.id.md`
  (**Tangkapan layar**), berupa tabel dua kolom yang gambarnya bisa diklik
  untuk melihat ukuran penuh.
- PNG asli 1,3 MB + 911 KB dikompres ke JPEG progresif 1280×720 — total turun
  dari **2,2 MB ke 344 KB** tanpa kehilangan detail yang terlihat.
- **Pernyataan legal ditambahkan** karena gambar memuat karya seni EA:
  - `NOTICE` §3b — tangkapan layar bukan bagian paket, bukan GPL, bukan
    distribusi aset.
  - `docs/PROTECTION.md` §4 + `.id.md` — aturan yang sama untuk kontributor.
- CI `attribution` kini menolak berkas gambar di luar `docs/screenshots/` dan
  `icons/`, serta menolak gambar > 400 KB di folder tangkapan layar.

### Ditambahkan — dokumentasi dua bahasa (English / Indonesia)
Dilaporkan: "repo nya masih di dominasi bahasa indonesia di .md".

**English kini jadi default** karena itu yang dibaca pengunjung asing di GitHub;
Bahasa Indonesia tetap tersedia penuh sebagai berkas `.id.md` di sebelahnya.

| Dokumen | English | Indonesia |
|---|---|---|
| Spesifikasi | `docs/SPECIFICATIONS.md` | `docs/SPECIFICATIONS.id.md` |
| Membangun | `docs/BUILDING.md` | `docs/BUILDING.id.md` |
| Arsitektur | `docs/ARCHITECTURE.md` | `docs/ARCHITECTURE.id.md` |
| Perlindungan karya | `docs/PROTECTION.md` | `docs/PROTECTION.id.md` |
| Kebijakan keamanan | `SECURITY.md` | `SECURITY.id.md` |
| Kontribusi | `CONTRIBUTING.md` | `CONTRIBUTING.id.md` |
| README | `README.md` | `README.id.md` |

- Setiap dokumen punya baris pemilih bahasa di bagian atasnya, jadi pembaca
  bisa berpindah tanpa kembali ke README.
- `README.md` dan `README.id.md` sama-sama memuat tabel **Documentation** dengan
  tautan ke kedua bahasa.
- `README.id.md` disegarkan: badge `v0.1.0` yang usang diganti badge build,
  attribution, lisensi, platform, dan rilis `v0.5.2`; banner hak cipta
  ditambahkan.
- Konten teknis kedua bahasa dijaga identik — termasuk peringatan "jangan
  percaya klaim 100+ FPS", batasan 5 lajur, dan tabel angka pemakaian nyata.
- Pemeriksaan tautan silang: 0 tautan rusak di seluruh berkas Markdown.

### Diperbaiki — engine dirujuk ke rilis upstream yang benar
Dilaporkan: CI `package` gagal di GitHub Actions dengan `checksum engine tidak
cocok` (HTTP 404 pada URL unduhan).

**Akar masalah.** `build-deb.sh` menunjuk `ENGINE_VERSION="0.2.7-widescreen"`,
tag yang **tidak pernah ada** di repo upstream. Checksum `77f98a45…` adalah milik
biner hasil build lokal, sehingga setiap mesin yang tidak punya biner itu
(termasuk runner CI) akan gagal mengunduh.

**Perbaikan.**
- `ENGINE_URL` kini menunjuk rilis resmi `0.2.7` + aset
  `pvz-portable-linux-static-x86_64`.
- `ENGINE_SHA256` = `add5bc1b68d6c2a7deba6e8195a1c55c342d6d5ef4bf13af99751b8ed65aa8d9`,
  hasil verifikasi langsung atas artefak upstream (12.083.040 byte).
- Widescreen tetap berfungsi tanpa menambal biner: launcher menulis setelan ke
  `registry.regemu` sebelum engine dijalankan. Ini membuat checksum bisa
  diaudit publik — siapa pun bisa `curl | sha256sum` dan mencocokkannya.
- Pesan galat checksum sekarang menyebutkan URL, tiga kemungkinan penyebab, dan
  cara memakai engine hasil build sendiri (`--engine`).
- `docs/BUILDING.md` §3.7 dipecah: jalur A (artefak upstream, dipakai rilis
  resmi) dan jalur B (build sendiri).
- `NOTICE` §5 memuat pernyataan hak cipta eksplisit
  `(C) 2026 Katon Bagaskoro <cimong2356@gmail.com>`.
- CI `attribution` menerima nama, email, atau username sebagai bukti atribusi
  (sebelumnya hanya nama).

### Dokumentasi & perlindungan karya
- **docs/SPECIFICATIONS.md** — spec minimum lengkap: CPU, RAM, GPU per model,
  disk, layar, OS, sesi desktop, cara verifikasi driver, angka pemakaian nyata,
  dan daftar hal yang **tidak** dibutuhkan (Wine, Vulkan, Node, dll).
- **docs/PROTECTION.md** — apa yang dilindungi, apa yang tidak, hak & kewajiban
  GPL-3.0, aturan merek, dan langkah yang ditempuh bila terjadi pelanggaran.
- **docs/BUILDING.md** — membangun launcher & engine dari nol, termasuk shim
  `MPG123::mpg123` dan alasan `-j1`.
- **docs/ARCHITECTURE.md** — alur data, titik patch engine, keputusan desain
  yang sudah final.
- **SECURITY.md** — cakupan, jalur pelaporan privat, dan cara memverifikasi
  paket rilis.
- **PUSH-GITHUB.md** — panduan push lewat terminal (SSH & token, branch
  protection, rilis bertag).
- **.github/workflows/attribution.yml** — CI yang menolak commit yang menghapus
  notis hak cipta, menyertakan aset game, atau membocorkan kredensial.
- Header hak cipta GPL ditambahkan ke seluruh berkas sumber.
- `Maintainer` di packaging memakai email asli pemilik proyek.

### Diperbaiki — tampilan Tentang dirapikan, tautan bisa diklik
Dilaporkan: "tampilannya kepotong ga rapi dan link-nya gabisa di pencet".

**Tata letak.** Panel diperbesar jadi 363x248 dan semua isi ditata ulang:

- Tidak ada lagi teks yang bertumpuk. Sebelumnya dua baris kredit memakai
  koordinat Y absolut sehingga menimpa baris "Dibuat oleh" dan nama pembuat.
- Hierarki jelas: judul → "Dibuat oleh" → nama → garis pemisah → dukungan
  → kredit engine → disclaimer.
- Semua teks rata tengah, jadi tidak ada lagi baris yang menggantung.

**Tautan jadi tombol.** Kedua URL kini berbentuk tombol berbingkai yang bisa
diklik, bukan teks mati:

| Tombol | Membuka |
|---|---|
| Saweria | `https://saweria.co/Kabako` |
| Ko-fi | `https://ko-fi.com/katonbagaskoro` |

Tombol menyala hijau saat kursor di atasnya, dan nama platform ditampilkan
utuh ("Saweria", "Ko-fi") — alamat lengkapnya tetap tercetak di panel Tentang
versi jendela aplikasi.

**Browser benar-benar terbuka.** `SexyAppBase::OpenURL()` ternyata cuma stub
di port ini — ia mencatat URL lalu tidak pernah memanggil `xdg-open`, jadi
tautan mana pun di game tidak berfungsi. Sekarang memakai `SDL_OpenURL()`
yang menangani xdg-open / ShellExecute sesuai platform.

### Diverifikasi
Dengan shim `xdg-open` yang mencatat argumennya:

```
https://saweria.co/Kabako
https://ko-fi.com/katonbagaskoro
```

Kedua URL benar-benar dikirim ke sistem saat tombolnya diklik.

## [0.5.1] — 2026-11-14

### Ditambahkan — Tentang di dalam game (dialog Options)
Tautan **"Tentang / About"** sekarang ada **di dialog Options milik game**,
tepat di bawah baris "Fill Screen (16:9)". Klik tautan itu dan muncul panel
berisi:

- Pembuat: **Katon Bagaskoro**
- **saweria.co/Kabako**
- **ko-fi.com/katonbagaskoro**
- Kredit engine PvZ-Portable (LGPL-3.0) dan disclaimer EA

Klik di mana saja (atau tekan Esc) untuk menutup panel dan kembali ke opsi.

### Detail teknis
Panel digambar langsung dengan `FillRect`/`PvzpDrawString` memakai font game
sendiri (`FONT_DWARVENTODCRAFT12/15`), jadi **tidak butuh aset baru** dan tetap
tampil sama di semua resolusi.

Kontrol (2 slider + 3 checkbox) adalah widget anak yang digambar setelah
`Draw()` induk, sehingga panel akan tertembus kalau dibiarkan. Karena itu
`SetAboutPanelOpen()` menyembunyikan kelimanya selama panel terbuka.

Posisi tautan ikut tergeser +25 px saat dialog dibuka dari pemilih level
(`mFromGameSelector`), sama seperti baris opsi lainnya.

### Diverifikasi dengan screenshot
| Konteks | Hasil |
|---|---|
| Options dari menu utama | Tautan tampil, panel terbuka bersih |
| Options saat bermain | Tautan tampil di posisi benar, panel bersih |
| Klik di luar / Esc | Panel tertutup, checkbox kembali |
| Posisi | Tidak menabrak "Fill Screen" maupun tombol OK |

## [0.5.0] — 2026-11-14

### Ditambahkan — dialog Tentang dengan kredit & tautan donasi
- Tombol **Tentang** di jendela Pengaturan, dan entri menu aplikasi
  **Plants vs. Zombies — Tentang**.
- Nama pembuat: **Katon Bagaskoro**.
- Tautan donasi: **Saweria** (`https://saweria.co/Kabako`) dan
  **Ko-fi** (`https://ko-fi.com/katonbagaskoro`), plus kredit engine
  PvZ-Portable dan lisensi LGPL-3.0.
- URL dicetak di bawah tiap tautan dan bisa disorot/dikopi, jadi tetap
  terbaca meskipun browser gagal terbuka.
- Kalau `xdg-open` tidak tersedia, dialog menampilkan pesan agar URL disalin
  manual — tidak gagal diam-diam.
- Flag baru `pvz-native --about` (alias `--tentang`). Tanpa GTK3, tautan
  dicetak ke terminal, bukan error.

### Diperbaiki
- Nomor versi di dialog Tentang sebelumnya selalu `0.1.0` karena dibaca dari
  konstanta internal. Sekarang `build-deb.sh` menanam file `VERSION` di
  `/usr/lib/pvz-native/VERSION` sehingga angkanya ikut rilis.
- `--about` sempat jatuh ke alur normal dan **menjalankan game**. Sekarang
  keluar langsung setelah dialog.

### Test
68 test (sebelumnya 57) — 11 test baru untuk dialog Tentang: nama pembuat,
kedua URL donasi, resolusi versi, pembukaan tautan, dan impor tanpa GTK.

## [0.4.1] — 2026-11-14

### Diperbaiki — centang Full Screen tidak bisa dimatikan
Dilaporkan: "mau di-off-in atau di-on-in, Full Screen tetap on terus".

Ada dua bug yang saling menutupi:

1. **`SwitchScreenMode` keluar terlalu cepat.** `KillNewOptionsDialog()`
   memanggilnya dengan `force=false`, sehingga pemeriksaan
   `mIsWindowed == wantWindowed` langsung `return` dan window SDL tidak pernah
   diubah. Sekarang memakai `force=true`.
2. **Status internal tidak sinkron dengan window nyata.** `mIsWindowed` bisa
   bernilai "windowed" padahal `SDL_WINDOW_FULLSCREEN` masih aktif, jadi
   centang berikutnya membaca nilai yang salah. `MakeWindow()` sekarang
   menyinkronkan `mIsWindowed` dari flag SDL yang sebenarnya setelah
   `SDL_SetWindowFullscreen()` + `SDL_SyncWindow()`.

### Diverifikasi
| Aksi | Hasil |
|---|---|
| Lepas centang Full Screen + OK | Window keluar dari fullscreen |
| Buka Options lagi | Centang tetap kosong |
| Centang lagi + OK | Kembali fullscreen |
| Keluar game | `ScreenMode=0` tersimpan di `registry.regemu` |
| Jalankan ulang | Mode terakhir dipakai |

### Catatan
`Fill Screen (16:9)` dan `Full Screen` adalah dua hal berbeda dan keduanya
bisa diatur sendiri-sendiri:

- **Full Screen** = jendela menutupi seluruh layar atau tidak.
- **Fill Screen (16:9)** = gambar direntangkan mengisi lebar layar atau
  dibiarkan 4:3 dengan batang hitam.

## [0.4.0] — 2026-11-14

### Ditambahkan — kontrol langsung di dalam game
- **Centang "Fill Screen (16:9)" di dialog Options** milik game, tepat di
  bawah "Full Screen". Tanpa terminal, tanpa jendela pengaturan terpisah.
- **Aktif secara default.** Setelah instalasi, game langsung tampil penuh;
  tidak ada yang perlu disetel.
- Perubahan berlaku seketika setelah klik OK dan tersimpan di
  `registry.regemu` (`WidescreenStretch`).

### Detail tata letak
Panel Options hanya 423x498 dan menyisakan ~30px di bawah tinggi tombol
terakhir. Supaya baris baru muat tanpa menabrak apa pun, blok kontrol
digeser ke atas 12px dan tombol di bawahnya tetap pada posisinya:

| Elemen | Sebelum | Sesudah |
|---|---|---|
| Music slider | y=116 | y=104 |
| Sound FX slider | y=143 | y=131 |
| 3D Acceleration | y=175 | y=163 |
| Full Screen | y=206 | y=194 |
| Fill Screen | — | **y=225** |

Diverifikasi dengan screenshot di kedua konteks (dibuka dari menu utama dan
saat bermain): centang tampil, tercentang, dan tidak menimpa tombol.

## [0.3.3] — 2026-11-14

### Diperbaiki
- Engine dibangun ulang dan checksum diperbarui. Build sebelumnya (0.3.2)
  dibuat saat eksperimen wide-layout masih aktif, sehingga latar layar judul
  bisa menyisakan area hitam. Sekarang kembali ke perilaku stretch yang stabil.

### Dicoba lalu dibatalkan
- Menambahkan centang "Fill Screen (16:9)" langsung di dialog Options dalam
  game. Sempat tampil dan berfungsi, tetapi posisinya tidak stabil: ukuran
  `options_menuback.jpg` hanya 423x498 (menyisakan ~30px di bawah), dan
  dialog memakai offset berbeda tergantung apakah dibuka dari menu utama
  atau saat bermain. Centang bisa hilang atau menimpa tombol lain.
  Perubahan itu dibatalkan agar tidak menyerahkan UI yang rusak sebagian.
  Jalur yang dipakai: jendela Pengaturan GTK (`--settings`) dan `--wide`.

## [0.3.2] — 2026-11-14

### Ditambahkan — pengaturan tanpa terminal
- **`pvz-native --settings`** membuka jendela Pengaturan GTK3: centang
  "Isi seluruh layar (16:9)" dan "Mulai dalam mode layar penuh", lalu
  **Simpan** atau **Simpan & Mainkan**. Tidak perlu menyentuh terminal.
- **Entri menu aplikasi** `pvz-native-settings.desktop` sehingga muncul di
  menu XFCE sebagai "Plants vs. Zombies — Pengaturan".
- Launcher memilih interpreter yang benar-benar bisa `import gi`
  (`/usr/bin/python3`), bukan sekadar `python3` dari PATH — penting kalau
  pengguna punya pyenv/conda/venv.
- Kalau GTK3 tidak ada, launcher menampilkan pesan yang menyebut paket yang
  perlu dipasang beserta padanan perintah terminalnya.
- `Depends` bertambah: `python3-gi`, `gir1.2-gtk-3.0`.
- 5 test baru → **57 test**.

## [0.3.1] — 2026-11-14

### Ditambahkan — widescreen sungguhan
Engine bawaan mengunci rasio 4:3 (`GLInterface::UpdateViewport` memaksa
`vw = height * 4 / 3`). Sekarang engine **dibangun ulang dari source upstream
dengan patch**:

- `PVZ_WIDESCREEN=1` membuat viewport mengisi seluruh jendela, tanpa letterbox.
- Patch ada di `GLInterface.cpp` (cabang viewport) dan `SexyAppBase.cpp`
  (pembacaan env), disimpan sebagai `patches/widescreen.patch`.
- Flag launcher: `--wide` / `--no-wide`, preferensi disimpan di
  `$XDG_CONFIG_HOME/pvz-native/widescreen`.
- Engine ikut dibangun dengan `DO_FIX_BUGS=ON` (perbaikan bug komunitas
  untuk 1.2.0.1073).

Diverifikasi dengan screenshot di Xvfb 1366x768: menu, layar mulai, dan
gameplay tampil penuh tanpa batang hitam.

### Konsekuensi yang perlu diketahui
Karena layar aslinya 4:3, peregangan ke 16:9 membuat elemen bergeser
sedikit: papan "START ADVENTURE" bergerak ke kanan dan tombol
Options/Help/Quit ke kanan bawah. Semua masih bisa diklik dan gameplay
tidak terpengaruh. Ini kompromi yang tidak bisa dihindari tanpa mengubah
tata letak UI satu per satu.

### Perubahan dependensi
Engine baru menautkan library sistem: `libopenmpt0`, `libmpg123-0`,
`libvorbis0a`, `libvorbisfile3`, `libogg0`, `zlib1g`. `Depends` diperbarui.
Engine bawaan sebelumnya static penuh, jadi ini perubahan yang perlu
diperhatikan saat memasang.

## [0.3.0] — 2026-11-14

### Ditambahkan
- **`pvz-native display [fullscreen|windowed|show]`** — lihat dan ubah mode
  layar tanpa masuk ke menu dalam game. Membaca/menulis `registry.regemu`
  (format `RegEmu` milik engine) secara langsung.
- **Wizard menanyakan mode layar** setelah aset terpasang.
- `--where` menampilkan mode layar aktif; `--doctor` juga.
- Modul `pvznative/display.py` dengan pembaca/penulis `registry.regemu`
  lengkap (mempertahankan nilai lain seperti `InProgress`, `MusicVolume`).
- 6 test baru (`test_display.py`) → 52 test.

### Catatan penting soal rasio layar
Engine **sengaja** menjaga rasio 4:3:

```cpp
// GLInterface.cpp
vw = height * 4 / 3;   // letterbox di kiri-kanan
```

`mWidescreenAware = false` dan `mWindowAspect.Set(4, 3)` di `SexyAppBase`.
Tidak ada opsi build atau env var untuk mematikannya — widescreen butuh
perubahan kode engine, yang berada di luar paket ini. Jadi yang bisa
ditawarkan adalah **fullscreen dengan letterbox** atau jendela yang bisa
di-resize, bukan gambar yang memenuhi seluruh layar 16:9.

## [0.2.7] — 2026-11-14

### Diperbaiki
- **Opsi yang tidak dikenal ditelan diam-diam.** `pvz-native --inspect FILE`
  tidak melakukan apa pun dan keluar tanpa pesan, karena launcher
  memasukkannya ke daftar argumen lalu tidak pernah memakainya. Sekarang
  launcher melaporkan `opsi tidak dikenal` dan keluar dengan kode 2.
- Launcher shell belum meneruskan `--inspect` ke CLI Python (sejak 0.2.6).

### Ditambahkan
- `pvz-native --help` / `-h` dengan daftar opsi lengkap.

## [0.2.6] — 2026-11-14

### Ditambahkan
- **`pvz-native --inspect PATH`** — periksa satu ISO/ZIP/folder/`.exe` **tanpa
  memasang apa pun**, lalu beri tahu apakah sumber itu kompatibel. Exit code 2
  kalau tidak kompatibel, sehingga bisa dipakai di skrip. Ini menjawab
  pertanyaan "ISO-ku ini bisa dipakai atau tidak?" sebelum menjalankan wizard.

### Diperbaiki
- Pencocokan file wajib di dalam pak kini toleran terhadap perbedaan huruf
  besar/kecil dan prefix folder, sehingga tidak salah menuduh paket yang
  sebenarnya lengkap.
- Launcher shell meneruskan `--inspect` (sebelumnya jatuh ke alur wizard).

## [0.2.5] — 2026-11-14

Penegakan kontrak aset. Sebelumnya wizard **menerima** paket yang tidak bisa
boot (hanya memberi peringatan), sehingga `--setup --force` dengan sumber yang
salah tetap "berhasil" dan masalahnya baru terlihat saat game crash.

### Ditambahkan
- `assets.IncompatibleAssets` dan validasi `required_missing()`. Pemindaian
  aset (folder, ISO, ZIP, dan hasil ekstraksi installer) kini **menolak**
  paket yang tidak memuat `reanim/LoadBar_sprout.reanim` atau
  `compiled/reanim/LoadBar_sprout.reanim.compiled`.
- `setup._finalize()` memvalidasi hasil ekstraksi sebelum menandai aset
  "terpasang"; kalau tidak valid, folder aset dikosongkan dan penyiapan
  gagal dengan pesan yang menyebutkan penyebabnya.

### Diperbaiki
- `PakReader` menerima file object, bukan hanya path. Sebelumnya validasi
  isi pak untuk jalur ISO/ZIP gagal tanpa suara.

### Test
- 46 test (dari 44). Fixture instalasi kini memakai `boot_files()` sehingga
  mewakili pak yang benar-benar bisa boot.

## [0.2.4] — 2026-11-14

Diagnosis akhir dari pengujian pengguna: crash `missing resource
compiled/reanim/LoadBar_sprout.reanim.compiled` ternyata **bukan** bug engine
maupun driver. `main.pak` yang dipakai berasal dari build lain (24,9 MB,
bertanggal 2009) yang tidak memuat `reanim/LoadBar_sprout.reanim`.
`--verify` versi lama melaporkan "439/439 gambar tersedia" sehingga terlihat
sehat, padahal paketnya tidak bisa dipakai.

### Ditambahkan
- **Preflight isi `main.pak`** (`installer.audit_pak_contents`). Memeriksa
  keberadaan file yang diminta engine saat startup:
  `properties/resources.xml`, `properties/LawnStrings.txt`,
  `reanim/LoadBar_sprout.reanim`, dan
  `compiled/reanim/LoadBar_sprout.reanim.compiled`.
- **Launcher menolak menjalankan game** dengan aset yang tidak memuat file
  wajib tersebut, dan menampilkan daftar file yang hilang beserta
  `--setup --force`. Sebelumnya game hanya menutup diri tanpa penjelasan.
- `--verify` menampilkan **jumlah entri** di dalam pak dan gagal dengan
  pesan jelas bila file wajib tidak ada.

### Diperbaiki
- `--verify` berhenti di pemeriksaan checksum sebelum sempat memeriksa isi.
  Urutan dibalik: isi pak diperiksa lebih dulu karena lebih menentukan;
  checksum hanya menjadi peringatan di akhir.
- `audit_pak_contents` tidak menerima argumen berupa `str`.

## [0.2.3] — 2026-11-14

Dua bug yang membuat diagnosis mustahil dilakukan.

### Diperbaiki
- **`--debug` sama sekali tidak berfungsi.** Flag ini hanya dimasukkan ke
  argumen yang diteruskan ke engine, sehingga engine menolaknya dengan
  `Invalid command line parameter: --debug` — dan log tetap disembunyikan.
  Sekarang flag ini benar-benar mengaktifkan mode log-ke-terminal.
- **`--doctor` melaporkan daftar DRI driver yang salah.** Daftar dipotong
  secara alfabetis sehingga `iris_dri` dan `radeonsi_dri` tidak pernah
  muncul walaupun terpasang. Sekarang hanya driver relevan yang ditampilkan,
  lengkap dengan keterangan GPU-nya.
- Pesan khusus bila engine menolak argumen launcher
  (`Invalid command line parameter`), agar bug semacam ini tidak lagi
  terlihat seperti "game diam saja".

### Ditambahkan
- `--verify` menampilkan **ukuran dalam byte** dan **tanggal file**
  `main.pak`.
- `--verify` memperingatkan bila `main.pak` jauh lebih kecil dari ~42,8 MiB
  (ukuran rilis PC 1.2.0.1073) — indikasi build mobile/reduced yang akan
  membuat engine crash.

## [0.2.2] — 2026-11-14

Perbaikan kualitas laporan crash. Dilaporkan dari pengujian nyata: game
langsung menutup diri tanpa pesan ("langsung crash"), sehingga tidak ada
informasi untuk didiagnosis.

### Ditambahkan
- **Deteksi crash berbasis sinyal.** Kode keluar >128 kini diterjemahkan
  menjadi nama sinyal (SIGSEGV, SIGABRT, SIGILL, ...) dan ditampilkan sebagai
  penyebab, bukan sekadar "kode 1".
- **Log crash disimpan permanen** di
  `~/.local/share/pvz-native/logs/last-crash.log`, bukan dihapus.
- **Dialog error menyertakan sampai 6 baris log terakhir** (tanpa baris
  `INFO:`), jadi penyebab terlihat tanpa perlu membuka file.
- **`--doctor` mencetak informasi grafis**: nama GPU, renderer OpenGL,
  Vulkan ICD yang terpasang, driver DRI, session type, dan variabel
  `MESA_*`/`LIBGL_*` yang sedang aktif. Plus ringkasan log crash terakhir.
- Pesan khusus untuk `Failed to load image` yang mengarahkan ke
  `--verify` dan `--setup --force`.

### Catatan
- `--debug` sekarang meneruskan kode keluar engine apa adanya dan tidak
  menampilkan dialog, supaya log bisa dibaca di terminal.

## [0.2.1] — 2026-11-14

Perbaikan bug yang dilaporkan dari pengujian nyata: aset dari ISO CD berhenti
di layar "FATAL ERROR — Failed to load image: properties/partner_logo".

### Diperbaiki
- **`properties/` yang dikirim sebagai file longgar di installer kini ikut
  diekstrak.** Sebelumnya launcher hanya mengeluarkan `properties/` dari
  dalam `main.pak`, padahal installer PopCap juga mengirim
  `partner.xml`, `partner_logo.jpg`, dan file `.sig` di luar pak.
  `resources.xml` (di dalam pak) mendeklarasikan
  `<Image id="PARTNER_LOGO" path="partner_logo" />` sehingga engine berhenti
  kalau gambarnya tidak ada.
- **`--verify` sekarang mengaudit seluruh deklarasi `<Image path=...>`** di
  `resources.xml` dan melaporkan gambar yang hilang, bukan hanya memeriksa
  checksum `main.pak`. Pada aset CD lengkap hasilnya `691/691 tersedia`.
- `--doctor` ikut melaporkan aset yang tidak lengkap dengan saran
  `pvz-native --setup --force`.

### Catatan
- Tekstur `blank` dikecualikan dari audit karena dibuat engine saat runtime.

## [0.2.0] — 2026-11-14

Fokus: **ISO disc installer** — kasus paling sering terjadi di dunia nyata.
Rilis 0.1.0 menolak ISO semacam ini dengan pesan "pasang dulu di Windows/Wine",
yang tidak masuk akal untuk proyek native Linux.

### Ditambahkan
- **Ekstraksi langsung dari installer.** `installers/PlantsVsZombiesSetup.exe`
  di dalam ISO CD resmi dibaca, `main.pak` (44,9 MB) diambil dari CAB yang
  tertanam, tanpa Wine dan tanpa Windows. Terukur 0,33 detik di mesin uji.
- **Dukungan file `.exe` sebagai sumber aset.** Mode baru di wizard
  ("Dari file installer") plus `--exe` di CLI.
- **`tools/pvznative/cab.py`** — pembaca Microsoft Cabinet (MSCF) dengan
  dukungan NONE dan MSZIP, deteksi CAB bersarang di self-extractor, dan
  validasi header untuk menghindari false positive signature `MSCF`.
- **`tools/pvznative/pak.py`** — pembaca `main.pak` PopCap, termasuk dekode
  XOR `0xF7`.
- **`tools/pvznative/installer.py`** — orkestrasi: cari CAB, ekstrak
  `main.pak`, lalu keluarkan `properties/` dari dalam pak.
- **Ekstraksi `properties/` dari dalam `main.pak`.** Diperlukan karena
  installer CD tidak menyertakan `resources.xml` dan `LawnStrings.txt` di
  luar pak.
- Dependensi paket: `cabextract` (dipakai untuk CAB berkompresi LZX).
- 16 test baru untuk CAB, PAK, installer, dan ISO-berisi-installer.

### Diperbaiki
- **Validasi `main.pak` menolak aset CD yang sah.** File dari CD tersimpan
  ter-XOR, sehingga magic di disk terbaca `0x4D37BD37`, bukan `0xBAC04AC0`.
  Launcher sekarang menerima keduanya.
- Pembaca CAB tidak lagi menolak CAB berkompresi LZX saat *membaca index* —
  index selalu bisa dibaca; hanya dekompresinya yang butuh `cabextract`.
- Blok penutup folder CAB dikenali dari `cbData==0 && cbUncomp==0`, bukan dari
  `checksum==0`: CAB PopCap mengisi field checksum dengan nilai sisa.
- Setelah aset dari installer dipasang, versi dan checksum dihitung ulang dari
  hasil ekstraksi, bukan dari nilai sementara sebelum ekstraksi.

## [0.1.0] — 2026-11-13

Rilis pertama. Fokusnya: membuat instalasi PvZ native bisa dilakukan orang
non-developer di Linux Mint/Ubuntu tanpa terminal dan tanpa tool tambahan.

### Ditambahkan
- **Pembaca ISO9660 murni Python** (`pvznative.iso9660`). Tanpa `7z`, `unar`,
  `fuse`, atau root. Mendukung Joliet, direktori bersarang, dan pembacaan
  streaming untuk file besar.
- **Wizard first-run** dengan tiga jalur: file ISO/ZIP, folder instalasi, atau
  panduan membeli game secara legal.
- **Deteksi versi aset** sebelum bermain. Mengenali 1.2.0.1073 (PopCap
  standalone) dan 1.2.0.1096 (Steam GOTY) lewat signature `CRAZY_DAVE_1700`
  di `LawnStrings.txt`, lalu memperingatkan soal bug kosmetik yang diketahui.
- **Deteksi otomatis instalasi game** di library Steam native, Steam Flatpak,
  Wine prefix PopCap, dan `~/.local/share/nvz-portable`.
- **Dukungan ZIP** sebagai sumber aset, termasuk ZIP dengan folder induk.
- **Deteksi ISO disc installer**: kalau ISO hanya berisi `setup.exe`/`.cab`,
  launcher menjelaskan alternatifnya alih-alih gagal dengan pesan kriptik.
- **Validasi magic number** `main.pak` (0xBAC04AC0) sebelum aset dianggap sah.
- **Paket `.deb`**: engine statis terverifikasi checksum, entry menu
  `Plants vs. Zombies` + `Setup Aset`, ikon 48/64/128/256/512 px + SVG.
- **CLI**: `setup`, `doctor`, `verify`, `where`, `uninstall`, serta flag
  `--iso`, `--from-dir`, `--yes`, `--debug`.
- **Diagnosa `--doctor`** yang melaporkan engine, aset, driver GL, dan session
  type — dirancang agar hasilnya bisa langsung ditempel ke issue report.
- **22 test otomatis** yang membuat ISO/ZIP sintetis, jadi tidak butuh aset
  berhak cipta untuk verifikasi.

### Diperbaiki
- Engine upstream keluar dengan **kode 0** walaupun gagal fatal (mis. gagal
  membuat konteks OpenGL). Launcher sekarang memeriksa isi log dan menampilkan
  penyebab sebenarnya plus langkah perbaikannya. Tanpa ini, gejala yang dilihat
  user hanyalah "diklik, tidak terjadi apa-apa".
- Nama file dari ISO level 1 tersimpan UPPERCASE (`PROPERTIES/`), sedangkan
  engine mencari `properties/` huruf kecil. Ekstraksi sekarang menormalkan
  nama ke bentuk kanonik.
- `pvz-native` gagal menemukan paket Python-nya saat dipasang di
  `/usr/lib/pvz-native`. Diperbaiki dengan `PYTHONPATH` eksplisit dan
  `PYTHONDONTWRITEBYTECODE` (agar tidak menulis `__pycache__` ke `/usr`).
- Argumen tambahan pada `--setup` (mis. `--iso`, `--yes`) tidak diteruskan ke
  CLI Python.
- Deteksi versi aset salah membaca `LawnStrings.txt` per baris, padahal nilai
  template berada di baris setelah nama kunci.
- Ikon SVG tidak ter-render oleh ImageMagick (gradient → hitam). Ikon PNG
  sekarang digambar lewat `icons/make_icons.py`, deterministik di semua mesin.

### Catatan
- Performa mengikuti game aslinya: logika dikunci 30/60 FPS. Proyek ini tidak
  mengklaim peningkatan FPS.
- Aset tidak pernah ikut terpaket. Lihat [NOTICE](NOTICE).
