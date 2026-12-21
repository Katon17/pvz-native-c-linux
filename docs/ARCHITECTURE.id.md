# Arsitektur & Alur Data

Dokumen ini menjelaskan **bagaimana bagian-bagian proyek bekerja sama**, untuk
orang yang ingin memodifikasi atau mengaudit kode.

> **English**: see [ARCHITECTURE.md](ARCHITECTURE.md)

---

## 1. Gambaran besar

```
┌──────────────────────────────────────────────────────────────────┐
│  Pengguna                                                        │
│    ├── Menu aplikasi  ──► pvz-native (skrip sh)                  │
│    ├── Menu "Pengaturan" ─► pvz-native --settings                │
│    └── Menu "Tentang"    ─► pvz-native --about                   │
└──────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌──────────────────────────────────────────────────────────────────┐
│  /usr/bin/pvz-native            (POSIX sh, ~380 baris)           │
│    • parse argumen                                               │
│    • cek aset ada / belum                                        │
│    • export PVZ_WIDESCREEN                                       │
│    • exec engine                                                 │
└──────────────────────────────────────────────────────────────────┘
        │                              │
        │ aset belum ada               │ aset ada
        ▼                              ▼
┌──────────────────────────┐   ┌──────────────────────────────────┐
│ wizard (biner yang sama) │   │ /usr/lib/pvz-native/engine/      │
│   setup  (wizard)        │   │   pvz-portable  (biner statis)   │
│   • deteksi ISO/ZIP/EXE  │   │   -resdir <assets>/              │
│   • scan & ekstrak       │   │   -savedir <saves>/              │
│   • verifikasi           │   └──────────────────────────────────┘
└──────────────────────────┘
```

---

## 2. Lapisan kode

| Lapisan | Lokasi | Bahasa | Tugas |
|---|---|---|---|
| **CLI & entry point** | `src/main.c` | C11 | Parsing argumen, menjalankan engine, diagnosa dari log. |
| **Deteksi aset** | `src/assets.c` | C11 | Deteksi ISO/ZIP/folder/installer, pemasangan, audit preflight. |
| **Pembaca format** | `src/pak.c`, `src/iso.c`, `src/zip.c` | C11 | Tabel `main.pak`, ISO9660+Joliet, ZIP (deflate via zlib). |
| **Preferensi** | `src/regemu.c` | C11 | Baca/tulis `registry.regemu` milik engine. |
| **GUI** | `src/gui.c`, `src/settings.c` | C + GTK3 | Dialog wizard, progres, Pengaturan, panel Tentang. |
| **Pembantu** | `src/util.c`, `src/sha256.c`, `src/proses.c` | C11 | Path XDG, state, SHA-256, subprocess. |
| **Packaging** | `build-deb.sh`, `packaging/debian/` | sh + dpkg | Membangun `.deb` dan `.tar.gz`, menanam checksum engine. |
| **Engine** | `lib/pvz-native/engine/pvz-portable` | C++20 (biner) | PvZ-Portable — di-build terpisah, lihat §5. |
| **Test** | `tests/test_c_*.py` | Python (hanya penggerak) | pak/ISO/ZIP sintetis + uji end-to-end launcher. |

### Mengapa launcher ditulis sh, bukan Python?

Supaya tetap jalan walau Python rusak, dan supaya `pvz-native --where` tetap
bisa dipakai untuk mendiagnosa masalah Python. Aturan: **launcher tidak boleh
mengandung logika yang perlu di-test.** Semua yang bercabang rumit ada di
`tests/` yang menguji biner C-nya.

---

## 3. Alur data aset

Aset **tidak pernah** ikut di dalam paket. Alurnya:

```
Sumber milik pengguna              Data pengguna
─────────────────────              ─────────────
ISO installer        ──┐
ZIP                  ──┤
Folder game          ──┼──► wizard ──► ~/.local/share/pvz-native/
Installer .exe       ──┘   (selective)     ├── assets/
                                            │   ├── main.pak
                                            │   └── properties/
                                            ├── saves/
                                            └── logs/
```

**Yang diekstrak hanya dua hal:** `main.pak` dan folder `properties/`.
Sisanya (installer, sisa ISO) tidak disalin dan tidak diubah.

### Deteksi sumber

| Jenis | Cara dideteksi |
|---|---|
| ISO 9660 | Magic `CD001` di offset 0x8001; level-1 uppercase ditangani (matching case-insensitive) |
| ZIP | Magic `PK\x03\x04` |
| Folder | Cek keberadaan `main.pak` + `properties/` |
| Installer `.exe` | Payload CAB dicari lewat magic `MSCF` di dalam biner, lalu didekode pembaca MSCF bawaan (NONE/MSZIP) atau, untuk LZX/Quantum, oleh `cabextract -F "*main.pak"` |

**Jebakan yang sudah ditangani:** ISO level-1 menyimpan nama folder dalam
huruf besar (`PROPERTIES/`), sedangkan kode mengharapkan `properties/`.
Pencocokan dilakukan case-insensitive untuk semua nama di dalam arsip.

---

## 4. Preferensi & penyimpanan state

| State | Lokasi | Format |
|---|---|---|
| Aset | `$XDG_DATA_HOME/pvz-native/assets/` | binary (dari pengguna) |
| Save game | `$XDG_DATA_HOME/pvz-native/saves/` | `userdata/` + `registry.regemu` |
| Log | `$XDG_DATA_HOME/pvz-native/logs/` | teks |
| Preferensi widescreen | `$XDG_CONFIG_HOME/pvz-native/widescreen` | `"1"` / `"0"` |
| Mode layar | `saves/registry.regemu` | custom binary, key `ScreenMode` |

### Format `registry.regemu`

```
"REGEMU" | u16 version=1 | u32 numKeys |
  per key: u32 nameLen | name (utf-8) | u8 type | value
```

Type `4` = integer, `2` = float, `1` = key kosong. Key yang benar-benar ditulis
engine: `CustomCursors, InProgress, MusicVolume, Muted, PreferredX, PreferredY,
ScreenMode, SfxVolume, WidescreenStretch, WaitForVSync`.

Diubah lewat `pvznative/display.py` (CLI) dan `settings_gui.py` (GUI) — keduanya
memakai fungsi yang sama, jadi tidak ada logika ganda.

---

## 5. Patch engine

Engine adalah **biner pihak ketiga** (PvZ-Portable, LGPL-3.0). Kami tidak
mengubah apa pun tanpa mendokumentasikannya.

| Berkas | Isi |
|---|---|
| `patches/widescreen.patch` | Diff lengkap terhadap upstream (886 baris), sumber kewajiban LGPL. |
| `ENGINE_SHA256` di `build-deb.sh` | Checksum biner yang diizinkan masuk paket. Build gagal kalau tidak cocok. |

**Aturan yang dipegang:** kalau patch berubah, checksum **wajib** diperbarui di
commit yang sama. Ini mencegah biner tak dikenal masuk paket tanpa jejak.

> **Catatan soal rilis resmi.** `build-deb.sh` menunjuk **rilis upstream tanpa
> modifikasi** (`0.2.7`), bukan biner ber-patch lokal. Perilaku widescreen
> diterapkan saat runtime lewat `registry.regemu` dan variabel lingkungan
> `PVZ_WIDESCREEN`, jadi engine yang dikirim identik byte-per-byte dengan yang
> diterbitkan upstream dan siapa pun bisa memverifikasinya dengan
> `curl | sha256sum`. Lihat `docs/BUILDING.md` §3.7.

### Apa yang diubah patch

1. `GLInterface.cpp` — cabang *stretch* di `UpdateViewport()` saat
   `gWideScreenStretch` aktif: kanvas 800×600 direntangkan memenuhi seluruh
   jendela (mis. `0,0,1366,768`); mode normal memakai viewport 4:3 di tengah
   (`171,0,1024,768`).
2. `SexyAppBase.cpp` — baca `PVZ_WIDESCREEN` + key registry, default **aktif**.
3. `NewOptionsDialog.cpp/.h` — baris "Fill Screen (16:9)", panel Tentang,
   panel Cheats, tombol donasi (`SDL_OpenURL`).
4. `Window.cpp` — sinkronisasi `mIsWindowed` dengan flag SDL sebenarnya.
5. `LawnApp.cpp` — `SwitchScreenMode(..., true)` agar perubahan mode tidak
   diabaikan.

---

## 6. Alur render (kenapa widescreen bekerja)

```
LawnApp::Init
  mWidth = BOARD_WIDTH (800)
       │
       ▼
GLInterface::Init
  mWidth = mApp->mWidth
  glUniformMatrix4fv(ortho 0..800)        ← kanvas logika tetap 800×600
       │
       ▼
GLInterface::UpdateViewport()   ← TITIK PATCH
  mode normal : viewport 171,0,1024,768   (pillarbox 4:3 di tengah)
  mode stretch: viewport 0,0,1366,768     (kanvas 800×600 direntangkan penuh 16:9)
       │
       ▼
glViewport(...) setiap frame
```

Gameplay tetap **5 lajur**. Yang berubah hanya pemetaan koordinat ke layar;
logika grid, tabrakan, dan jumlah lajur tidak disentuh.

**Batas yang harus diketahui:** aset reanimasi berkanvas tetap 800×600. Karena
itu tidak mungkin menambah lajur tanpa mengganti aset — pendekatan itu sudah
dicoba dan ditolak.

---

## 7. Alur GUI

```
pvz-native --settings
  └─ gtk_init_check()  (jatuh ke zenity/terminal kalau tanpa display)
        ├─ baca state: read_wide(), display.screen_mode()
        ├─ tampilkan 2 checkbox + 4 tombol
        └─ aksi:
            Simpan           → display.set_screen_mode(), write_wide()
            Simpan & Mainkan → apply_now() → Popen(launcher, start_new_session)
            Tentang          → about.run(parent)
            (Tutup)          → keluar tanpa menerapkan
```

**Kenapa semua fungsi GUI punya cadangan:** launcher tidak boleh mati hanya
karena tidak ada layar. Tanpa `DISPLAY`/`WAYLAND_DISPLAY` ia jatuh ke zenity,
lalu ke prompt stdin/stdout biasa.

---

## 8. Pengujian

| Jenis | Perintah | Cakupan |
|---|---|---|
| Uji parser | `python3 tests/test_c_parsers.py` | main.pak (biasa + XOR), ISO9660, ZIP, registry round-trip |
| Uji end-to-end | `python3 tests/test_c_launcher.py` | setup dari ZIP, verify, jalankan engine tiruan, jalur gagal OpenGL |
| Peringatan compiler | `make -C src CFLAGS="-O2 -Werror"` | wajib nol peringatan |
| Shell syntax | `bash -n build-deb.sh` | sintaks |
| Build | `./build-deb.sh` | paket terbentuk + checksum cocok |
| Integritas | `dpkg-deb -c release/*.deb` | memastikan **tidak ada** aset game terpaket |

Test sengaja memakai **ISO/CAB sintetis** yang dibuat di dalam test, bukan aset
game asli. Jadi suite bisa dijalankan di CI publik tanpa melanggar hak cipta.

---

## 9. Keputusan desain yang sudah final

Dicatat supaya tidak diusulkan ulang:

| Keputusan | Alasan |
|---|---|
| **Tanpa Wine/Proton** | Ini port native; Wine ditolak sejak awal. |
| **Aset tidak pernah dibundel** | Kewajiban legal; paket tanpa aset = distribusi aman. |
| **Stretch, bukan tambah lajur** | Aset reanimasi terkunci 800×600. Menambah lajur mustahil tanpa mengganti aset. |
| **Launcher C** | Tanpa startup interpreter; biner ~90 KB, bukan paket Python. |
| **50 lajur? tidak.** | Gameplay tetap 5 lajur sesuai desain asli. |
| **Biner engine dipin checksum** | Mencegah biner tak dikenal masuk rilis. |
| **Runtime hooking ditolak** | Engine statis, 0 simbol GL/SDL undefined — secara teknis mustahil. |
