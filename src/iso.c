/*
 * iso.c — pembaca ISO9660 minimal (level 1/2/3 + Joliet), tanpa tool luar.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Yang tidak didukung dan memang tidak dibutuhkan untuk kasus ini:
 * Rock Ridge, multi-extent (> 4 GiB), UDF. Referensi: ECMA-119.
 */
#include "pvznative.h"

#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int read_at(int fd, long long offset, void *buf, size_t len)
{
    if (lseek(fd, offset, SEEK_SET) < 0) return -1;
    size_t done = 0;
    while (done < len) {
        ssize_t n = read(fd, (char *)buf + done, len - done);
        if (n <= 0) return -1;
        done += (size_t)n;
    }
    return 0;
}

int iso_is_file(const char *path)
{
    unsigned char magic[5];
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    int ok = read_at(fd, 16LL * ISO_SECTOR + 1, magic, 5) == 0 &&
             memcmp(magic, "CD001", 5) == 0;
    close(fd);
    return ok;
}

/* ---------------------------------------------------------------- entries */
static void iso_add_entry(Iso *iso, const char *path, unsigned int lba,
                          unsigned int size, int is_dir)
{
    if (iso->count == iso->cap) {
        iso->cap = iso->cap ? iso->cap * 2 : 64;
        iso->entries = xrealloc(iso->entries, iso->cap * sizeof *iso->entries);
    }
    iso->entries[iso->count].path = xstrdup(path);
    iso->entries[iso->count].lba = lba;
    iso->entries[iso->count].size = size;
    iso->entries[iso->count].is_dir = is_dir;
    iso->count++;
}

/* Ubah satu directory record menjadi entri. `parent` boleh "" untuk root. */
static int iso_parse_record(Iso *iso, const unsigned char *rec,
                            const char *parent, IsoEntry *out)
{
    unsigned int name_len = rec[32];
    int is_dir = (rec[25] & 0x02) != 0;
    unsigned int lba = le32(rec + 2);
    unsigned int size = le32(rec + 10);
    const unsigned char *raw = rec + 33;

    char name[512];
    name[0] = '\0';

    if (name_len == 1 && (raw[0] == 0x00 || raw[0] == 0x01)) {
        /* "." dan ".." — dilewati. Kalau diproses, "." menunjuk ke dirinya
         * sendiri dan penelusuran tidak pernah selesai. */
        return 1;
    } else if (iso->use_joliet) {
        size_t n = 0;
        for (unsigned int i = 0; i + 1 < name_len && n + 1 < sizeof name; i += 2) {
            unsigned int ch = ((unsigned int)raw[i] << 8) | raw[i + 1];
            name[n++] = (ch < 0x80) ? (char)ch : '?';
        }
        name[n] = '\0';
    } else {
        size_t n = 0;
        for (unsigned int i = 0; i < name_len && n + 1 < sizeof name; i++)
            name[n++] = (char)raw[i];
        name[n] = '\0';
        char *semi = strchr(name, ';');     /* "FILE.TXT;1" */
        if (semi) *semi = '\0';
        /* ISO level 1 menambahkan titik penutup pada nama tanpa ekstensi. */
        size_t len = strlen(name);
        while (len > 0 && name[len - 1] == '.') name[--len] = '\0';
    }

    char *path;
    if (!name[0]) path = xstrdup(parent && *parent ? parent : "");
    else if (!parent || !*parent) path = xstrdup(name);
    else path = pn_asprintf("%s/%s", parent, name);

    free(out->path);
    out->path = path;
    out->lba = lba;
    out->size = size;
    out->is_dir = is_dir;
    return 0;
}

static int iso_already_walked(Iso *iso, unsigned int lba)
{
    for (size_t i = 0; i < iso->walked_count; i++)
        if (iso->walked[i] == lba) return 1;
    if (iso->walked_count == iso->walked_cap) {
        iso->walked_cap = iso->walked_cap ? iso->walked_cap * 2 : 32;
        iso->walked = realloc(iso->walked, iso->walked_cap * sizeof *iso->walked);
        if (!iso->walked) return 1;
    }
    iso->walked[iso->walked_count++] = lba;
    return 0;
}

/* Telusuri satu direktori; kedalaman dibatasi supaya ISO rusak tidak
 * membuat rekursi tak berujung. */
static void iso_walk_dir(Iso *iso, unsigned int lba, unsigned int size,
                         const char *parent, int depth)
{
    if (depth > 16 || size == 0) return;

    /* Direktori ISO tidak boleh lebih besar dari satu sektor pada praktiknya;
     * batasi supaya record cacat tidak membuat kita membaca megabyte. */
    if (size > 64 * 1024) size = 64 * 1024;
    unsigned char *buffer = xmalloc(size);
    if (read_at(iso->fd, (long long)lba * ISO_SECTOR, buffer, size) != 0) {
        free(buffer);
        return;
    }

    unsigned int offset = 0;
    while (offset < size) {
        unsigned int rec_len = buffer[offset];
        if (rec_len == 0) {
            /* Padding akhir sektor: lompat ke sektor berikutnya. Wajib
             * dipaksa maju minimal satu sektor, kalau tidak offset bisa
             * macet dan rekursi berputar selamanya. */
            unsigned int next = (offset / ISO_SECTOR + 1) * ISO_SECTOR;
            offset = next > offset ? next : offset + ISO_SECTOR;
            continue;
        }
        if (rec_len < 34) {
            /* Record cacat: lewati sektor ini daripada mengulang. */
            offset = (offset / ISO_SECTOR + 1) * ISO_SECTOR;
            continue;
        }
        if (offset + rec_len > size) break;

        IsoEntry entry = {0};
        int skip = iso_parse_record(iso, buffer + offset, parent, &entry);
        if (skip == 0 && entry.path && *entry.path) {
            iso_add_entry(iso, entry.path, entry.lba, entry.size, entry.is_dir);
            if (entry.is_dir && !iso_already_walked(iso, entry.lba))
                iso_walk_dir(iso, entry.lba, entry.size, entry.path, depth + 1);
        }
        free(entry.path);
        offset += rec_len;
    }
    free(buffer);
}

Iso *iso_open(const char *path, char *err, size_t errlen)
{
    if (err && errlen) err[0] = '\0';
    int fd = open(path, O_RDONLY);
    if (fd < 0) { if (err) snprintf(err, errlen, "tidak bisa membuka %.200s", path); return NULL; }

    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < 32 * 1024) {
        if (err) snprintf(err, errlen, "file terlalu kecil untuk ISO");
        close(fd);
        return NULL;
    }

    Iso *iso = xcalloc(1, sizeof *iso);
    iso->fd = fd;
    iso->total_bytes = st.st_size;

    unsigned char vd[ISO_SECTOR];
    unsigned char *root_rec = NULL;

    for (unsigned int lba = 16; lba < 16 + 32; lba++) {
        if (read_at(fd, (long long)lba * ISO_SECTOR, vd, ISO_SECTOR) != 0) break;
        if (memcmp(vd + 1, "CD001", 5) != 0) {
            /* Deskriptor berakhir lebih awal (image tidak lazim) — kalau PVD
             * sudah ketemu, lanjutkan saja daripada menolak image valid. */
            if (root_rec) break;
            if (err) snprintf(err, errlen, "signature 'CD001' tidak ditemukan");
            iso_close(iso);
            return NULL;
        }
        if (vd[0] == 1 && !root_rec) {
            root_rec = xmalloc(34);
            memcpy(root_rec, vd + 156, 34);
        } else if (vd[0] == 2 && !iso->use_joliet) {
            if (memcmp(vd + 88, "%/@", 3) == 0 || memcmp(vd + 88, "%/C", 3) == 0 ||
                memcmp(vd + 88, "%/E", 3) == 0) {
                iso->use_joliet = 1;
                free(root_rec);
                root_rec = xmalloc(34);
                memcpy(root_rec, vd + 156, 34);
            }
        } else if (vd[0] == 255) {
            break;
        }
    }

    if (!root_rec) {
        if (err) snprintf(err, errlen, "volume descriptor ISO9660 tidak ditemukan");
        iso_close(iso);
        return NULL;
    }

    /* Root dibaca langsung: nama rekamannya "\x00" (entri "."), sehingga
     * tidak boleh lewat iso_parse_record yang memang melewati entri itu. */
    IsoEntry root = {0};
    root.lba = le32(root_rec + 2);
    root.size = le32(root_rec + 10);
    root.is_dir = 1;
    free(root_rec);
    /* Root harus didaftarkan ke daftar "sudah ditelusuri" supaya "." di
     * dalamnya tidak membuat kita masuk lagi ke direktori yang sama. */
    iso_already_walked(iso, root.lba);
    iso_walk_dir(iso, root.lba, root.size, "", 0);
    free(root.path);
    return iso;
}

void iso_close(Iso *iso)
{
    if (!iso) return;
    if (iso->fd >= 0) close(iso->fd);
    for (size_t i = 0; i < iso->count; i++) free(iso->entries[i].path);
    free(iso->entries);
    free(iso->walked);
    free(iso);
}

long iso_find_ci(const Iso *iso, const char *suffix)
{
    if (!iso || !suffix) return -1;
    const char *needle = suffix;
    while (*needle == '/') needle++;

    /* Cocokkan akhiran path: "MAIN.PAK" harus ketemu walau di kedalaman
     * berapa pun, karena CD menaruhnya di direktori installer\. */
    for (size_t i = 0; i < iso->count; i++) {
        const char *name = iso->entries[i].path;
        size_t ln = strlen(needle), li = strlen(name);
        if (li == ln && str_ieq(name, needle)) return (long)i;
        if (li > ln && name[li - ln - 1] == '/' && str_ieq(name + li - ln, needle))
            return (long)i;
    }
    return -1;
}

int iso_extract_to(const Iso *iso, long index, const char *dest)
{
    if (!iso || index < 0 || (size_t)index >= iso->count) return -1;
    const IsoEntry *entry = &iso->entries[index];
    if (entry->is_dir) return -1;

    int out = open(dest, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) return -1;

    unsigned char buffer[1 << 16];
    unsigned int remaining = entry->size;
    long long offset = (long long)entry->lba * ISO_SECTOR;
    int rc = 0;

    while (remaining > 0) {
        size_t want = remaining < sizeof buffer ? remaining : sizeof buffer;
        if (read_at(iso->fd, offset, buffer, want) != 0) { rc = -1; break; }
        if (write(out, buffer, want) != (ssize_t)want) { rc = -1; break; }
        offset += (long long)want;
        remaining -= (unsigned int)want;
    }
    close(out);
    if (rc != 0) unlink(dest);
    return rc;
}

/* Ambil isi entri ke memori (dipakai untuk membaca main.pak langsung dari
 * ISO tanpa ekstrak dulu saat memeriksa versi). */
int iso_read_all(const Iso *iso, long index, Buf *out)
{
    out->data = NULL;
    out->len = 0;
    if (!iso || index < 0 || (size_t)index >= iso->count) return -1;
    const IsoEntry *entry = &iso->entries[index];
    if (entry->is_dir) return -1;

    out->data = xmalloc(entry->size + 1);
    if (read_at(iso->fd, (long long)entry->lba * ISO_SECTOR, out->data, entry->size) != 0) {
        buf_free(out);
        return -1;
    }
    out->len = entry->size;
    out->data[out->len] = '\0';
    return 0;
}
