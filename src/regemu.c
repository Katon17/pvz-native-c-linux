/*
 * regemu.c — baca/tulis registry.regemu milik engine.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Format (lihat RegEmu.cpp di upstream):
 *     "REGEMU" | u16 version | u32 jumlah_key
 *     per key:   u32 len, char name[len] (null-terminated), u32 jumlah_nilai
 *     per nilai: u32 len, char name[len], u32 tipe, u32 panjang_data, data
 *
 * Engine menyimpan mode layar di key PopCap sebagai nilai bernama ScreenMode
 * bertipe int (4 byte). Nilai 0 = windowed, selain itu fullscreen.
 */
#include "pvznative.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define REG_VERSION 1
#define TYPE_INT    4
#define APP_KEY     "SOFTWARE\\PopCap\\PlantsVsZombies"

char *registry_file(void)
{
    char *saves = dir_saves();
    char *path = path_join(saves, "registry.regemu");
    free(saves);
    return path;
}

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

typedef struct {
    const unsigned char *data;
    size_t len;
    size_t pos;
} Cursor;

static int cur_u32(Cursor *c, uint32_t *out)
{
    if (c->pos + 4 > c->len) return -1;
    *out = rd32(c->data + c->pos);
    c->pos += 4;
    return 0;
}

static int cur_str(Cursor *c, const unsigned char **out, size_t *outlen)
{
    uint32_t len;
    if (cur_u32(c, &len) != 0) return -1;
    if (c->pos + len > c->len) return -1;
    *out = c->data + c->pos;
    *outlen = len;
    c->pos += len;
    return 0;
}

/* Hasil pencarian dalam registry yang sudah dibaca. */
typedef struct {
    int found;
    int type;
    unsigned char payload[256];
    size_t payload_len;
} RegLookup;

static int reg_lookup(const unsigned char *data, size_t len, const char *key_name,
                      const char *value_name, RegLookup *out)
{
    memset(out, 0, sizeof *out);
    if (len < 10 || memcmp(data, "REGEMU", 6) != 0) return -1;
    if (((uint32_t)data[6] | ((uint32_t)data[7] << 8)) != REG_VERSION) return -1;

    Cursor c = { data, len, 8 };
    uint32_t num_keys;
    if (cur_u32(&c, &num_keys) != 0) return -1;
    if (num_keys > 100000) return -1;

    for (uint32_t k = 0; k < num_keys; k++) {
        const unsigned char *name = NULL;
        size_t name_len = 0;
        uint32_t num_values;
        if (cur_str(&c, &name, &name_len) != 0) return -1;
        if (cur_u32(&c, &num_values) != 0) return -1;
        if (num_values > 100000) return -1;

        /* Panjang yang tersimpan selalu termasuk NUL di ujung. */
        int key_match = name_len == strlen(key_name) + 1 &&
                        memcmp(name, key_name, strlen(key_name)) == 0;

        for (uint32_t v = 0; v < num_values; v++) {
            const unsigned char *vname = NULL;
            size_t vname_len = 0;
            uint32_t type, plen;
            if (cur_str(&c, &vname, &vname_len) != 0) return -1;
            if (cur_u32(&c, &type) != 0) return -1;
            if (cur_u32(&c, &plen) != 0) return -1;
            if (c.pos + plen > c.len) return -1;

            if (key_match && vname_len == strlen(value_name) + 1 &&
                memcmp(vname, value_name, strlen(value_name)) == 0) {
                out->found = 1;
                out->type = (int)type;
                out->payload_len = plen < sizeof out->payload ? plen : sizeof out->payload;
                memcpy(out->payload, c.data + c.pos, out->payload_len);
            }
            c.pos += plen;
        }
    }
    return 0;
}

int regemu_read_int(const char *path, const char *value_name, long *out)
{
    Buf buf;
    if (read_file(path, &buf) != 0) return -1;

    RegLookup found;
    int rc = -1;
    if (reg_lookup((const unsigned char *)buf.data, buf.len, APP_KEY, value_name, &found) == 0 &&
        found.found && found.type == TYPE_INT && found.payload_len == 4) {
        *out = (long)(int32_t)rd32(found.payload);
        rc = 0;
    }
    buf_free(&buf);
    return rc;
}

int regemu_write_int(const char *path, const char *value_name, long value)
{
    /* Tulis ulang seluruh registry, pertahankan key/nilai lain apa adanya.
     * Kalau file ada tapi rusak, mulai dari kosong (lebih baik daripada
     * membuat game gagal start karena file setengah jadi). */
    Buf old = {0};
    int have_old = read_file(path, &old) == 0 &&
                   old.len >= 10 && memcmp(old.data, "REGEMU", 6) == 0;

    Buf out;
    out.data = xmalloc(old.len + 4096 + strlen(value_name) + strlen(APP_KEY));
    size_t n = 0;

    memcpy(out.data, "REGEMU", 6); n = 6;
    out.data[n++] = (unsigned char)(REG_VERSION & 0xff);
    out.data[n++] = (unsigned char)((REG_VERSION >> 8) & 0xff);

    /* Kelompokkan: salin key lama satu per satu, sisipkan key PopCap. */
    size_t count_pos = n;
    n += 4;
    uint32_t num_keys_written = 0;
    int wrote_app_key = 0;

    if (have_old) {
        Cursor c = { (const unsigned char *)old.data, old.len, 8 };
        uint32_t num_keys = 0;
        if (cur_u32(&c, &num_keys) != 0) num_keys = 0;
        for (uint32_t k = 0; k < num_keys && c.pos < c.len; k++) {
            size_t key_start = c.pos;
            const unsigned char *name = NULL;
            size_t name_len = 0;
            uint32_t num_values = 0;
            if (cur_str(&c, &name, &name_len) != 0) break;
            if (cur_u32(&c, &num_values) != 0) break;

            int is_app_key = name_len == strlen(APP_KEY) + 1 &&
                             memcmp(name, APP_KEY, strlen(APP_KEY)) == 0;

            /* Lewati seluruh nilai key ini, catat posisi akhirnya. */
            int broken = 0;
            for (uint32_t v = 0; v < num_values; v++) {
                const unsigned char *vname = NULL;
                size_t vname_len = 0;
                uint32_t type, plen;
                if (cur_str(&c, &vname, &vname_len) != 0) { broken = 1; break; }
                if (cur_u32(&c, &type) != 0) { broken = 1; break; }
                if (cur_u32(&c, &plen) != 0) { broken = 1; break; }
                if (c.pos + plen > c.len) { broken = 1; break; }
                c.pos += plen;
            }
            if (broken) break;

            if (!is_app_key) {
                size_t chunk = c.pos - key_start;
                memcpy(out.data + n, old.data + key_start, chunk);
                n += chunk;
                num_keys_written++;
            } else {
                /* Salin nilai lama kecuali yang sedang kita ubah. */
                Cursor inner = { (const unsigned char *)old.data, old.len, key_start };
                const unsigned char *iname = NULL;
                size_t iname_len = 0;
                uint32_t ivalues = 0;
                cur_str(&inner, &iname, &iname_len);
                cur_u32(&inner, &ivalues);

                /* Nama key WAJIB disalin dulu; tanpanya rekaman key jadi
                 * rusak dan registry tidak bisa dibaca lagi. */
                out.data[n++] = (unsigned char)(iname_len & 0xff);
                out.data[n++] = (unsigned char)((iname_len >> 8) & 0xff);
                out.data[n++] = (unsigned char)((iname_len >> 16) & 0xff);
                out.data[n++] = (unsigned char)((iname_len >> 24) & 0xff);
                memcpy(out.data + n, iname, iname_len);
                n += iname_len;

                size_t count_pos_inner = n;
                n += 4;
                uint32_t written = 0;
                for (uint32_t v = 0; v < ivalues; v++) {
                    size_t before = inner.pos;
                    const unsigned char *vname = NULL;
                    size_t vname_len = 0;
                    uint32_t type, plen;
                    if (cur_str(&inner, &vname, &vname_len) != 0) break;
                    if (cur_u32(&inner, &type) != 0) break;
                    if (cur_u32(&inner, &plen) != 0) break;
                    if (inner.pos + plen > old.len) break;
                    int same = vname_len == strlen(value_name) + 1 &&
                               memcmp(vname, value_name, strlen(value_name)) == 0;
                    if (!same) {
                        size_t chunk = (inner.pos + plen) - before;
                        memcpy(out.data + n, old.data + before, chunk);
                        n += chunk;
                        written++;
                    }
                    inner.pos += plen;
                }
                /* Tambahkan nilai baru. */
                size_t vlen = strlen(value_name) + 1;
                out.data[n++] = (unsigned char)(vlen & 0xff);
                out.data[n++] = (unsigned char)((vlen >> 8) & 0xff);
                out.data[n++] = (unsigned char)((vlen >> 16) & 0xff);
                out.data[n++] = (unsigned char)((vlen >> 24) & 0xff);
                memcpy(out.data + n, value_name, vlen); n += vlen;
                out.data[n++] = TYPE_INT; out.data[n++] = 0; out.data[n++] = 0; out.data[n++] = 0;
                out.data[n++] = 4; out.data[n++] = 0; out.data[n++] = 0; out.data[n++] = 0;
                int32_t iv = (int32_t)value;
                memcpy(out.data + n, &iv, 4); n += 4;
                written++;

                /* Tulis jumlah nilai key PopCap. */
                out.data[count_pos_inner + 0] = (unsigned char)(written & 0xff);
                out.data[count_pos_inner + 1] = (unsigned char)((written >> 8) & 0xff);
                out.data[count_pos_inner + 2] = (unsigned char)((written >> 16) & 0xff);
                out.data[count_pos_inner + 3] = (unsigned char)((written >> 24) & 0xff);
                num_keys_written++;
                wrote_app_key = 1;
            }
        }
    }

    if (!wrote_app_key) {
        size_t klen = strlen(APP_KEY) + 1;
        out.data[n++] = (unsigned char)(klen & 0xff);
        out.data[n++] = (unsigned char)((klen >> 8) & 0xff);
        out.data[n++] = (unsigned char)((klen >> 16) & 0xff);
        out.data[n++] = (unsigned char)((klen >> 24) & 0xff);
        memcpy(out.data + n, APP_KEY, klen); n += klen;
        out.data[n++] = 1; out.data[n++] = 0; out.data[n++] = 0; out.data[n++] = 0;

        size_t vlen = strlen(value_name) + 1;
        out.data[n++] = (unsigned char)(vlen & 0xff);
        out.data[n++] = (unsigned char)((vlen >> 8) & 0xff);
        out.data[n++] = (unsigned char)((vlen >> 16) & 0xff);
        out.data[n++] = (unsigned char)((vlen >> 24) & 0xff);
        memcpy(out.data + n, value_name, vlen); n += vlen;
        out.data[n++] = TYPE_INT; out.data[n++] = 0; out.data[n++] = 0; out.data[n++] = 0;
        out.data[n++] = 4; out.data[n++] = 0; out.data[n++] = 0; out.data[n++] = 0;
        int32_t iv = (int32_t)value;
        memcpy(out.data + n, &iv, 4); n += 4;
        num_keys_written++;
    }

    out.data[count_pos + 0] = (unsigned char)(num_keys_written & 0xff);
    out.data[count_pos + 1] = (unsigned char)((num_keys_written >> 8) & 0xff);
    out.data[count_pos + 2] = (unsigned char)((num_keys_written >> 16) & 0xff);
    out.data[count_pos + 3] = (unsigned char)((num_keys_written >> 24) & 0xff);

    char *dir = dir_saves();
    mkdir_p(dir);
    free(dir);

    FILE *fp = fopen(path, "wb");
    if (!fp) { free(out.data); if (have_old) buf_free(&old); return -1; }
    size_t wrote = fwrite(out.data, 1, n, fp);
    fclose(fp);
    free(out.data);
    if (have_old) buf_free(&old);
    return wrote == n ? 0 : -1;
}

const char *regemu_screen_mode(const char *path, char out[32])
{
    long value = 0;
    if (regemu_read_int(path, "ScreenMode", &value) != 0) {
        snprintf(out, 32, "belum diatur");
    } else {
        snprintf(out, 32, "%s", value == 0 ? "windowed" : "fullscreen");
    }
    return out;
}
