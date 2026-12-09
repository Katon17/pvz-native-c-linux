/*
 * zip.c — pembaca ZIP minimal (stored + deflate) memakai zlib.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Hanya yang dibutuhkan untuk mengambil main.pak dan properties/ dari arsip
 * hasil unduhan. Tidak mendukung ZIP64, enkripsi, atau multi-disk.
 */
#include "pvznative.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static uint16_t le16(const unsigned char *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t le32z(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

Zip *zip_open(const char *path, char *err, size_t errlen)
{
    if (err && errlen) err[0] = '\0';
    FILE *fp = fopen(path, "rb");
    if (!fp) { if (err) snprintf(err, errlen, "tidak bisa membuka %.200s", path); return NULL; }

    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long size = ftell(fp);
    if (size < 22) {
        if (err) snprintf(err, errlen, "file terlalu kecil untuk ZIP");
        fclose(fp);
        return NULL;
    }

    /* EOCD ada di 22 byte terakhir ditambah komentar maksimum 65535. */
    long tail_len = size < 65557 ? size : 65557;
    unsigned char *tail = xmalloc((size_t)tail_len);
    fseek(fp, size - tail_len, SEEK_SET);
    if (fread(tail, 1, (size_t)tail_len, fp) != (size_t)tail_len) {
        free(tail); fclose(fp);
        if (err) snprintf(err, errlen, "gagal membaca akhir file");
        return NULL;
    }

    long eocd = -1;
    for (long i = tail_len - 22; i >= 0; i--) {
        if (le32z(tail + i) == ZIP_EOCD_SIG) { eocd = i; break; }
    }
    if (eocd < 0) {
        free(tail); fclose(fp);
        if (err) snprintf(err, errlen, "bukan arsip ZIP (EOCD tidak ditemukan)");
        return NULL;
    }

    uint16_t total = le16(tail + eocd + 10);
    uint32_t cd_offset = le32z(tail + eocd + 16);
    free(tail);

    if (cd_offset == 0xFFFFFFFFu || total == 0xFFFFu) {
        fclose(fp);
        if (err) snprintf(err, errlen, "ZIP64 tidak didukung; ekstrak dulu lalu pakai mode folder");
        return NULL;
    }

    Zip *zip = xcalloc(1, sizeof *zip);
    zip->fp = fp;
    zip->entries = xcalloc(total ? total : 1, sizeof *zip->entries);

    if (fseek(fp, (long)cd_offset, SEEK_SET) != 0) {
        zip_close(zip);
        if (err) snprintf(err, errlen, "central directory tidak terbaca");
        return NULL;
    }

    for (uint16_t i = 0; i < total; i++) {
        unsigned char rec[46];
        if (fread(rec, 1, 46, fp) != 46) {
            if (err) snprintf(err, errlen, "central directory terpotong");
            zip_close(zip);
            return NULL;
        }
        if (le32z(rec) != ZIP_CENTRAL_SIG) {
            if (err) snprintf(err, errlen, "central directory rusak");
            zip_close(zip);
            return NULL;
        }

        uint16_t name_len = le16(rec + 28);
        uint16_t extra_len = le16(rec + 30);
        uint16_t comment_len = le16(rec + 32);

        char *name = xmalloc((size_t)name_len + 1);
        if (name_len && fread(name, 1, name_len, fp) != name_len) {
            free(name);
            if (err) snprintf(err, errlen, "central directory terpotong");
            zip_close(zip);
            return NULL;
        }
        name[name_len] = '\0';
        fseek(fp, (long)extra_len + comment_len, SEEK_CUR);

        zip->entries[i].name = name;
        zip->entries[i].method = le16(rec + 10);
        zip->entries[i].csize = (long)le32z(rec + 20);
        zip->entries[i].usize = (long)le32z(rec + 24);
        zip->entries[i].local_offset = (long)le32z(rec + 42);
        zip->count++;
    }

    if (zip->count == 0) {
        zip_close(zip);
        if (err) snprintf(err, errlen, "central directory kosong");
        return NULL;
    }
    return zip;
}

void zip_close(Zip *zip)
{
    if (!zip) return;
    for (size_t i = 0; i < zip->count; i++) free(zip->entries[i].name);
    free(zip->entries);
    if (zip->fp) fclose(zip->fp);
    free(zip);
}

long zip_find_ci(const Zip *zip, const char *suffix)
{
    if (!zip || !suffix) return -1;
    const char *needle = suffix;
    while (*needle == '/') needle++;
    for (size_t i = 0; i < zip->count; i++) {
        const char *name = zip->entries[i].name;
        size_t ln = strlen(needle), li = strlen(name);
        if (str_ieq(name, needle)) return (long)i;
        if (li > ln && name[li - ln - 1] == '/' && str_ieq(name + li - ln, needle))
            return (long)i;
    }
    return -1;
}

int zip_extract_to(const Zip *zip, long index, const char *dest)
{
    if (!zip || index < 0 || (size_t)index >= zip->count) return -1;
    const ZipEntry *entry = &zip->entries[index];
    if (entry->name[strlen(entry->name) - 1] == '/') return -1;

    FILE *fp = zip->fp;
    if (fseek(fp, entry->local_offset, SEEK_SET) != 0) return -1;

    unsigned char header[30];
    if (fread(header, 1, 30, fp) != 30) return -1;
    if (le32z(header) != ZIP_LOCAL_SIG) return -1;

    uint16_t name_len = le16(header + 26);
    uint16_t extra_len = le16(header + 28);
    fseek(fp, (long)name_len + extra_len, SEEK_CUR);

    unsigned char *compressed = xmalloc((size_t)entry->csize + 1);
    if (entry->csize > 0 && fread(compressed, 1, (size_t)entry->csize, fp) != (size_t)entry->csize) {
        free(compressed);
        return -1;
    }

    int rc = 0;
    if (entry->method == 0) {
        FILE *out = fopen(dest, "wb");
        if (!out) { free(compressed); return -1; }
        if (entry->csize > 0 && fwrite(compressed, 1, (size_t)entry->csize, out) != (size_t)entry->csize)
            rc = -1;
        fclose(out);
    } else if (entry->method == 8) {
        unsigned char *plain = xmalloc((size_t)entry->usize + 1);
        z_stream zs;
        memset(&zs, 0, sizeof zs);
        if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) {
            free(plain); free(compressed);
            return -1;
        }
        zs.next_in = compressed;
        zs.avail_in = (uInt)entry->csize;
        zs.next_out = plain;
        zs.avail_out = (uInt)entry->usize;

        int zr = inflate(&zs, Z_FINISH);
        inflateEnd(&zs);
        if (zr != Z_STREAM_END && zr != Z_OK) rc = -1;

        if (rc == 0) {
            FILE *out = fopen(dest, "wb");
            if (!out) rc = -1;
            else {
                if (fwrite(plain, 1, (size_t)entry->usize, out) != (size_t)entry->usize) rc = -1;
                fclose(out);
            }
        }
        free(plain);
    } else {
        rc = -1;   /* metode kompresi lain tidak didukung */
    }

    free(compressed);
    if (rc != 0) unlink(dest);
    return rc;
}
