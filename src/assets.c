/*
 * assets.c — deteksi, validasi, dan pemasangan aset Plants vs. Zombies.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Prinsip proyek ini, tidak boleh berubah:
 *   * Launcher TIDAK PERNAH mengunduh, membundel, atau mendistribusikan aset.
 *   * Semua aset berasal dari ISO / instalasi Steam / installer PopCap milik
 *     pengguna sendiri.
 *   * Aset disalin ke XDG data dir, tidak pernah masuk paket .deb.
 */
#include "pvznative.h"

#include <dirent.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* --------------------------------------------------------------- helpers */
static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
    if (!err || !errlen) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(err, errlen, fmt, ap);
    va_end(ap);
}

int assets_ready(void)
{
    char *assets = dir_assets();
    char *pak = path_join(assets, "main.pak");
    char *props = path_join(assets, "properties");
    int ok = file_exists(pak) && dir_exists(props);
    free(pak);
    free(props);
    free(assets);
    return ok;
}

static int looks_like_iso(const char *path) { return iso_is_file(path); }

static int looks_like_zip(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    unsigned char magic[4] = {0};
    size_t n = fread(magic, 1, 4, fp);
    fclose(fp);
    return n == 4 && magic[0] == 'P' && magic[1] == 'K' &&
           (magic[2] == 3 || magic[2] == 5 || magic[2] == 7);
}

static int looks_like_exe(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    unsigned char magic[2] = {0};
    size_t n = fread(magic, 1, 2, fp);
    fclose(fp);
    return n == 2 && magic[0] == 'M' && magic[1] == 'Z';
}

/* Cari direktori yang memuat main.pak, lalu periksa properties/ di sebelahnya. */
static int scan_dir_recursive(const char *root, int depth, AssetSet *out)
{
    char *pak = path_join(root, "main.pak");
    char *props = path_join(root, "properties");
    int found = 0;

    if (file_exists(pak) && dir_exists(props)) {
        snprintf(out->source, sizeof out->source, "%s", root);
        snprintf(out->kind, sizeof out->kind, "dir");
        snprintf(out->pak_rel, sizeof out->pak_rel, "%s", pak);
        snprintf(out->prop_rel, sizeof out->prop_rel, "%s", props);
        found = 1;
    }
    free(pak);
    free(props);
    if (found || depth > 3) return found;

    DIR *dir = opendir(root);
    if (!dir) return 0;
    struct dirent *item;
    while ((item = readdir(dir)) != NULL && !found) {
        if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0) continue;
        char *child = path_join(root, item->d_name);
        if (dir_exists(child)) found = scan_dir_recursive(child, depth + 1, out);
        free(child);
    }
    closedir(dir);
    return found;
}

/* -------------------------------------------------------------- jalur ZIP */
static int scan_zip(const char *path, AssetSet *out, char *err, size_t errlen)
{
    Zip *zip = zip_open(path, err, errlen);
    if (!zip) return -1;

    long pak_index = -1;
    for (size_t i = 0; i < zip->count; i++) {
        const char *name = zip->entries[i].name;
        const char *slash = strrchr(name, '/');
        const char *base = slash ? slash + 1 : name;
        if (!str_ieq(base, "main.pak")) continue;
        /* Utamakan pak besar; di dalam arsip bisa ada beberapa main.pak. */
        if (pak_index < 0 || zip->entries[i].usize > zip->entries[pak_index].usize)
            pak_index = (long)i;
    }
    if (pak_index < 0) {
        set_err(err, errlen, "arsip ZIP tidak memuat main.pak");
        zip_close(zip);
        return -1;
    }

    snprintf(out->source, sizeof out->source, "%s", path);
    snprintf(out->kind, sizeof out->kind, "zip");
    snprintf(out->pak_rel, sizeof out->pak_rel, "%s", zip->entries[pak_index].name);
    out->pak_size = zip->entries[pak_index].usize;

    /* properties/ harus satu direktori dengan main.pak. */
    const char *pak_name = zip->entries[pak_index].name;
    const char *slash = strrchr(pak_name, '/');
    size_t prefix_len = slash ? (size_t)(slash - pak_name) + 1 : 0;
    snprintf(out->prop_rel, sizeof out->prop_rel, "%.*sproperties", (int)prefix_len, pak_name);

    int has_props = 0;
    for (size_t i = 0; i < zip->count; i++)
        if (str_istarts(zip->entries[i].name, out->prop_rel)) { has_props = 1; break; }

    zip_close(zip);
    if (!has_props) {
        set_err(err, errlen, "arsip ZIP tidak memuat folder properties/ di samping main.pak");
        return -1;
    }
    return 0;
}

static int install_from_zip(const AssetSet *set, const char *target,
                            ProgressFn fn, void *user, char *err, size_t errlen)
{
    Zip *zip = zip_open(set->source, err, errlen);
    if (!zip) return -1;

    char *pak_dst = path_join(target, "main.pak");
    long pak_index = zip_find_ci(zip, set->pak_rel);
    if (pak_index < 0 || zip_extract_to(zip, pak_index, pak_dst) != 0) {
        set_err(err, errlen, "gagal mengekstrak main.pak dari ZIP");
        free(pak_dst);
        zip_close(zip);
        return -1;
    }
    free(pak_dst);
    if (fn) fn("main.pak selesai", 1, 1, user);

    size_t prefix_len = strlen(set->prop_rel);
    for (size_t i = 0; i < zip->count; i++) {
        const char *name = zip->entries[i].name;
        if (!str_istarts(name, set->prop_rel)) continue;
        if (strlen(name) <= prefix_len + 1) continue;

        const char *relative = name + prefix_len;
        while (*relative == '/') relative++;
        if (!*relative) continue;

        char *dest = path_join3(target, "properties", relative);
        char *parent = xstrdup(dest);
        char *slash = strrchr(parent, '/');
        if (slash) { *slash = '\0'; mkdir_p(parent); }
        free(parent);

        zip_extract_to(zip, (long)i, dest);
        free(dest);
        if (fn) fn("properties/", (long long)i, (long long)zip->count, user);
    }
    zip_close(zip);
    return 0;
}

/* -------------------------------------------------------------- jalur ISO */
static int scan_iso(const char *path, AssetSet *out, char *err, size_t errlen)
{
    Iso *iso = iso_open(path, err, errlen);
    if (!iso) return -1;

    long pak_index = -1;
    for (size_t i = 0; i < iso->count; i++) {
        const char *name = iso->entries[i].path;
        const char *slash = strrchr(name, '/');
        const char *base = slash ? slash + 1 : name;
        if (!str_ieq(base, "main.pak")) continue;
        if (pak_index < 0 || iso->entries[i].size > iso->entries[pak_index].size)
            pak_index = (long)i;
    }
    if (pak_index < 0) {
        set_err(err, errlen, "ISO tidak memuat main.pak");
        iso_close(iso);
        return -1;
    }

    snprintf(out->source, sizeof out->source, "%s", path);
    snprintf(out->kind, sizeof out->kind, "iso");
    snprintf(out->pak_rel, sizeof out->pak_rel, "%s", iso->entries[pak_index].path);
    out->pak_size = (long)iso->entries[pak_index].size;
    iso_close(iso);
    return 0;
}

static int install_from_iso(const AssetSet *set, const char *target,
                            ProgressFn fn, void *user, char *err, size_t errlen)
{
    Iso *iso = iso_open(set->source, err, errlen);
    if (!iso) return -1;

    long pak_index = -1;
    for (size_t i = 0; i < iso->count; i++)
        if (str_ieq(iso->entries[i].path, set->pak_rel)) { pak_index = (long)i; break; }

    char *pak_dst = path_join(target, "main.pak");
    if (pak_index < 0 || iso_extract_to(iso, pak_index, pak_dst) != 0) {
        set_err(err, errlen, "gagal menyalin main.pak dari ISO");
        free(pak_dst);
        iso_close(iso);
        return -1;
    }
    free(pak_dst);
    if (fn) fn("main.pak selesai", 1, 1, user);

    /* Salin semua berkas di bawah "properties/" — cocokkan tanpa peduli
     * besar/kecil karena ISO level 1 menyimpan nama dalam huruf besar. */
    int copied = 0;
    for (size_t i = 0; i < iso->count; i++) {
        if (iso->entries[i].is_dir) continue;
        const char *name = iso->entries[i].path;
        if (!str_istarts(name, "properties/")) continue;

        const char *relative = name + strlen("properties/");
        char *dest = path_join3(target, "properties", relative);
        char *parent = xstrdup(dest);
        char *slash = strrchr(parent, '/');
        if (slash) { *slash = '\0'; mkdir_p(parent); }
        free(parent);

        iso_extract_to(iso, (long)i, dest);
        free(dest);
        copied++;
        if (fn) fn("properties/", copied, (long long)iso->count, user);
    }

    iso_close(iso);
    if (copied == 0) {
        set_err(err, errlen, "ISO tidak berisi folder properties/ yang bisa disalin");
        return -1;
    }
    return 0;
}

/* --------------------------------------------------------- jalur installer */
/* Installer PopCap = PE yang memuat CAB. Dekode LZX/Quantum bukan urusan
 * proyek ini; cabextract menanganinya dan sudah jadi dependensi paket. */
static int scan_installer(const char *path, AssetSet *out, char *err, size_t errlen)
{
    char *cabextract = which("cabextract");
    if (!cabextract) {
        set_err(err, errlen,
                "installer .exe butuh 'cabextract'.\n\n"
                "Pasang dulu:  sudo apt install cabextract");
        return -1;
    }
    free(cabextract);

    /* Cek cepat: apakah ada signature MSCF (CAB) di dalam file? */
    FILE *fp = fopen(path, "rb");
    if (!fp) { set_err(err, errlen, "tidak bisa membaca installer"); return -1; }
    int has_cab = 0;
    unsigned char window[4];
    while (fread(window, 1, 4, fp) == 4) {
        if (window[0] == 'M' && window[1] == 'S' && window[2] == 'C' && window[3] == 'F') {
            has_cab = 1;
            break;
        }
        fseek(fp, -3, SEEK_CUR);
    }
    fclose(fp);

    if (!has_cab) {
        set_err(err, errlen,
                "file .exe ini bukan installer PopCap yang memuat main.pak.\n"
                "Coba jalankan installer-nya lewat Wine, atau pakai folder hasil instalasi.");
        return -1;
    }

    snprintf(out->source, sizeof out->source, "%s", path);
    snprintf(out->kind, sizeof out->kind, "installer");
    snprintf(out->pak_rel, sizeof out->pak_rel, "main.pak");
    return 0;
}

static int install_from_installer(const AssetSet *set, const char *target,
                                  ProgressFn fn, void *user, char *err, size_t errlen)
{
    char *cabextract = which("cabextract");
    if (!cabextract) {
        set_err(err, errlen, "cabextract tidak ditemukan");
        return -1;
    }

    char *pak_dst = path_join(target, "main.pak");
    char *args[] = { cabextract, "-q", "-F", "*main.pak", "-d", (char *)target,
                     (char *)set->source, NULL };
    if (fn) fn("Mengekstrak main.pak dari installer", 0, 1, user);
    int rc = run_wait(args);
    free(cabextract);

    if (rc != 0) {
        set_err(err, errlen,
                "cabextract gagal membaca installer (kode %d).\n"
                "Pastikan file .exe-nya utuh dan bukan versi terenkripsi.", rc);
        free(pak_dst);
        return -1;
    }
    if (!file_exists(pak_dst)) {
        set_err(err, errlen, "installer tidak memuat main.pak");
        free(pak_dst);
        return -1;
    }
    free(pak_dst);

    /* properties/ yang dikirim sebagai file longgar di installer
     * (mis. partner_logo.jpg yang dideklarasikan resources.xml). */
    char *args2[] = { "/bin/sh", "-c", NULL, NULL };
    char *cmd = pn_asprintf(
        "cd '%s' && cabextract -q -L -F '*properties/*' -d '.' '%s' >/dev/null 2>&1 || true",
        target, set->source);
    args2[2] = cmd;
    run_wait(args2);
    free(cmd);

    /* Selebihnya diambil dari dalam main.pak oleh assets_extract_properties. */
    if (fn) fn("Selesai", 1, 1, user);
    return 0;
}

/* --------------------------------------------------------------- properties */
/* resources.xml dan LawnStrings.txt tinggal DI DALAM main.pak. Mengeluarkannya
 * membuat struktur folder sama seperti instalasi biasa dan memudahkan --verify. */
int assets_extract_properties(const char *pak_path, const char *target,
                              ProgressFn fn, void *user, char *err, size_t errlen)
{
    Pak *pak = pak_open_file(pak_path, err, errlen);
    if (!pak) return -1;

    long long done = 0;
    for (size_t i = 0; i < pak->count; i++) {
        const char *name = pak->entries[i].name;
        if (!str_istarts(name, "properties/")) continue;

        const char *relative = name + strlen("properties/");
        char *dest = path_join3(target, "properties", relative);
        char *parent = xstrdup(dest);
        char *slash = strrchr(parent, '/');
        if (slash) { *slash = '\0'; mkdir_p(parent); }
        free(parent);

        Buf content;
        if (pak_read(pak_path, pak, (long)i, &content) == 0) {
            FILE *out = fopen(dest, "wb");
            if (out) {
                fwrite(content.data, 1, content.len, out);
                fclose(out);
            }
            buf_free(&content);
        }
        free(dest);
        if (fn && (++done % 10) == 0) fn("properties/", done, (long long)pak->count, user);
    }
    pak_close(pak);
    return 0;
}

/* --------------------------------------------------------------- pemindaian */
int assets_scan_auto(const char *path, AssetSet *out, char *err, size_t errlen)
{
    memset(out, 0, sizeof *out);
    if (!path || !*path) { set_err(err, errlen, "path kosong"); return -1; }

    if (dir_exists(path)) return assets_scan_dir(path, out, err, errlen);
    if (!file_exists(path)) {
        set_err(err, errlen, "file tidak ditemukan: %.300s", path);
        return -1;
    }
    if (looks_like_iso(path)) return scan_iso(path, out, err, errlen);
    if (looks_like_zip(path)) return scan_zip(path, out, err, errlen);
    if (looks_like_exe(path) || str_iends(path, ".exe"))
        return scan_installer(path, out, err, errlen);

    set_err(err, errlen,
            "jenis file tidak dikenali: %.200s\n\n"
            "Yang didukung: ISO, ZIP, folder berisi main.pak, atau installer .exe.",
            path_basename(path));
    return -1;
}

int assets_scan_dir(const char *path, AssetSet *out, char *err, size_t errlen)
{
    memset(out, 0, sizeof *out);
    if (!dir_exists(path)) {
        set_err(err, errlen, "folder tidak ditemukan: %.300s", path);
        return -1;
    }
    if (!scan_dir_recursive(path, 0, out)) {
        set_err(err, errlen,
                "folder ini tidak berisi main.pak beserta folder properties/.\n\n"
                "Kalau asetnya masih di dalam installer, ekstrak dulu atau pilih "
                "file .exe-nya langsung.");
        return -1;
    }

    Pak *pak = pak_open_file(out->pak_rel, err, errlen);
    if (!pak) return -1;
    if (!pak_has_all_required(pak)) {
        set_err(err, errlen,
                "main.pak hanya %.200s dan tidak memuat berkas wajib engine "
                "(mis. compiled/reanim/LoadBar_sprout.reanim.compiled).\n\n"
                "Ini ciri paket dari versi lain, bukan rilis PC 1.2.0.1073.",
                "");
        pak_close(pak);
        return -1;
    }
    pak_close(pak);

    sha256_file(out->pak_rel, out->pak_sha256);
    char *version = pak_detect_version(out->pak_rel);
    snprintf(out->version, sizeof out->version, "%s", version);
    free(version);
    return 0;
}

/* ---------------------------------------------------------------- install */
int assets_install(const AssetSet *set, const char *target, ProgressFn fn,
                   void *user, char *err, size_t errlen)
{
    if (mkdir_p(target) != 0) {
        set_err(err, errlen, "tidak bisa membuat folder %.300s", target);
        return -1;
    }

    int rc = -1;
    if (strcmp(set->kind, "dir") == 0) {
        char *pak_dst = path_join(target, "main.pak");
        if (fn) fn("Menyalin main.pak", 0, 1, user);
        rc = copy_file(set->pak_rel, pak_dst);
        free(pak_dst);
        if (rc != 0) { set_err(err, errlen, "gagal menyalin main.pak"); return -1; }

        char *props_dst = path_join(target, "properties");
        if (fn) fn("Menyalin properties/", 1, 2, user);
        rc = copy_tree(set->prop_rel, props_dst);
        free(props_dst);
        if (rc != 0) { set_err(err, errlen, "gagal menyalin folder properties/"); return -1; }
    } else if (strcmp(set->kind, "zip") == 0) {
        rc = install_from_zip(set, target, fn, user, err, errlen);
        if (rc != 0) return -1;
    } else if (strcmp(set->kind, "iso") == 0) {
        rc = install_from_iso(set, target, fn, user, err, errlen);
        if (rc != 0) return -1;
    } else if (strcmp(set->kind, "installer") == 0) {
        rc = install_from_installer(set, target, fn, user, err, errlen);
        if (rc != 0) return -1;
    } else {
        set_err(err, errlen, "jenis sumber tidak dikenal: %.50s", set->kind);
        return -1;
    }

    /* Semua jalur berakhir di sini: keluarkan properties/ dari main.pak. */
    char *pak_path = path_join(target, "main.pak");
    if (fn) fn("Mengekstrak properties/", 0, 1, user);
    assets_extract_properties(pak_path, target, fn, user, err, errlen);

    Pak *pak = pak_open_file(pak_path, err, errlen);
    if (!pak) { free(pak_path); return -1; }
    int ok = pak_has_all_required(pak);
    pak_close(pak);
    free(pak_path);

    if (!ok) {
        set_err(err, errlen, "main.pak hasil ekstraksi tidak lengkap");
        return -1;
    }
    return 0;
}

/* Periksa ulang aset terpasang: main.pak ada, wajib lengkap, properties/ ada. */
int assets_audit(const char *assets_dir, char *err, size_t errlen)
{
    char *pak_path = path_join(assets_dir, "main.pak");
    char *props = path_join(assets_dir, "properties");
    int ok = 1;

    if (!file_exists(pak_path)) {
        set_err(err, errlen, "main.pak tidak ada di %.300s", assets_dir);
        ok = 0;
    } else if (!dir_exists(props)) {
        set_err(err, errlen, "folder properties/ tidak ada di %.300s", assets_dir);
        ok = 0;
    } else {
        Pak *pak = pak_open_file(pak_path, err, errlen);
        if (!pak) ok = 0;
        else {
            if (!pak_has_all_required(pak)) {
                set_err(err, errlen,
                        "main.pak tidak memuat berkas wajib engine "
                        "(compiled/reanim/LoadBar_sprout.reanim.compiled).");
                ok = 0;
            }
            pak_close(pak);
        }
    }
    free(pak_path);
    free(props);
    return ok ? 0 : -1;
}
