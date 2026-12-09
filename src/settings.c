/*
 * settings.c — jendela Pengaturan dan dialog Tentang, GTK3 dari C.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Catatan desain: mode layar ditulis ke registry.regemu milik engine, jadi
 * pengguna tidak perlu menyunting variabel lingkungan atau berkas teks.
 * Widescreen disimpan di ~/.config/pvz-native/widescreen dan dibaca launcher
 * saat menjalankan engine.
 */
#include "pvznative.h"

#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

#define AUTHOR_NAME  "Katon Bagaskoro"
#define AUTHOR_MAIL  "cimong2356@gmail.com"
#define AUTHOR_SITE  "https://katonbagaskoro.netlify.app/"
#define AUTHOR_SAWERIA "https://saweria.co/Kabako"
#define AUTHOR_KOFI  "https://ko-fi.com/katonbagaskoro"
#define AUTHOR_REPO  "https://github.com/Katon17/pvz-native-linux"

static int gui_ready(void)
{
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) return 0;
    return gtk_init_check(NULL, NULL) ? 1 : 0;
}

/* ------------------------------------------------------------------- about */
static gboolean on_activate_link(GtkLabel *label, const gchar *uri, gpointer data)
{
    (void)label; (void)data;
    GError *error = NULL;
    if (!gtk_show_uri_on_window(NULL, uri, GDK_CURRENT_TIME, &error)) {
        char *cmd = pn_asprintf("xdg-open '%s' >/dev/null 2>&1 &", uri);
        if (system(cmd) != 0) { /* biarkan: pengguna masih melihat URL-nya */ }
        free(cmd);
        if (error) g_error_free(error);
    }
    return TRUE;   /* jangan biarkan GTK mencoba membuka sendiri */
}

static GtkWidget *make_link(const char *label, const char *url)
{
    char *markup = pn_asprintf("<a href=\"%s\">%s</a>", url, label);
    GtkWidget *link = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(link), markup);
    free(markup);
    gtk_label_set_xalign(GTK_LABEL(link), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(link), TRUE);
    /* Klik langsung membuka peramban — ini yang diminta pengguna, bukan
     * teks yang harus disalin manual ke terminal. */
    g_signal_connect(link, "activate-link", G_CALLBACK(on_activate_link), NULL);
    return link;
}

static void show_about_dialog(void)
{
    GtkWidget *dialog = gtk_about_dialog_new();
    gtk_about_dialog_set_program_name(GTK_ABOUT_DIALOG(dialog), PVZ_APP_NAME);
    gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(dialog), PVZ_VERSION);
    gtk_about_dialog_set_comments(
        GTK_ABOUT_DIALOG(dialog),
        "Launcher native Linux untuk Plants vs. Zombies: Game of the Year,\n"
        "memakai engine open source PvZ-Portable (SDL2 + OpenGL ES 2.0).\n\n"
        "Paket ini tidak memuat aset game. Kamu memakai berkas dari salinan\n"
        "game milikmu sendiri (ISO CD, Steam, atau EA App).");
    gtk_about_dialog_set_website(GTK_ABOUT_DIALOG(dialog),
                                 "https://github.com/Katon17/pvz-native-linux");
    gtk_about_dialog_set_website_label(GTK_ABOUT_DIALOG(dialog), "GitHub");
    gtk_about_dialog_set_license_type(GTK_ABOUT_DIALOG(dialog), GTK_LICENSE_GPL_3_0);
    gtk_about_dialog_set_wrap_license(GTK_ABOUT_DIALOG(dialog), TRUE);

    const char *authors[] = {
        AUTHOR_NAME " <" AUTHOR_MAIL "> — pembuat & perawat",
        NULL
    };
    gtk_about_dialog_set_authors(GTK_ABOUT_DIALOG(dialog), authors);

    /* gtk_about_dialog punya baris "donations" sendiri; ini yang dipakai
     * Software Center untuk menampilkan tombol dukungan. */
    const char *donations[] = { AUTHOR_SAWERIA, AUTHOR_KOFI, NULL };
    gtk_about_dialog_add_credit_section(
        GTK_ABOUT_DIALOG(dialog), "Dukung proyek ini", donations);
    gtk_about_dialog_set_copyright(GTK_ABOUT_DIALOG(dialog),
                                   "© 2026 " AUTHOR_NAME);

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* Panel Tentang di dalam jendela Pengaturan, lengkap dengan tautan donasi
 * yang bisa diklik langsung. */
static GtkWidget *build_about_panel(void)
{
    GtkWidget *frame = gtk_frame_new("Tentang / About");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(box), 12);
    gtk_container_add(GTK_CONTAINER(frame), box);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title),
                         "<b>" PVZ_APP_NAME " " PVZ_VERSION "</b>");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 0);

    GtkWidget *desc = gtk_label_new(
        "Launcher native Linux untuk Plants vs. Zombies: Game of the Year.\n\n"
        "Dibuat dan dirawat oleh " AUTHOR_NAME " (Katon17).\n"
        "Kalau proyek ini berguna, dukungannya sangat berarti.");
    gtk_label_set_xalign(GTK_LABEL(desc), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(desc), TRUE);
    gtk_box_pack_start(GTK_BOX(box), desc, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),
                       FALSE, FALSE, 4);

    /* Baris dukungan sengaja diberi judul supaya jelas ini tautan donasi,
     * bukan sekadar tautan biasa. Semuanya bisa diklik langsung. */
    GtkWidget *support_title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(support_title), "<b>Dukung proyek ini</b>");
    gtk_label_set_xalign(GTK_LABEL(support_title), 0.0f);
    gtk_box_pack_start(GTK_BOX(box), support_title, FALSE, FALSE, 0);

    GtkWidget *saweria = make_link(
        "Saweria (QRIS, GoPay, OVO) — saweria.co/Kabako", AUTHOR_SAWERIA);
    GtkWidget *kofi = make_link(
        "Ko-fi (kartu/PayPal) — ko-fi.com/katonbagaskoro", AUTHOR_KOFI);
    gtk_box_pack_start(GTK_BOX(box), saweria, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), kofi, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),
                       FALSE, FALSE, 4);

    GtkWidget *site = make_link("katonbagaskoro.netlify.app", AUTHOR_SITE);
    GtkWidget *repo = make_link("github.com/Katon17/pvz-native-linux", AUTHOR_REPO);
    gtk_box_pack_start(GTK_BOX(box), site, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), repo, FALSE, FALSE, 0);

    return frame;
}

/* ---------------------------------------------------------------- settings */
static void on_wide_toggled(GtkToggleButton *button, gpointer data)
{
    (void)data;
    char *conf = widescreen_file();
    FILE *fp = fopen(conf, "w");
    if (fp) {
        fputs(gtk_toggle_button_get_active(button) ? "1" : "0", fp);
        fclose(fp);
    }
    free(conf);
    state_set("widescreen", gtk_toggle_button_get_active(button) ? "1" : "0");
}

static void on_fullscreen_toggled(GtkToggleButton *button, gpointer data)
{
    (void)data;
    char *reg = registry_file();
    int fullscreen = gtk_toggle_button_get_active(button);
    if (regemu_write_int(reg, "ScreenMode", fullscreen ? 1 : 0) != 0)
        gui_error("Gagal menyimpan",
                  "Tidak bisa menulis registry.regemu.\n"
                  "Pastikan folder save bisa ditulis.");
    free(reg);
}

int cmd_settings(int about_only)
{
    if (about_only) {
        if (!gui_ready()) {
            printf("pvz-native " PVZ_VERSION " — %s\n", AUTHOR_NAME);
            printf("Kontribusi:\n  Saweria : %s\n  Ko-fi   : %s\n  Situs   : %s\n",
                   AUTHOR_SAWERIA, AUTHOR_KOFI, AUTHOR_SITE);
            return 0;
        }
        gtk_init(NULL, NULL);
        show_about_dialog();
        return 0;
    }

    if (!gui_ready()) {
        fprintf(stderr,
                "Jendela Pengaturan butuh sesi grafis (DISPLAY/WAYLAND_DISPLAY).\n\n"
                "Ubah lewat terminal:\n"
                "  " PVZ_APP_NAME " --wide          isi seluruh layar\n"
                "  " PVZ_APP_NAME " --no-wide       kembali ke 4:3\n"
                "  " PVZ_APP_NAME " --display fullscreen\n");
        return 1;
    }
    gtk_init(NULL, NULL);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), PVZ_APP_NAME " — Pengaturan");
    gtk_window_set_default_size(GTK_WINDOW(window), 520, -1);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(outer), 16);
    gtk_container_add(GTK_CONTAINER(window), outer);

    /* --- Tampilan --- */
    GtkWidget *display_frame = gtk_frame_new("Tampilan");
    GtkWidget *display_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(display_box), 12);
    gtk_container_add(GTK_CONTAINER(display_frame), display_box);

    char *conf = widescreen_file();
    Buf wide_buf = {0};
    int wide = read_file(conf, &wide_buf) == 0 && wide_buf.data[0] == '1';
    buf_free(&wide_buf);
    free(conf);

    GtkWidget *wide_check = gtk_check_button_new_with_label(
        "Isi seluruh layar 16:9 (stretch, tanpa batang hitam)");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(wide_check), wide);
    g_signal_connect(wide_check, "toggled", G_CALLBACK(on_wide_toggled), NULL);
    gtk_box_pack_start(GTK_BOX(display_box), wide_check, FALSE, FALSE, 0);

    char *reg = registry_file();
    long screen = 0;
    int fullscreen = regemu_read_int(reg, "ScreenMode", &screen) == 0 && screen != 0;
    free(reg);

    GtkWidget *fs_check = gtk_check_button_new_with_label("Mulai dalam mode fullscreen");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(fs_check), fullscreen);
    g_signal_connect(fs_check, "toggled", G_CALLBACK(on_fullscreen_toggled), NULL);
    gtk_box_pack_start(GTK_BOX(display_box), fs_check, FALSE, FALSE, 0);

    GtkWidget *hint = gtk_label_new(
        "Perubahan berlaku saat game dijalankan berikutnya.");
    gtk_label_set_xalign(GTK_LABEL(hint), 0.0f);
    gtk_style_context_add_class(gtk_widget_get_style_context(hint), "dim-label");
    gtk_box_pack_start(GTK_BOX(display_box), hint, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(outer), display_frame, FALSE, FALSE, 0);

    /* --- Tentang --- */
    gtk_box_pack_start(GTK_BOX(outer), build_about_panel(), FALSE, FALSE, 0);

    /* --- tombol --- */
    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(buttons, GTK_ALIGN_END);
    GtkWidget *close_button = gtk_button_new_with_label("Tutup");
    g_signal_connect_swapped(close_button, "clicked", G_CALLBACK(gtk_widget_destroy), window);
    gtk_box_pack_start(GTK_BOX(buttons), close_button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(outer), buttons, FALSE, FALSE, 0);

    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}

/* ----------------------------------------------------------------- display */
int cmd_display(const char *mode)
{
    char *reg = registry_file();
    int rc = 0;

    if (!mode || strcmp(mode, "show") == 0) {
        char buf[32];
        printf("%s\n", regemu_screen_mode(reg, buf));
    } else if (strcmp(mode, "fullscreen") == 0) {
        rc = regemu_write_int(reg, "ScreenMode", 1);
        if (rc == 0) printf("Mode layar: fullscreen\n");
    } else if (strcmp(mode, "windowed") == 0) {
        rc = regemu_write_int(reg, "ScreenMode", 0);
        if (rc == 0) printf("Mode layar: windowed\n");
    } else {
        fprintf(stderr, "Mode tidak dikenal: %s\n"
                        "Pakai: fullscreen | windowed | show\n", mode);
        rc = 2;
    }

    free(reg);
    return rc;
}
