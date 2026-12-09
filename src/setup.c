/*
 * setup.c — wizard aset, diagnosa, verifikasi, dan uninstall.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 */
#define _GNU_SOURCE
#include "pvznative.h"

#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *LEGAL_NOTICE =
    "Launcher ini tidak menyertakan aset Plants vs. Zombies.\n\n"
    "Kamu harus memakai berkas dari salinan game yang kamu miliki sendiri "
    "(ISO CD, Steam, atau installer PopCap). Semua berkas hanya disalin ke "
    "komputer ini dan tidak diunggah ke mana pun.";

static void progress_cb(const char *label, long long done, long long total, void *user)
{
    (void)user;
    int percent = total > 0 ? (int)((done * 100) / total) : -1;
    gui_progress_update(label, percent);
}

/* Cari aset yang sudah terpasang di lokasi umum, tanpa menanyakan apa pun. */
static int find_existing(AssetSet *out)
{
    const char *home = getenv("HOME");
    if (!home) return 0;

    static const char *const candidates[] = {
        ".steam/steam/steamapps/common/PlantsVsZombies",
        ".local/share/Steam/steamapps/common/PlantsVsZombies",
        ".var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/common/PlantsVsZombies",
        ".wine/drive_c/Program Files (x86)/PopCap Games/PlantsVsZombies",
        ".wine/drive_c/Program Files/PopCap Games/PlantsVsZombies",
        "Games/PlantsVsZombies",
    };
    for (size_t i = 0; i < sizeof candidates / sizeof *candidates; i++) {
        char *path = path_join(home, candidates[i]);
        char err[512];
        if (dir_exists(path) && assets_scan_dir(path, out, err, sizeof err) == 0) {
            free(path);
            return 1;
        }
        free(path);
    }
    return 0;
}

static int finalized_auto = 0;

static int finalize(const AssetSet *found, const char *target)
{
    char sizebuf[32];
    human_size(found->pak_size, sizebuf, sizeof sizebuf);

    char *summary = pn_asprintf(
        "Aset ditemukan:\n\n"
        "Sumber     : %.500s\n"
        "main.pak   : %s\n"
        "SHA-256    : %.16s…\n"
        "Versi aset : %.40s\n%s%s",
        found->source, sizebuf, found->pak_sha256, found->version,
        found->has_warning ? "\n\nPerhatian: " : "",
        found->has_warning ? found->warning : "");

    int proceed = finalized_auto ? 1 : gui_ask(summary, "Pasang", "Batal");
    if (!finalized_auto) free(summary);
    else free(summary);
    if (!proceed) return 1;

    char err[1024];
    gui_progress_begin("Memasang aset Plants vs. Zombies");
    int rc = assets_install(found, target, progress_cb, NULL, err, sizeof err);
    gui_progress_end();

    if (rc != 0) {
        gui_error("Pemasangan gagal", err);
        return 1;
    }

    /* Catat ke state supaya launcher berikutnya tidak bertanya lagi. */
    char *saves = dir_saves();
    char *logs = dir_logs();
    mkdir_p(saves);
    mkdir_p(logs);
    free(saves);
    free(logs);

    state_set("assets_installed", "1");
    state_set("assets_version", found->version);
    state_set("assets_sha256", found->pak_sha256);
    state_set("assets_source", found->source);
    char size_str[32];
    snprintf(size_str, sizeof size_str, "%ld", found->pak_size);
    state_set("assets_size", size_str);

    char *pak = path_join(target, "main.pak");
    char hex[65];
    sha256_file(pak, hex);
    free(pak);

    if (finalized_auto) {
        printf("Aset terpasang di %s\n", target);
        return 0;
    }
    gui_info("Aset terpasang",
             "Plants vs. Zombies siap dijalankan.\n\n"
             "Jalankan lewat menu aplikasi, atau dari terminal:\n"
             "  " PVZ_APP_NAME "\n\n"
             "Pengaturan tampilan ada di dalam game: Options → Cheats/Tentang, "
             "atau " PVZ_APP_NAME " --settings.");
    return 0;
}

/* ------------------------------------------------------------------ wizard */
int cmd_setup(int argc, char **argv)
{
    const char *path = NULL;
    const char *target_override = NULL;
    int force = 0;
    int yes = 0;

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--iso") == 0 || strcmp(argv[i], "--exe") == 0 ||
            strcmp(argv[i], "--from-dir") == 0) {
            if (i + 1 < argc) path = argv[++i];
        } else if (strcmp(argv[i], "--target") == 0) {
            if (i + 1 < argc) target_override = argv[++i];
        } else if (strcmp(argv[i], "--force") == 0) {
            force = 1;
        } else if (strcmp(argv[i], "--yes") == 0) {
            yes = 1;
        } else if (!path) {
            path = argv[i];
        }
    }

    char *default_target = dir_assets();
    const char *target = target_override ? target_override : default_target;

    if (!force && assets_ready()) {
        free(default_target);
        return 0;
    }

    /* --yes = mode non-interaktif: tidak ada dialog sama sekali, supaya bisa
     * dipakai skrip. */
    finalized_auto = yes;
    if (!yes) gui_info("Sebelum mulai", LEGAL_NOTICE);

    AssetSet found;
    memset(&found, 0, sizeof found);
    int have_found = 0;

    if (!path && !force) {
        if (find_existing(&found)) {
            char *message = pn_asprintf(
                "Ketemu aset Plants vs. Zombies yang sudah terpasang:\n\n%.500s\n"
                "Versi terdeteksi: %.40s\n\nPakai aset ini?",
                found.source, found.version);
            have_found = gui_ask(message, "Pakai", "Pilih manual");
            free(message);
        }
    }

    if (!have_found && path) {
        char err[2048];
        if (assets_scan_auto(path, &found, err, sizeof err) != 0) {
            gui_error("Aset tidak bisa dipakai", err);
            free(default_target);
            return 1;
        }
        have_found = 1;
    }

    while (!have_found) {
        char *options[] = {
            (char *)"Dari file ISO / ZIP / installer (.exe)",
            (char *)"Dari folder (Steam, PopCap, atau hasil ekstrak)",
            (char *)"Aku belum punya game-nya — jelaskan cara dapat yang legal",
        };
        int choice = gui_choose("Mau ambil aset dari mana?", options, 3);

        if (choice < 0) {
            gui_info("Dibatalkan", "Penyiapan aset dibatalkan.");
            free(default_target);
            return 1;
        }

        if (choice == 2) {
            gui_info("Cara mendapatkan aset yang legal",
                     "1. Steam — 'Plants vs. Zombies: Game of the Year' (app 3590).\n"
                     "   Setelah terpasang, launcher bisa mendeteksinya otomatis.\n\n"
                     "2. EA App / situs resmi EA — versi Game of the Year.\n\n"
                     "3. CD original Plants vs. Zombies (rilis PopCap 1.2.0.1073) —\n"
                     "   versi ini paling kompatibel dengan engine open source\n"
                     "   yang dipakai proyek ini.\n\n"
                     "Aset dari sumber lain tidak didukung dan tidak akan dibantu\n"
                     "oleh proyek ini.");
            continue;
        }

        char *picked;
        if (choice == 0) {
            picked = gui_pick_file("Pilih file ISO, ZIP, atau installer PvZ", NULL, NULL);
        } else {
            picked = gui_pick_dir("Pilih folder yang berisi main.pak dan properties/");
        }

        if (!picked) {
            gui_info("Dibatalkan", "Tidak ada berkas yang dipilih.");
            free(default_target);
            return 1;
        }

        char err[2048];
        if (assets_scan_auto(picked, &found, err, sizeof err) != 0) {
            gui_error("Aset tidak bisa dipakai", err);
            free(picked);
            continue;
        }
        free(picked);
        have_found = 1;
    }

    int rc = finalize(&found, target);
    free(default_target);
    return rc;
}

/* -------------------------------------------------------------------- where */
void cmd_where(void)
{
    char *assets = dir_assets();
    char *saves = dir_saves();
    char *logs = dir_logs();
    char *reg = registry_file();

    long screen = 0;
    int have_screen = regemu_read_int(reg, "ScreenMode", &screen) == 0;
    char *wide_conf = widescreen_file();
    Buf wide_buf = {0};
    int wide = read_file(wide_conf, &wide_buf) == 0 && wide_buf.data[0] == '1';
    buf_free(&wide_buf);

    printf("engine : " PVZ_ENGINE_DEFAULT "\n");
    printf("assets : %s\n", assets);
    printf("saves  : %s\n", saves);
    printf("logs   : %s\n", logs);
    printf("layar  : %s\n", have_screen ? (screen == 0 ? "windowed" : "fullscreen")
                                       : "belum diatur");
    printf("wide   : %s\n", wide ? "aktif (stretch 16:9)" : "nonaktif (4:3)");

    free(assets);
    free(saves);
    free(logs);
    free(reg);
    free(wide_conf);
}

/* ------------------------------------------------------------------- verify */
int cmd_verify(void)
{
    char *assets = dir_assets();
    char err[2048];

    printf("Memeriksa aset di %s\n\n", assets);
    if (assets_audit(assets, err, sizeof err) != 0) {
        printf("  GAGAL: %s\n", err);
        free(assets);
        return 1;
    }

    char *pak = path_join(assets, "main.pak");
    char hex[65];
    sha256_file(pak, hex);
    struct stat st;
    long size = stat(pak, &st) == 0 ? (long)st.st_size : 0;
    char sizebuf[32];
    human_size(size, sizebuf, sizeof sizebuf);

    char *version = pak_detect_version(pak);
    printf("  main.pak   : %s\n", sizebuf);
    printf("  sha256     : %s\n", hex);
    printf("  versi aset : %s\n", version);
    printf("  status     : OK — berkas wajib engine lengkap\n");

    if (strstr(version, "1096")) {
        printf("\n  Perhatian: aset terdeteksi sebagai Steam GOTY 1.2.0.1096.\n"
               "  Gameplay jalan penuh, tapi ada bug kosmetik: teks biru Almanac\n"
               "  tidak muncul dan label 'Restart' hilang. Untuk hasil terbaik\n"
               "  pakai aset 1.2.0.1073.\n");
    }

    free(version);
    free(pak);
    free(assets);
    return 0;
}

/* ------------------------------------------------------------------ uninstall */
int cmd_uninstall(int remove_saves)
{
    char *assets = dir_assets();
    char *saves = dir_saves();

    if (!gui_ask("Hapus aset Plants vs. Zombies dari komputer ini?\n\n"
                 "Save game tetap aman.", "Hapus aset", "Batal")) {
        free(assets);
        free(saves);
        return 1;
    }

    remove_tree(assets);
    if (remove_saves) {
        remove_tree(saves);
        printf("Aset dan save game dihapus.\n");
    } else {
        printf("Aset dihapus. Save game tetap ada di %s\n", saves);
    }
    state_set("assets_installed", "0");

    free(assets);
    free(saves);
    return 0;
}

/* ------------------------------------------------------------------- inspect */
int cmd_inspect(const char *path)
{
    AssetSet found;
    char err[2048];
    if (assets_scan_auto(path, &found, err, sizeof err) != 0) {
        fprintf(stderr, "GAGAL: %s\n", err);
        return 1;
    }
    char sizebuf[32];
    human_size(found.pak_size, sizebuf, sizeof sizebuf);
    printf("sumber     : %s\n", found.source);
    printf("jenis      : %s\n", found.kind);
    printf("main.pak   : %s (%s)\n", found.pak_rel, sizebuf);
    printf("versi aset : %s\n", found.version);
    printf("status     : OK, bisa dipasang\n");
    return 0;
}

/* ------------------------------------------------------------------- doctor */
static void run_line(const char *label, const char *cmd)
{
    FILE *pipe = popen(cmd, "r");
    char line[512] = "";
    if (pipe) {
        if (!fgets(line, sizeof line, pipe)) line[0] = '\0';
        pclose(pipe);
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
    }
    printf("  %-16s: %s\n", label, line[0] ? line : "(tidak tersedia)");
}

int cmd_doctor(void)
{
    printf(PVZ_APP_NAME " " PVZ_VERSION " — diagnosa\n\n");

    printf("Sistem\n");
    run_line("distro", "grep PRETTY_NAME /etc/os-release | cut -d'\"' -f2");
    run_line("kernel", "uname -r");
    run_line("sesi", "sh -c 'echo ${XDG_SESSION_TYPE:-?} ${DISPLAY:-}'");

    printf("\nGrafis\n");
    run_line("GPU", "sh -c \"lspci 2>/dev/null | grep -i -m1 'vga\\|3d' | cut -d: -f3-\"");
    run_line("GL renderer", "sh -c \"glxinfo -B 2>/dev/null | grep -m1 'OpenGL renderer'\"");
    run_line("GL version", "sh -c \"glxinfo -B 2>/dev/null | grep -m1 'OpenGL version'\"");
    run_line("override env", "sh -c \"env | grep -E '^MESA_|^LIBGL_' | tr '\\n' ' '\"");

    printf("\nAset dan engine\n");
    char *assets = dir_assets();
    char *reg = registry_file();
    if (assets_ready()) {
        char *pak = path_join(assets, "main.pak");
        char hex[65];
        sha256_file(pak, hex);
        char *version = pak_detect_version(pak);
        char sizebuf[32];
        struct stat st;
        human_size(stat(pak, &st) == 0 ? (long)st.st_size : 0, sizebuf, sizeof sizebuf);
        printf("  %-16s: %s (%s)\n", "aset", "terpasang", sizebuf);
        printf("  %-16s: %s\n", "versi aset", version);
        printf("  %-16s: %.16s…\n", "sha256", hex);
        free(version);
        free(pak);
    } else {
        printf("  %-16s: BELUM TERPASANG (jalankan " PVZ_APP_NAME " --setup)\n", "aset");
    }

    printf("  %-16s: %s\n", "engine",
           is_executable(PVZ_ENGINE_DEFAULT) ? "ada, executable"
                                             : "TIDAK ADA — paket rusak?");
    printf("  %-16s: %s\n", "lokasi", assets);
    char mode[32];
    printf("  %-16s: %s\n", "mode layar", regemu_screen_mode(reg, mode));

    printf("\nDependensi runtime\n");
    run_line("linux-sdl2", "sh -c \"ldconfig -p 2>/dev/null | grep -c libSDL2\"");
    run_line("libjpeg.so.62", "sh -c \"ldconfig -p 2>/dev/null | grep -c libjpeg.so.62\"");
    run_line("libopenmpt", "sh -c \"ldconfig -p 2>/dev/null | grep -c libopenmpt\"");
    run_line("cabextract", "sh -c 'command -v cabextract || echo tidak ada'");

    if (!is_executable(PVZ_ENGINE_DEFAULT)) {
        printf("\nMasalah ditemukan: engine tidak ada.\n"
               "  Perbaiki: sudo apt install --reinstall " PVZ_APP_NAME "\n");
        free(assets);
        free(reg);
        return 1;
    }

    free(assets);
    free(reg);
    printf("\nTidak ada masalah yang terdeteksi.\n");
    return 0;
}
