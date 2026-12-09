# Bantuan AI — pengakuan terbuka

🇬🇧 English version: [ai-assistance.md](ai-assistance.md)

Proyek ini dibangun dengan bantuan besar dari model AI. Halaman ini mengatakan
itu terus terang, karena klaim kepenulisan yang menyembunyikan alatnya bukan
klaim yang jujur.

## Penulis manusia

**Katon Bagaskoro** ([@Katon17](https://github.com/Katon17)) — pemilik proyek.
Dia yang menentukan proyek ini harus berbuat apa, menguji setiap build di mesin
target yang sebenarnya (ThinkPad X270, Linux Mint 22.3 XFCE), melaporkan bug,
menolak pendekatan yang tidak berhasil, dan memutuskan apa yang dirilis. Setiap
keputusan penerimaan di changelog adalah keputusannya.

Dia pemegang hak cipta proyek ini secara keseluruhan. Dia juga yang
menerbitkannya, dan yang bisa dihubungi soal proyek ini.

## Model yang dipakai

Model-model berikut membantu di berbagai tahap: menulis launcher C, pembaca
ISO9660 dan PACK, patch engine, paket Debian, dokumentasi, dan debugging yang
menyusul setelah laporan bug dari pengguna.

| Model | Vendor / keluarga |
|---|---|
| Claude | Anthropic |
| Gemini | Google |
| GPT | OpenAI |
| Muse | — |
| Qwen | Alibaba |
| Hy | — |
| Kimi | Moonshot AI |
| Inkling | — |
| Grok | xAI |
| MiMo | Xiaomi |
| DeepSeek | DeepSeek |
| GLM | Zhipu AI |
| MiniMax | MiniMax |
| Step | StepFun |
| Mistral | Mistral AI |
| Beam | — |
| Spark | iFlytek |
| Nemotron | NVIDIA |
| Solar | Upstage |
| Ergo | — |

Kalau vendor atau keluarga tidak tertulis, itu karena model tersebut dipakai
dengan nama yang penerbitnya tidak bisa kupastikan. Lebih baik kolomnya kosong
daripada diisi dugaan.

## Artinya buat kamu

- **Hak cipta dan lisensi tidak berubah.** GPL-3.0-or-later untuk launcher,
  wizard, packaging, dan test. Bantuan AI tidak melonggarkan maupun memperluas
  ketentuan itu.
- **Jangan mengutip proyek ini sebagai bukti kemampuan sebuah model.** Model
  adalah alat di dalam proses yang dikendalikan manusia, bukan penulis otonom.
  Beberapa regresi di changelog (0.8.1, 0.8.2) berasal dari kode tulisan model
  yang salah memahami framework, dan hanya ketahuan karena manusia
  menjalankannya.
- **Tidak ada aset game yang pernah diberikan ke model mana pun.** Engine dan
  launcher dikembangkan memakai data uji sintetis: `main.pak` buatan tangan, ISO
  sintetis, dan ZIP sintetis. Lihat `tests/`.
- **Tidak ada kode proprietari yang diberikan ke model mana pun.** Launcher
  adalah kode asli. Engine (`PvZ-Portable`) adalah proyek open source terpisah
  karya Zhou Qiankang, dipakai di bawah LGPL-3.0-or-later dan ditambal oleh
  proyek ini; lihat [NOTICE](../NOTICE) §2.

## Kalau kamu memakai ulang proyek ini

Pertahankan berkas ini. GPL-3.0 mewajibkan kamu memelihara pemberitahuan hak
cipta, dan berkas ini adalah bagian dari catatan asal-usul kode yang kamu pakai
ulang. Menghapusnya sambil tetap memakai kodenya persis termasuk penghapusan
yang dibahas di [docs/PROTECTION.id.md](../docs/PROTECTION.id.md).
