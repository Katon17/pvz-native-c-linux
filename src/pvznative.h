/*
 * pvz-native-linux — Copyright (C) 2026 Katon Bagaskoro <cimong2356@gmail.com>
 * Licensed under GNU GPL-3.0-or-later. See LICENSE.
 *
 * pvznative.h — deklarasi bersama untuk launcher C.
 *
 * Launcher ini sengaja sempit: cari aset, ekstrak dari ISO/ZIP/folder/
 * installer, tulis preferensi, jalankan engine, dan terjemahkan kegagalan
 * engine menjadi pesan yang bisa ditindaklanjuti. Tidak ada logika game.
 */
#ifndef PVZNATIVE_H
#define PVZNATIVE_H

#include <stddef.h>
#include <stdio.h>

#define PVZ_APP_NAME "pvz-native"
#define PVZ_VERSION   "0.9.2"

#ifndef PVZ_ENGINE_DEFAULT
#define PVZ_ENGINE_DEFAULT "/usr/lib/" PVZ_APP_NAME "/engine/pvz-portable"
#endif

/* Ukuran file wajib untuk main.pak (lihat DESIGN di docs/ARCHITECTURE.md). */
#define PAK_MAGIC          0xBAC04AC0u
#define PAK_MAGIC_ON_DISK  (PAK_MAGIC ^ 0xF7F7F7F7u)   /* 0x4D37BD37 */
#define PAK_XOR_KEY        0xF7
#define PAK_FLAG_END       0x80

#define ISO_SECTOR         2048u
#define ZIP_LOCAL_SIG      0x04034b50u
#define ZIP_CENTRAL_SIG    0x02014b50u
#define ZIP_EOCD_SIG       0x06054b50u

/* ------------------------------------------------------------------ util.c */
typedef struct {
    char *data;
    size_t len;
} Buf;

char *xstrdup(const char *s);
char *pn_asprintf(const char *fmt, ...);
void *xmalloc(size_t n);
void *xcalloc(size_t n, size_t sz);
void *xrealloc(void *ptr, size_t n);
char *path_join(const char *a, const char *b);
char *path_join3(const char *a, const char *b, const char *c);
char *path_expand_home(const char *path);
int   file_exists(const char *path);
int   dir_exists(const char *path);
int   is_executable(const char *path);
int   mkdir_p(const char *path);
int   copy_file(const char *src, const char *dst);
int   copy_tree(const char *src, const char *dst);
int   remove_tree(const char *path);
void  human_size(long long bytes, char *out, size_t outlen);
int   str_ieq(const char *a, const char *b);
int   str_iends(const char *haystack, const char *needle);
int   str_istarts(const char *haystack, const char *needle);
const char *path_basename(const char *path);
char *str_lower(const char *s);

/* Path standar XDG. Semua hasil malloc dan wajib dibebaskan. */
char *dir_data(void);
char *dir_config(void);
char *dir_assets(void);
char *dir_saves(void);
char *dir_logs(void);
char *state_file(void);
char *registry_file(void);
char *widescreen_file(void);

/* state.conf sederhana: kunci=nilai, satu per baris. */
char *state_get(const char *key);
void  state_set(const char *key, const char *value);

/* sha256.c */
void sha256_file(const char *path, char out_hex[65]);
void sha256_buf(const unsigned char *data, size_t len, char out_hex[65]);

/* Cabut komentar & spasi di kedua ujung; mengubah in-place, return s. */
char *str_trim(char *s);

/* --------------------------------------------------------------- proses.c */
/* Jalankan program, tunggu sampai selesai. Return exit code, atau -1. */
int run_wait(char *const argv[]);
/* Jalankan dengan stdout+stderr diarahkan ke `logfile`. Return exit code. */
int run_wait_log(char *const argv[], const char *logfile);
/* Cari program di PATH. Return path malloc atau NULL. */
char *which(const char *name);

/* ------------------------------------------------------------------- hasi.c */
/* Baca seluruh file ke memori. Return 0 kalau sukses. */
int read_file(const char *path, Buf *out);
void buf_free(Buf *buf);

/* ------------------------------------------------------------------- pak.c */
typedef struct {
    char   *name;      /* sudah dinormalkan: '\\' -> '/', bukan lower-case */
    long    size;
    long long offset;  /* relatif terhadap data_start */
} PakEntry;

typedef struct {
    PakEntry *entries;
    size_t    count;
    long long data_start;
    int       xor;
} Pak;

/* Buka tabel isi main.pak. Return NULL kalau bukan pak valid (isi err). */
Pak  *pak_open_file(const char *path, char *err, size_t errlen);
void  pak_close(Pak *pak);
/* Index entri yang cocok persis (tanpa peduli besar/kecil) atau akhiran. */
long  pak_find(const Pak *pak, const char *suffix);
/* Baca isi satu entri (sudah didekode XOR). Return 0 kalau sukses. */
int   pak_read(const char *path, const Pak *pak, long index, Buf *out);
int   pak_has_all_required(const Pak *pak);
char *pak_detect_version(const char *pak_path);

/* ------------------------------------------------------------------- iso.c */
typedef struct {
    char *path;   /* path relatif, dipisah '/' */
    unsigned int lba;
    unsigned int size;
    int   is_dir;
} IsoEntry;

typedef struct {
    int               fd;
    long long         total_bytes;
    int               use_joliet;
    IsoEntry         *entries;
    size_t            count;
    size_t            cap;
    unsigned int     *walked;      /* LBA direktori yang sudah ditelusuri */
    size_t            walked_count;
    size_t            walked_cap;
} Iso;

Iso  *iso_open(const char *path, char *err, size_t errlen);
void  iso_close(Iso *iso);
long  iso_find_ci(const Iso *iso, const char *suffix);
/* Copy isi entri ke file tujuan. Return 0 kalau sukses. */
int   iso_extract_to(const Iso *iso, long index, const char *dest);
int   iso_is_file(const char *path);

/* ------------------------------------------------------------------- zip.c */
typedef struct {
    char  *name;
    long   csize;
    long   usize;
    long   local_offset;
    int    method;      /* 0 = stored, 8 = deflate */
} ZipEntry;

typedef struct {
    FILE *fp;
    ZipEntry *entries;
    size_t count;
} Zip;

Zip  *zip_open(const char *path, char *err, size_t errlen);
void  zip_close(Zip *zip);
long  zip_find_ci(const Zip *zip, const char *suffix);
/* Ekstrak satu entri ke file tujuan; entri direktori tidak dihitung. */
int   zip_extract_to(const Zip *zip, long index, const char *dest);

/* ---------------------------------------------------------------- assets.c */
typedef struct {
    char  source[4096];
    char  kind[16];        /* "iso" | "zip" | "dir" | "installer" */
    char  pak_rel[1024];   /* lokasi main.pak relatif terhadap source */
    char  prop_rel[1024];  /* lokasi folder properties/ relatif */
    long  pak_size;
    char  pak_sha256[65];
    char  version[32];
    char  warning[1024];
    int   has_warning;
} AssetSet;

typedef void (*ProgressFn)(const char *label, long long done, long long total,
                           void *user);

/* Semua return 0 kalau sukses, -1 kalau gagal (isi err). */
int assets_scan_auto(const char *path, AssetSet *out, char *err, size_t errlen);
int assets_scan_dir(const char *path, AssetSet *out, char *err, size_t errlen);
int assets_install(const AssetSet *set, const char *target, ProgressFn fn,
                   void *user, char *err, size_t errlen);
int assets_ready(void);
int assets_audit(const char *assets_dir, char *err, size_t errlen);
/* Keluarkan berkas properties/ dari dalam main.pak ke <target>/properties/. */
int assets_extract_properties(const char *pak_path, const char *target,
                              ProgressFn fn, void *user, char *err, size_t errlen);

/* ---------------------------------------------------------------- regemu.c */
typedef struct {
    int  has_key;
    long value;
} RegResult;

int  regemu_read_int(const char *path, const char *value_name, long *out);
int  regemu_write_int(const char *path, const char *value_name, long value);
const char *regemu_screen_mode(const char *path, char out[32]);

/* ------------------------------------------------------------------- gui.c */
/* Semua fungsi ini otomatis jatuh ke terminal kalau GTK tidak bisa dibuka. */
void gui_info(const char *title, const char *text);
void gui_error(const char *title, const char *text);
/* Return 1 kalau user memilih OK, 0 kalau Batal. */
int  gui_ask(const char *text, const char *ok, const char *cancel);
/* Return index pilihan, atau -1 kalau dibatalkan. */
int  gui_choose(const char *title, char *const options[], int count);
/* Return path malloc (wajib dibebaskan) atau NULL. */
char *gui_pick_file(const char *title, const char *filter_name,
                    const char *filter_pattern);
char *gui_pick_dir(const char *title);
/* Tahap progres. Begin membuat dialog (kalau GTK tersedia), Update mengubah
 * label + bar, End menutupnya. Semua aman dipanggil tanpa GUI. */
void gui_progress_begin(const char *title);
void gui_progress_update(const char *label, int percent);
void gui_progress_end(void);

/* ------------------------------------------------------------------ main.c */
int cmd_main(int argc, char **argv);

/* ----------------------------------------------------------------- setup.c */
int cmd_setup(int argc, char **argv);
int cmd_doctor(void);
int cmd_verify(void);
int cmd_uninstall(int remove_saves);
int cmd_inspect(const char *path);
void cmd_where(void);

/* -------------------------------------------------------------- settings.c */
int cmd_settings(int about_only);
int cmd_display(const char *mode);

#endif /* PVZNATIVE_H */
