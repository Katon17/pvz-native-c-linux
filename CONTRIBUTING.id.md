# Kontribusi — pvz-native-linux-c

🇬🇧 English: [CONTRIBUTING.md](CONTRIBUTING.md)

Terima kasih sudah mau ikut. Proyek ini kecil dan sengaja dibuat sederhana, jadi
aturannya juga sedikit — tapi ada beberapa yang tidak bisa ditawar.

## Yang tidak bisa ditawar

### 1. Jangan pernah melampirkan aset game

Jangan kirim `main.pak`, isi `properties/`, `LawnStrings.txt`, gambar, suara,
font, atau apa pun dari game. Itu milik Electronic Arts, bukan milik proyek ini.
Pull request atau issue yang memuatnya akan langsung ditutup.

Kalau kamu butuh data untuk menguji sesuatu, buat data sintetis seperti yang
sudah ada di `tests/`:

```bash
python3 tests/test_c_parsers.py     # menulis main.pak sintetis sendiri
```

### 2. Launcher tetap C, tanpa interpreter

`src/` harus tetap bisa dibangun jadi satu biner C. Jangan menambah dependensi
Python, Node, atau runtime lain ke launcher atau ke paket. Python hanya boleh
menggerakkan test di `tests/`.

CI menegakkannya: kalau `src/` menyebut `python3`, build gagal.

### 3. Jangan menambah dependensi runtime tanpa alasan kuat

Paket ini sengaja bergantung pada pustaka yang sudah ada di hampir semua desktop
Linux (GTK 3, SDL2, libpng16, libopenmpt, zlib). Setiap dependensi baru harus
punya alasan yang jelas di diskusi dulu, karena biayanya ditanggung pengguna:
satu paket hilang = game tidak mau jalan.

### 4. Engine tidak boleh menautkan `libjpeg` dinamis

Itu penyebab rilis 0.7.0 gagal dibuka dengan `libjpeg.so.62`. `build-deb.sh`
punya daftar putih dependensi dan akan menghentikan build kalau dilanggar.
Jangan melonggarkan daftar itu tanpa mendiskusikannya dulu.

## Alur kerja

```bash
git clone https://github.com/Katon17/pvz-native-linux-c.git
cd pvz-native-linux-c

sudo apt install build-essential pkg-config libgtk-3-dev zlib1g-dev
make -C src CFLAGS="-O2 -Werror"      # peringatan = error, wajib bersih

PVZ_NATIVE_NO_GUI=1 python3 tests/test_c_parsers.py
PVZ_NATIVE_NO_GUI=1 python3 tests/test_c_launcher.py
bash -n build-deb.sh && bash -n scripts/release.sh
```

Kalau kamu mengubah patch engine, bangun ulang engine-nya juga — panduannya di
[docs/BUILDING.id.md](docs/BUILDING.id.md) — lalu perbarui `ENGINE_SHA256` di
`build-deb.sh` **pada commit yang sama** dengan biner barunya. Kalau tidak, CI
akan menolak paket.

## Gaya commit

Satu baris ringkas, Bahasa Indonesia atau Inggris sama-sama boleh, lalu badan
pesan kalau perlu. Contoh yang mencerminkan riwayat proyek ini:

```
launcher: baca ISO dengan nama berkas huruf kecil
engine: panel Cheats jadi dialog modal
fix: jangan hapus nama key saat menulis registry
docs: jelaskan kewajiban GPL di PROTECTION.id
```

Awalan yang dipakai: `launcher:`, `engine:`, `packaging:`, `docs:`, `fix:`,
`test:`, `ci:`.

Kalau commit-mu memperbaiki bug yang dilaporkan, sebutkan gejalanya di badan
pesan — bukan cuma penyebabnya. Riwayat proyek ini jadi lebih berguna karena
setiap perbaikan mencatat apa yang dilihat pengguna.

## Checklist sebelum mengirim PR

- [ ] `make -C src CFLAGS="-O2 -Werror"` bersih tanpa peringatan.
- [ ] Kedua skrip test lulus.
- [ ] `bash -n build-deb.sh && bash -n scripts/release.sh` tanpa galat.
- [ ] Tidak ada aset game, biner, atau `*.o` ikut ter-commit.
- [ ] Kalau mengubah perilaku atau tampilan, `CHANGELOG.md` diperbarui.
- [ ] Kalau mengubah engine, `patches/widescreen.patch` dan `ENGINE_SHA256`
      diperbarui bersamaan.
- [ ] Dokumentasi EN **dan** ID diperbarui — jangan hanya salah satu.

## Melaporkan bug

Sertakan:

1. Distro dan versinya (`lsb_release -a`).
2. Keluaran `pvz-native --doctor`.
3. Log terakhir dari `~/.local/share/pvz-native/logs/`.
4. Apa yang kamu harapkan vs apa yang terjadi.
5. Tangkapan layar kalau soal tampilan — tapi lihat aturan di bawah.

**Untuk tangkapan layar:** hanya tangkapan gameplay asli yang diterima. Jangan
kirim karya seni, isi `main.pak`, atau berkas aset. Tangkapan layar yang masuk
akan diberi disclaimer EA seperti yang sudah ada di README.

## Soal bantuan AI

Proyek ini terbuka soal bantuan AI — baca
[AUTHORS/ai-assistance.id.md](AUTHORS/ai-assistance.id.md). Kalau kamu memakai
model AI untuk menyiapkan PR, tidak masalah. Yang penting: kamu sudah menjalankan
kodenya, kamu paham apa yang diubah, dan kamu bisa mempertanggungjawabkannya.
Dua regresi di changelog (0.8.1, 0.8.2) berasal dari kode yang tampak benar tapi
salah tentang cara kerja framework — keduanya ketahuan hanya karena dijalankan.

## Lisensi kontribusi

Dengan mengirim PR, kamu setuju kontribusimu dilisensikan **GPL-3.0-or-later**,
sama seperti sisa proyek ini. Kamu tetap memegang hak cipta atas bagian yang kamu
tulis, dan kreditnya akan dicantumkan.
