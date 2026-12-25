# PvZ Native — Sunlight & Moonlight Preview 0.4 allmaps1

Paket eksperimen terpisah; bukan pengganti rilis Skin Animation 0.9.3. Menambahkan cahaya hangat pada siang, kolam dan atap, serta sinar bulan biru pada malam, kabut dan boss. Zen greenhouse dan Tree of Wisdom mendapat cahaya hangat lembut; Mushroom Garden dan Zombiquarium cahaya biru lembut. Empat area khusus ini tidak memakai proyeksi bayangan, karena perspektifnya berbeda. Background yang tidak dikenal tidak diubah.

Bayangan tanaman dan zombie merupakan proyeksi sederhana yang mengikuti frame body animasi, bukan shadow mapping fisik; zombie di air dan boss tidak diberi proyeksi. Posisi bayangan pada atap, kolam, attachment, kabut dan jenis objek khusus belum dipastikan. Tidak ada blur bayangan atau partikel. Tampilan siang mempertahankan rumus shadow3; salinan DEB 0.3-shadow3 disimpan untuk rollback.

## Instalasi

Tutup game dan backup save. Di Ubuntu 24.04 atau sistem x86_64 kompatibel (glibc >= 2.38), dari folder unduhan:

```bash
sudo apt install ./pvz-native-sunlight_0.9.4_amd64.deb
```

Paket meng-upgrade Sunlight Preview lama dan menggunakan profil uji yang sama, terpisah dari 0.9.3 dan save aslinya. Aset game asli disediakan pengguna. Jalankan **PvZ Native - Sunlight Preview** dari menu. Untuk mematikan semua efek, tutup game dan jalankan:

```bash
PVZ_SUNLIGHT_PREVIEW=0 /opt/pvz-native-sunlight-preview/bin/pvz-skin-animation-preview
```

Jalankan kembali dari menu untuk ON. Sakelar belum ada dalam menu game. Untuk rollback, simpan DEB shadow3, lalu gunakan `sudo apt install ./pvz-native-sunlight-preview_0.3-shadow3_amd64.deb` dan setujui downgrade jika diminta.

## Pengujian dan batasan

Engine dibangun di Ubuntu 24.04; shader divalidasi GLSL ES 1.00 dan 1.20 dan delapan warna tema dirender secara sintetis pada Mesa llvmpipe. Sepuluh profil background dan isolasi profil diuji. Tidak tersedia aset game asli sehingga gameplay nyata, semua mode, posisi bayangan, tampilan UI/kabut, transisi dan kinerja ThinkPad X270 belum diuji. Jika terjadi artefak atau lambat, matikan efek dan laporkan peta/screenshot. Kompatibilitas distro lain tidak dijamin.

`sunlight-preview.patch` berlaku pada source lab8 SHA256 `d9474b0345ff51400db9fb53888b964a25d0f552113428b7e6dc6a629e431431`. `bundled-default9.patch` membuat skin default ON bagi profil baru. `build-preview-deb.sh` membutuhkan binary engine dan launcher yang disediakan serta mengunduh DEB 0.9.3 setelah memeriksa checksum. Lisensi skin disertakan; kode shader ini bukan salinan glsl-godrays.

## Perbaikan tata letak Credits (allmaps2)

Pada menu utama, Skin, Tentang, dan Cheats ditempatkan dalam satu baris; tombol Credits setelah tamat diperkecil di bawahnya. `credits-layout-fix.patch` diterapkan setelah patch sumber lab8 dan `bundled-default9.patch`. Tes geometri memeriksa area klik dan jarak tombol, tetapi tampilan font serta klik pada game nyata masih memerlukan verifikasi.
