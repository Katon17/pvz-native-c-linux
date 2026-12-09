/*
 * pak.c — pembaca tabel isi main.pak PopCap.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Format (setelah XOR 0xF7):
 *     u32 magic = 0xBAC04AC0
 *     u32 version = 0
 *     berulang: u8 flags, u8 name_width, char name[name_width],
 *               i32 size, i64 filetime
 *
 * Dump mentah dari CD menyimpan seluruh byte dengan XOR 0xF7, sehingga magic
 * di disk terbaca 0x4D37BD37. Keduanya diterima.
 */
#include "pvznative.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static uint32_t rd_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int32_t rd_i32(const unsigned char *p) { return (int32_t)rd_u32(p); }

static void unxor(unsigned char *data, size_t len)
{
    for (size_t i = 0; i < len; i++) data[i] ^= PAK_XOR_KEY;
}

Pak *pak_open_file(const char *path, char *err, size_t errlen)
{
    if (err && errlen) err[0] = '\0';
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        if (err) snprintf(err, errlen, "tidak bisa membuka %.200s", path);
        return NULL;
    }

    /* Baca tabel ke memori. Tabel 3.195 entri ~ 200 KB; batas 32 MiB sudah
     * sangat longgar dan mencegah loop tak berujung pada file rusak. */
    unsigned char *head = xmalloc(32u << 20);
    size_t got = fread(head, 1, 32u << 20, fp);
    fclose(fp);

    if (got < 8) {
        if (err) snprintf(err, errlen, "file terlalu kecil");
        free(head);
        return NULL;
    }

    uint32_t magic = rd_u32(head);
    int xor = 0;
    if (magic == PAK_MAGIC_ON_DISK) xor = 1;
    else if (magic != PAK_MAGIC) {
        if (err) snprintf(err, errlen, "bukan main.pak PvZ (magic 0x%08X)", magic);
        free(head);
        return NULL;
    }

    if (xor) unxor(head, got);
    if (rd_u32(head + 4) != 0) {
        if (err) snprintf(err, errlen, "versi main.pak tidak didukung");
        free(head);
        return NULL;
    }

    Pak *pak = xcalloc(1, sizeof *pak);
    pak->xor = xor;
    size_t cap = 1024;
    pak->entries = xcalloc(cap, sizeof *pak->entries);
    long long running = 0;
    size_t pos = 8;

    while (pos + 2 <= got) {
        unsigned char flags = head[pos];
        if (flags & PAK_FLAG_END) { pos++; break; }
        pos++;
        if (pos >= got) break;

        unsigned int name_width = head[pos++];
        if (pos + name_width + 12 > got) {
            if (err) snprintf(err, errlen, "tabel terpotong pada posisi %zu", pos);
            pak_close(pak);
            free(head);
            return NULL;
        }

        char *name = xmalloc(name_width + 1);
        memcpy(name, head + pos, name_width);
        name[name_width] = '\0';
        pos += name_width;

        int32_t size = rd_i32(head + pos);
        pos += 4;
        pos += 8; /* filetime */

        if (size < 0) {
            if (err) snprintf(err, errlen, "ukuran negatif untuk entri %.100s", name);
            free(name);
            pak_close(pak);
            free(head);
            return NULL;
        }

        for (char *p = name; *p; p++) if (*p == '\\') *p = '/';

        if (pak->count == cap) {
            cap *= 2;
            pak->entries = realloc(pak->entries, cap * sizeof *pak->entries);
            if (!pak->entries) { free(name); free(head); pak_close(pak); return NULL; }
        }
        pak->entries[pak->count].name = name;
        pak->entries[pak->count].size = size;
        pak->entries[pak->count].offset = running;
        pak->count++;
        running += size;
    }

    pak->data_start = (long long)pos;
    free(head);
    return pak;
}

void pak_close(Pak *pak)
{
    if (!pak) return;
    for (size_t i = 0; i < pak->count; i++) free(pak->entries[i].name);
    free(pak->entries);
    free(pak);
}

long pak_find(const Pak *pak, const char *suffix)
{
    if (!pak || !suffix) return -1;
    const char *needle = suffix;
    while (*needle == '/') needle++;

    for (size_t i = 0; i < pak->count; i++) {
        if (str_ieq(pak->entries[i].name, needle)) return (long)i;
    }
    for (size_t i = 0; i < pak->count; i++) {
        const char *name = pak->entries[i].name;
        size_t ln = strlen(needle), li = strlen(name);
        if (li > ln && name[li - ln - 1] == '/' && str_ieq(name + li - ln, needle))
            return (long)i;
    }
    return -1;
}

int pak_read(const char *path, const Pak *pak, long index, Buf *out)
{
    out->data = NULL;
    out->len = 0;
    if (!pak || index < 0 || (size_t)index >= pak->count) return -1;

    const PakEntry *entry = &pak->entries[index];
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    if (fseek(fp, pak->data_start + entry->offset, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }
    out->data = xmalloc((size_t)entry->size + 1);
    out->len = fread(out->data, 1, (size_t)entry->size, fp);
    fclose(fp);
    out->data[out->len] = '\0';
    if (pak->xor) unxor((unsigned char *)out->data, out->len);
    return out->len == (size_t)entry->size ? 0 : -1;
}

/* File wajib agar engine bisa boot. Pak dari build lain lolos pemeriksaan
 * gambar tetapi gagal di sini dengan "missing resource". */
static const char *const REQUIRED[] = {
    "properties/resources.xml",
    "properties/LawnStrings.txt",
    "reanim/LoadBar_sprout.reanim",
    "compiled/reanim/LoadBar_sprout.reanim.compiled",
};

static int pak_has(const Pak *pak, const char *needle)
{
    if (pak_find(pak, needle) >= 0) return 1;
    /* Sebagian build membuang prefix folder: cocokkan basename saja. */
    const char *base = strrchr(needle, '/');
    base = base ? base + 1 : needle;
    for (size_t i = 0; i < pak->count; i++) {
        const char *name = pak->entries[i].name;
        const char *slash = strrchr(name, '/');
        if (str_ieq(slash ? slash + 1 : name, base)) return 1;
    }
    return 0;
}

int pak_has_all_required(const Pak *pak)
{
    for (size_t i = 0; i < sizeof REQUIRED / sizeof *REQUIRED; i++)
        if (!pak_has(pak, REQUIRED[i])) return 0;
    return 1;
}

char *pak_detect_version(const char *pak_path)
{
    char err[256];
    Pak *pak = pak_open_file(pak_path, err, sizeof err);
    if (!pak) return xstrdup("unknown");

    char *version = xstrdup("unknown");
    long index = pak_find(pak, "properties/LawnStrings.txt");
    if (index >= 0) {
        Buf text;
        if (pak_read(pak_path, pak, index, &text) == 0) {
            /* Heuristik upstream: pada 1.2.0.1073 template CRAZY_DAVE_1700
             * menyisakan "0" setelah {SELL_PRICE}; 1.2.0.1096 tidak. */
            const char *pos = text.data;
            while ((pos = strstr(pos, "CRAZY_DAVE_1700")) != NULL) {
                const char *line_start = pos;
                while (line_start > text.data && line_start[-1] != '\n') line_start--;
                if (*line_start == '[') {
                    const char *end = pos;
                    while (*end && *end != '[') end++;
                    char *block = xmalloc((size_t)(end - pos) + 1);
                    memcpy(block, pos, (size_t)(end - pos));
                    block[end - pos] = '\0';
                    /* Buang spasi supaya "{SELL_PRICE} 0" ikut terdeteksi. */
                    char *clean = xmalloc(strlen(block) + 1);
                    size_t n = 0;
                    for (char *p = block; *p; p++) if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') clean[n++] = *p;
                    clean[n] = '\0';
                    free(block);
                    if (strstr(clean, "{SELL_PRICE}0")) { free(version); version = xstrdup("1.2.0.1073"); }
                    else if (strstr(clean, "{SELL_PRICE}")) { free(version); version = xstrdup("1.2.0.1096?"); }
                    free(clean);
                    break;
                }
                pos++;
            }
            buf_free(&text);
        }
    }
    pak_close(pak);
    return version;
}
