/*
 * util.c — path XDG, helper string, dan operasi file.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 */
#define _GNU_SOURCE
#include "pvznative.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* --------------------------------------------------------------- memory */
void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) {
        fprintf(stderr, PVZ_APP_NAME ": kehabisan memori\n");
        exit(1);
    }
    return p;
}

void *xcalloc(size_t n, size_t sz)
{
    void *p = calloc(n ? n : 1, sz ? sz : 1);
    if (!p) {
        fprintf(stderr, PVZ_APP_NAME ": kehabisan memori\n");
        exit(1);
    }
    return p;
}

void *xrealloc(void *ptr, size_t n)
{
    void *p = realloc(ptr, n ? n : 1);
    if (!p) {
        fprintf(stderr, PVZ_APP_NAME ": kehabisan memori\n");
        exit(1);
    }
    return p;
}

char *xstrdup(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);
    memcpy(p, s, n);
    return p;
}

char *pn_asprintf(const char *fmt, ...)
{
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) { va_end(ap2); return xstrdup(""); }
    char *out = xmalloc((size_t)n + 1);
    vsnprintf(out, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return out;
}

/* ----------------------------------------------------------------- path */
char *path_join(const char *a, const char *b)
{
    if (!a || !*a) return xstrdup(b ? b : "");
    if (!b || !*b) return xstrdup(a);
    if (b[0] == '/') return xstrdup(b);
    size_t la = strlen(a), lb = strlen(b);
    int need_sep = a[la - 1] != '/';
    char *out = xmalloc(la + lb + 2);
    memcpy(out, a, la);
    size_t n = la;
    if (need_sep) out[n++] = '/';
    memcpy(out + n, b, lb + 1);
    return out;
}

char *path_join3(const char *a, const char *b, const char *c)
{
    char *first = path_join(a, b);
    char *second = path_join(first, c);
    free(first);
    return second;
}

const char *path_basename(const char *path)
{
    if (!path) return "";
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

char *path_expand_home(const char *path)
{
    if (!path) return NULL;
    if (path[0] != '~') return xstrdup(path);
    const char *home = getenv("HOME");
    if (!home) home = "";
    if (path[1] == '\0') return xstrdup(home);
    if (path[1] == '/') return pn_asprintf("%s%s", home, path + 1);
    return xstrdup(path);
}

static char *xdg_dir(const char *env, const char *fallback)
{
    const char *value = getenv(env);
    if (value && *value) return path_join(value, PVZ_APP_NAME);
    const char *home = getenv("HOME");
    if (!home || !*home) home = "/tmp";
    char *base = path_join(home, fallback);
    char *full = path_join(base, PVZ_APP_NAME);
    free(base);
    return full;
}

char *dir_data(void)     { return xdg_dir("XDG_DATA_HOME", ".local/share"); }
char *dir_config(void)   { return xdg_dir("XDG_CONFIG_HOME", ".config"); }

/* Pembantu: gabungkan dir_data()/dir_config() dengan nama anak tanpa
 * membocorkan string antara. */
static char *subdir_of(char *(*base)(void), const char *child)
{
    char *root = base();
    char *full = path_join(root, child);
    free(root);
    return full;
}

char *dir_assets(void)   { return subdir_of(dir_data, "assets"); }
char *dir_saves(void)    { return subdir_of(dir_data, "saves"); }
char *dir_logs(void)     { return subdir_of(dir_data, "logs"); }
char *state_file(void)   { return subdir_of(dir_config, "state.conf"); }
char *widescreen_file(void) { return subdir_of(dir_config, "widescreen"); }

/* ----------------------------------------------------------- state.conf */
/* Format: "kunci=nilai" per baris. Jauh lebih ringan daripada JSON dan
 * tidak butuh parser; nilai tidak boleh mengandung newline. */
char *state_get(const char *key)
{
    char *path = state_file();
    FILE *fp = fopen(path, "r");
    free(path);
    if (!fp) return NULL;

    char line[8192];
    char *result = NULL;
    size_t klen = strlen(key);
    while (fgets(line, sizeof line, fp)) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (strncmp(line, key, klen) != 0 || line[klen] != '=') continue;
        result = xstrdup(line + klen + 1);
        break;
    }
    fclose(fp);
    return result;
}

void state_set(const char *key, const char *value)
{
    char *path = state_file();
    char *dir = dir_config();
    mkdir_p(dir);
    free(dir);

    /* Baca semua baris dulu, ganti yang cocok, tulis ulang. */
    char **lines = NULL;
    size_t count = 0, cap = 0;
    FILE *fp = fopen(path, "r");
    if (fp) {
        char line[8192];
        while (fgets(line, sizeof line, fp)) {
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            if (!*line) continue;
            if (count == cap) { cap = cap ? cap * 2 : 16; lines = realloc(lines, cap * sizeof *lines); }
            lines[count++] = xstrdup(line);
        }
        fclose(fp);
    }

    size_t klen = strlen(key);
    int replaced = 0;
    FILE *out = fopen(path, "w");
    if (!out) { free(path); return; }
    for (size_t i = 0; i < count; i++) {
        if (!replaced && strncmp(lines[i], key, klen) == 0 && lines[i][klen] == '=') {
            if (value) fprintf(out, "%s=%s\n", key, value);
            replaced = 1;
        } else {
            fprintf(out, "%s\n", lines[i]);
        }
        free(lines[i]);
    }
    if (!replaced && value) fprintf(out, "%s=%s\n", key, value);
    fclose(out);
    free(lines);
    free(path);
}

/* ---------------------------------------------------------------- string */
char *str_trim(char *s)
{
    if (!s) return s;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    char *end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' ||
                       end[-1] == '\n' || end[-1] == '\r')) end--;
    *end = '\0';
    return s;
}

int str_ieq(const char *a, const char *b)
{
    if (!a || !b) return 0;
    while (*a && *b) {
        char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (ca != cb) return 0;
        a++; b++;
    }
    return *a == *b;
}

int str_iends(const char *haystack, const char *needle)
{
    if (!haystack || !needle) return 0;
    size_t lh = strlen(haystack), ln = strlen(needle);
    if (ln > lh) return 0;
    return str_ieq(haystack + (lh - ln), needle);
}

int str_istarts(const char *haystack, const char *needle)
{
    if (!haystack || !needle) return 0;
    size_t ln = strlen(needle);
    if (strlen(haystack) < ln) return 0;
    for (size_t i = 0; i < ln; i++) {
        char ca = haystack[i], cb = needle[i];
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + 32);
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + 32);
        if (ca != cb) return 0;
    }
    return 1;
}

char *str_lower(const char *s)
{
    char *out = xstrdup(s);
    for (char *p = out; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    return out;
}

void human_size(long long bytes, char *out, size_t outlen)
{
    static const char *units[] = {"B", "KiB", "MiB", "GiB"};
    double value = (double)bytes;
    int unit = 0;
    while (value >= 1024.0 && unit < 3) { value /= 1024.0; unit++; }
    if (unit == 0) snprintf(out, outlen, "%lld B", bytes);
    else snprintf(out, outlen, "%.1f %s", value, units[unit]);
}

/* ------------------------------------------------------------------ file */
int file_exists(const char *path)
{
    struct stat st;
    return path && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

int dir_exists(const char *path)
{
    struct stat st;
    return path && stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int is_executable(const char *path)
{
    return path && access(path, X_OK) == 0 && file_exists(path);
}

int mkdir_p(const char *path)
{
    if (!path || !*path) return -1;
    char *copy = xstrdup(path);
    for (char *p = copy + 1; *p; p++) {
        if (*p != '/') continue;
        *p = '\0';
        if (mkdir(copy, 0755) != 0 && errno != EEXIST) { free(copy); return -1; }
        *p = '/';
    }
    int rc = mkdir(copy, 0755);
    free(copy);
    return (rc == 0 || errno == EEXIST) ? 0 : -1;
}

int copy_file(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in) return -1;
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return -1; }

    char buf[1 << 20];
    size_t n;
    int rc = 0;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { rc = -1; break; }
    }
    if (ferror(in)) rc = -1;
    fclose(in);
    if (fclose(out) != 0) rc = -1;
    if (rc != 0) unlink(dst);
    return rc;
}

int copy_tree(const char *src, const char *dst)
{
    DIR *dir = opendir(src);
    if (!dir) return -1;
    if (mkdir_p(dst) != 0) { closedir(dir); return -1; }

    struct dirent *item;
    int rc = 0;
    while ((item = readdir(dir)) != NULL) {
        if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0) continue;
        char *from = path_join(src, item->d_name);
        char *to = path_join(dst, item->d_name);
        if (dir_exists(from)) rc = copy_tree(from, to);
        else if (file_exists(from)) rc = copy_file(from, to);
        free(from);
        free(to);
        if (rc != 0) break;
    }
    closedir(dir);
    return rc;
}

int remove_tree(const char *path)
{
    if (dir_exists(path)) {
        DIR *dir = opendir(path);
        if (!dir) return -1;
        struct dirent *item;
        while ((item = readdir(dir)) != NULL) {
            if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0) continue;
            char *child = path_join(path, item->d_name);
            remove_tree(child);
            free(child);
        }
        closedir(dir);
        return rmdir(path);
    }
    if (file_exists(path)) return unlink(path);
    return 0;
}

/* ------------------------------------------------------------ file baca */
int read_file(const char *path, Buf *out)
{
    out->data = NULL;
    out->len = 0;
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return -1; }
    long size = ftell(fp);
    if (size < 0) { fclose(fp); return -1; }
    rewind(fp);
    out->data = xmalloc((size_t)size + 1);
    out->len = fread(out->data, 1, (size_t)size, fp);
    out->data[out->len] = '\0';
    fclose(fp);
    return 0;
}

void buf_free(Buf *buf)
{
    if (!buf) return;
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
}
