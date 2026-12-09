/*
 * main.c — titik masuk launcher pvz-native.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Tugasnya sengaja kecil: pastikan aset ada, temukan engine, jalankan, lalu
 * terjemahkan kegagalan engine menjadi pesan yang bisa ditindaklanjuti.
 *
 * Catatan penting: engine PvZ-Portable keluar dengan kode 0 walaupun gagal
 * fatal (mis. tidak bisa membuat konteks OpenGL). Karena itu kode keluar saja
 * tidak cukup — log ikut diperiksa, kalau tidak pengguna hanya melihat
 * "tidak terjadi apa-apa".
 */
#define _GNU_SOURCE
#include "pvznative.h"

#include <libgen.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static const char *HELP_TEXT =
    "Pakai: " PVZ_APP_NAME " [OPSI]\n"
    "\n"
    "Tanpa opsi        Jalankan game (wizard aset kalau perlu)\n"
    "  --setup         Ulangi wizard aset: [--iso FILE | --exe FILE | --from-dir DIR]\n"
    "                  [--yes] [--force]\n"
    "  --inspect FILE  Periksa ISO/ZIP/folder/.exe tanpa memasang apa pun\n"
    "  --settings      Buka jendela Pengaturan (tanpa terminal)\n"
    "  --about         Buka dialog Tentang\n"
    "  --display MODE  Mode layar: fullscreen | windowed | show\n"
    "  --wide          Isi seluruh layar (stretch, tanpa batang hitam)\n"
    "  --no-wide       Kembali ke rasio 4:3 asli (letterbox)\n"
    "  --verify        Validasi ulang aset terpasang\n"
    "  --doctor        Diagnosa lingkungan, aset, dan driver grafis\n"
    "  --where         Tampilkan lokasi berkas dan folder\n"
    "  --debug         Jalankan dengan log engine tampil di terminal\n"
    "  --uninstall     Hapus aset (save game tetap aman)\n"
    "  --version       Tampilkan versi\n"
    "  --help          Tampilkan bantuan ini\n";

/* --------------------------------------------------------------- engine */
static char *resolve_engine(void)
{
    const char *env = getenv("PVZ_ENGINE");
    if (env && is_executable(env)) return xstrdup(env);

    /* Tebak di sebelah biner sendiri (pemakaian dari source tree). */
    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) {
        exe[n] = '\0';
        char *dir = xstrdup(exe);
        char *parent = path_join(dirname(dir), "..");
        char *candidate = path_join3(parent, "lib/" PVZ_APP_NAME "/engine", "pvz-portable");
        int ok = is_executable(candidate);
        free(candidate);
        free(parent);
        free(dir);
        if (ok) {
            char *dir2 = xstrdup(exe);
            char *parent2 = path_join(dirname(dir2), "..");
            char *result = path_join3(parent2, "lib/" PVZ_APP_NAME "/engine", "pvz-portable");
            free(parent2);
            free(dir2);
            return result;
        }
    }

    if (is_executable(PVZ_ENGINE_DEFAULT)) return xstrdup(PVZ_ENGINE_DEFAULT);

    const char *local = "/usr/local/lib/" PVZ_APP_NAME "/engine/pvz-portable";
    if (is_executable(local)) return xstrdup(local);

    return which("pvz-portable");
}

static int read_widescreen_flag(void)
{
    const char *env = getenv("PVZ_WIDESCREEN");
    if (env) return *env && strcmp(env, "0") != 0;

    char *conf = widescreen_file();
    Buf buf = {0};
    int enabled = read_file(conf, &buf) == 0 && buf.data[0] == '1';
    buf_free(&buf);
    free(conf);
    return enabled;
}

static void write_widescreen_flag(int enabled)
{
    char *conf = widescreen_file();
    char *dir = dir_config();
    mkdir_p(dir);
    free(dir);
    FILE *fp = fopen(conf, "w");
    if (fp) {
        fputs(enabled ? "1" : "0", fp);
        fclose(fp);
    }
    free(conf);
}

/* Cek log engine untuk pola kegagalan yang dikenal. Return pesan atau NULL. */
static char *diagnose_log(const char *logfile)
{
    Buf log = {0};
    if (read_file(logfile, &log) != 0) return NULL;

    char *reason = NULL;
    if (strstr(log.data, "Failed to create any OpenGL context")) {
        reason = xstrdup(
            "Driver OpenGL tidak bisa membuat konteks.\n\n"
            "Langkah yang biasanya menyelesaikan:\n"
            "  1. sudo apt install libgl1-mesa-dri mesa-utils\n"
            "  2. Pastikan tidak ada variabel seperti MESA_GL_VERSION_OVERRIDE\n"
            "  3. Coba: LIBGL_ALWAYS_SOFTWARE=1 " PVZ_APP_NAME "\n"
            "  4. Kalau lewat SSH/remote, jalankan di sesi desktop lokal");
    } else if (strstr(log.data, "Failed to load image")) {
        reason = xstrdup(
            "Ada berkas aset gambar yang tidak ditemukan atau korup.\n\n"
            "Jalankan: " PVZ_APP_NAME " --verify\n"
            "lalu " PVZ_APP_NAME " --setup --force");
    } else if (strstr(log.data, "missing resource")) {
        reason = xstrdup(
            "main.pak tidak memuat berkas yang dibutuhkan engine.\n\n"
            "Aset kemungkinan berasal dari versi lain (bukan PC 1.2.0.1073).\n"
            "Pasang ulang dengan: " PVZ_APP_NAME " --setup --force");
    } else if (strstr(log.data, "Invalid command line parameter")) {
        reason = xstrdup(
            "Argumen launcher diteruskan ke engine dan ditolak engine.\n"
            "Ini bug launcher; jalankan '" PVZ_APP_NAME " --doctor' dan laporkan.");
    } else if (strstr(log.data, "FATAL")) {
        reason = xstrdup("Engine berhenti karena error fatal.");
    }

    buf_free(&log);
    return reason;
}

static const char *signal_name(int sig)
{
    switch (sig) {
        case 4:  return "SIGILL (instruksi ilegal — CPU/driver tidak cocok)";
        case 6:  return "SIGABRT (program membatalkan diri)";
        case 7:  return "SIGBUS (akses memori tidak valid)";
        case 8:  return "SIGFPE (kesalahan aritmetika)";
        case 9:  return "SIGKILL (proses dihentikan paksa)";
        case 11: return "SIGSEGV (segmentation fault)";
        case 13: return "SIGPIPE";
        case 15: return "SIGTERM (dihentikan)";
        default: return "sinyal tidak dikenal";
    }
}

static char *build_log_path(void)
{
    char *logs = dir_logs();
    mkdir_p(logs);
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    char stamp[32];
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tm_now);
    char *name = pn_asprintf("run-%s.log", stamp);
    char *full = path_join(logs, name);
    free(name);
    free(logs);
    return full;
}

static int run_game(char **extra, int extra_count)
{
    char *engine = resolve_engine();
    if (!engine) {
        gui_error("Engine tidak ditemukan",
                  "Binary engine PvZ-Portable tidak ada di:\n" PVZ_ENGINE_DEFAULT
                  "\n\nPaket mungkin rusak. Coba:\n"
                  "sudo apt install --reinstall " PVZ_APP_NAME);
        return 1;
    }

    char *assets = dir_assets();
    char *saves = dir_saves();
    mkdir_p(saves);

    char *resdir = path_join(assets, "");
    char *savedir = path_join(saves, "");

    /* PVZ_WIDESCREEN hanya dibaca engine hasil patch; engine bawaan
     * mengabaikannya dengan aman. */
    if (read_widescreen_flag()) setenv("PVZ_WIDESCREEN", "1", 1);
    else unsetenv("PVZ_WIDESCREEN");

    int debug = getenv("PVZ_NATIVE_DEBUG") != NULL;
    char *logfile = build_log_path();

    /* Susun argv: engine, argumen pengguna, lalu -resdir/-savedir PALING
     * AKHIR supaya launcher yang menang kalau pengguna ikut menyebutnya. */
    size_t total = (size_t)extra_count + 8;
    char **args = xcalloc(total, sizeof *args);
    int n = 0;
    args[n++] = engine;
    for (int i = 0; i < extra_count; i++) args[n++] = extra[i];
    args[n++] = (char *)"-resdir";
    args[n++] = resdir;
    args[n++] = (char *)"-savedir";
    args[n++] = savedir;
    args[n] = NULL;

    int status;
    if (debug) {
        status = run_wait(args);
    } else {
        status = run_wait_log(args, logfile);
    }

    int crash_signal = status > 128 ? status - 128 : 0;
    char *reason = debug ? NULL : diagnose_log(logfile);

    if (!reason && crash_signal != 0) {
        char buf[512];
        snprintf(buf, sizeof buf,
                 "Game crash: %s.\n\n"
                 "Ini biasanya masalah driver grafis atau aset yang tidak lengkap.",
                 signal_name(crash_signal));
        reason = xstrdup(buf);
    }

    int failed = (reason != NULL) || (status != 0 && status != 130);
    if (failed) {
        char detail[1024] = "";
        Buf log = {0};
        if (read_file(logfile, &log) == 0 && log.len > 0) {
            /* Ambil 6 baris terakhir yang bukan INFO supaya pengguna tidak
             * perlu membuka berkas log hanya untuk melihat sebabnya. */
            char *lines[6] = {0};
            int count = 0;
            char *save = NULL;
            for (char *line = strtok_r(log.data, "\n", &save); line;
                 line = strtok_r(NULL, "\n", &save)) {
                if (strncmp(line, "INFO:", 5) == 0) continue;
                if (count == 6) {
                    for (int i = 0; i < 5; i++) lines[i] = lines[i + 1];
                    count = 5;
                }
                lines[count++] = line;
            }
            for (int i = 0; i < count; i++)
                snprintf(detail + strlen(detail), sizeof detail - strlen(detail),
                         "%s\n", lines[i]);
            buf_free(&log);
        } else if (status != 0 && !reason) {
            snprintf(detail, sizeof detail, "Game berhenti dengan kode %d.\n", status);
        }

        char *message;
        if (reason && *detail) {
            message = pn_asprintf("%s\n\n--- log terakhir ---\n%s\nLog lengkap: %s\n"
                                  "Diagnosa: " PVZ_APP_NAME " --doctor",
                                  reason, detail, logfile);
        } else if (reason) {
            message = pn_asprintf("%s\n\nLog lengkap: %s\nDiagnosa: " PVZ_APP_NAME " --doctor",
                                  reason, logfile);
        } else {
            message = pn_asprintf("Game berhenti dengan kode %d.\n\nLog: %s\n"
                                  "Diagnosa: " PVZ_APP_NAME " --doctor",
                                  status, logfile);
        }

        gui_error("Plants vs. Zombies gagal dijalankan", message);
        free(message);
        free(reason);
        free(args);
        free(logfile);
        free(resdir);
        free(savedir);
        free(engine);
        free(assets);
        free(saves);
        return 1;
    }

    /* Berjalan normal: log tidak perlu disimpan. */
    unlink(logfile);
    free(reason);
    free(args);
    free(logfile);
    free(resdir);
    free(savedir);
    free(engine);
    free(assets);
    free(saves);
    return 0;
}

/* ------------------------------------------------------------------ main */
int cmd_main(int argc, char **argv)
{
    char **passthrough = xcalloc((size_t)argc + 1, sizeof *passthrough);
    int pass_count = 0;
    int wide_change = -1;

    for (int i = 0; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            fputs(HELP_TEXT, stdout);
            free(passthrough);
            return 0;
        }
        if (strcmp(arg, "--version") == 0) {
            printf(PVZ_APP_NAME " " PVZ_VERSION "\n");
            free(passthrough);
            return 0;
        }
        if (strcmp(arg, "--where") == 0) { cmd_where(); free(passthrough); return 0; }
        if (strcmp(arg, "--doctor") == 0) { int r = cmd_doctor(); free(passthrough); return r; }
        if (strcmp(arg, "--verify") == 0) { int r = cmd_verify(); free(passthrough); return r; }
        if (strcmp(arg, "--uninstall") == 0) {
            int r = cmd_uninstall(i + 1 < argc && strcmp(argv[i + 1], "--purge-saves") == 0);
            free(passthrough);
            return r;
        }
        if (strcmp(arg, "--settings") == 0 || strcmp(arg, "--pengaturan") == 0) {
            int r = cmd_settings(0);
            free(passthrough);
            return r;
        }
        if (strcmp(arg, "--about") == 0 || strcmp(arg, "--tentang") == 0) {
            int r = cmd_settings(1);
            free(passthrough);
            return r;
        }
        if (strcmp(arg, "--setup") == 0) {
            int r = cmd_setup(argc - i - 1, argv + i + 1);
            free(passthrough);
            return r;
        }
        if (strcmp(arg, "--inspect") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, PVZ_APP_NAME ": --inspect butuh path berkas\n");
                free(passthrough);
                return 2;
            }
            int r = cmd_inspect(argv[i + 1]);
            free(passthrough);
            return r;
        }
        if (strcmp(arg, "--display") == 0) {
            int r = cmd_display(i + 1 < argc ? argv[i + 1] : "show");
            free(passthrough);
            return r;
        }
        if (strcmp(arg, "--debug") == 0 || strcmp(arg, "--keep-log") == 0) {
            setenv("PVZ_NATIVE_DEBUG", "1", 1);
            continue;
        }
        if (strcmp(arg, "--wide") == 0 || strcmp(arg, "--widescreen") == 0) {
            wide_change = 1;
            setenv("PVZ_WIDESCREEN", "1", 1);
            continue;
        }
        if (strcmp(arg, "--no-wide") == 0 || strcmp(arg, "--no-widescreen") == 0) {
            wide_change = 0;
            setenv("PVZ_WIDESCREEN", "0", 1);
            continue;
        }
        if (strcmp(arg, "--") == 0) {
            for (int j = i + 1; j < argc; j++) passthrough[pass_count++] = argv[j];
            break;
        }
        if (arg[0] == '-' && arg[1] == '-') {
            fprintf(stderr, PVZ_APP_NAME ": opsi tidak dikenal: %s\n"
                            "Jalankan \"" PVZ_APP_NAME " --help\" untuk daftar opsi.\n", arg);
            free(passthrough);
            return 2;
        }
        passthrough[pass_count++] = argv[i];
    }

    /* Simpan preferensi kalau diubah lewat flag. */
    if (wide_change >= 0) write_widescreen_flag(wide_change);

    /* Aset belum ada: jalankan wizard dulu. */
    if (!assets_ready()) {
        int rc = cmd_setup(0, NULL);
        if (rc != 0) {
            free(passthrough);
            return 1;
        }
    }

    /* Preflight: hentikan lebih awal kalau main.pak tidak mungkin boot. */
    if (!getenv("PVZ_NATIVE_NO_PREFLIGHT")) {
        char *assets = dir_assets();
        char err[512];
        if (assets_audit(assets, err, sizeof err) != 0) {
            char *message = pn_asprintf(
                "Aset tidak kompatibel.\n\n%s\n\n"
                "Pakai aset dari rilis PC lengkap 1.2.0.1073:\n"
                "  " PVZ_APP_NAME " --setup --force\n\n"
                "Periksa dengan: " PVZ_APP_NAME " --verify", err);
            gui_error("Aset tidak kompatibel", message);
            free(message);
            free(assets);
            free(passthrough);
            return 1;
        }
        free(assets);
    }

    int rc = run_game(passthrough, pass_count);
    free(passthrough);
    return rc;
}

int main(int argc, char **argv)
{
    return cmd_main(argc > 0 ? argc - 1 : 0, argc > 0 ? argv + 1 : argv);
}
