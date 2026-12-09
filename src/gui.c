/*
 * gui.c — dialog GTK3 dari C, dengan fallback terminal/zenity.
 * Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
 *
 * Aturan main: launcher tidak boleh mati hanya karena tidak ada layar.
 * Setiap fungsi di sini tetap bekerja di sesi SSH atau saat GTK gagal
 * diinisialisasi — turun ke zenity/kdialog, lalu ke stdout/stderr.
 */
#include "pvznative.h"

#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

static int gtk_ready = -1;   /* -1 = belum dicoba, 0 = tidak bisa, 1 = bisa */

static int gui_available(void)
{
    if (gtk_ready >= 0) return gtk_ready;
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) {
        gtk_ready = 0;
        return gtk_ready;
    }
    gtk_ready = gtk_init_check(NULL, NULL) ? 1 : 0;
    return gtk_ready;
}

/* ------------------------------------------------------------- fallback shell */
static int have(const char *name)
{
    char *found = which(name);
    int ok = found != NULL;
    free(found);
    return ok;
}

static void shell_dialog(const char *kind, const char *title, const char *text,
                         const char *ok, const char *cancel)
{
    if (have("zenity")) {
        char *argv[10];
        int n = 0;
        argv[n++] = "zenity";
        argv[n++] = (char *)kind;
        argv[n++] = "--title";
        argv[n++] = (char *)title;
        argv[n++] = "--no-wrap";
        argv[n++] = "--width=480";
        argv[n++] = "--text";
        argv[n++] = (char *)text;
        if (ok) argv[n++] = (char *)ok;
        argv[n] = NULL;
        (void)cancel;
        run_wait(argv);
    } else if (have("kdialog")) {
        char *args[] = { "kdialog", "--title", (char *)title,
                         (char *)(strcmp(kind, "--error") == 0 ? "--error" : "--msgbox"),
                         (char *)text, NULL };
        run_wait(args);
    } else {
        FILE *out = strcmp(kind, "--error") == 0 ? stderr : stdout;
        fprintf(out, "\n%s\n%s\n\n", title, text);
    }
}

void gui_info(const char *title, const char *text)
{
    if (!gui_available()) { shell_dialog("--info", title, text, NULL, NULL); return; }

    GtkWidget *dialog = gtk_message_dialog_new(
        NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", title);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", text);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void gui_error(const char *title, const char *text)
{
    if (!gui_available()) { shell_dialog("--error", title, text, NULL, NULL); return; }

    GtkWidget *dialog = gtk_message_dialog_new(
        NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK, "%s", title);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", text);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

int gui_ask(const char *text, const char *ok, const char *cancel)
{
    if (!gui_available()) {
        if (have("zenity")) {
            char *args[] = { "zenity", "--question", "--title", PVZ_APP_NAME,
                             "--no-wrap", "--width=480", "--text", (char *)text,
                             "--ok-label", (char *)(ok ? ok : "Ya"),
                             "--cancel-label", (char *)(cancel ? cancel : "Batal"),
                             NULL };
            return run_wait(args) == 0;
        }
        printf("\n%s\n[Y/n] ", text);
        fflush(stdout);
        char line[16];
        if (!fgets(line, sizeof line, stdin)) return 0;
        return line[0] != 'n' && line[0] != 'N';
    }

    GtkWidget *dialog = gtk_message_dialog_new(
        NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE,
        "%s", PVZ_APP_NAME);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", text);
    gtk_dialog_add_button(GTK_DIALOG(dialog), cancel ? cancel : "Batal", GTK_RESPONSE_CANCEL);
    gtk_dialog_add_button(GTK_DIALOG(dialog), ok ? ok : "Ya", GTK_RESPONSE_OK);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    return response == GTK_RESPONSE_OK;
}

int gui_choose(const char *title, char *const options[], int count)
{
    if (count <= 0) return -1;

    if (!gui_available()) {
        printf("\n%s\n", title);
        for (int i = 0; i < count; i++) printf("  %d) %s\n", i + 1, options[i]);
        printf("Pilihan [1-%d, 0 = batal]: ", count);
        fflush(stdout);
        int value = -1;
        if (scanf("%d", &value) != 1) return -1;
        return (value >= 1 && value <= count) ? value - 1 : -1;
    }

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        title, NULL, GTK_DIALOG_MODAL,
        "Batal", GTK_RESPONSE_CANCEL, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 460, -1);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 14);
    gtk_box_set_spacing(GTK_BOX(content), 8);

    GtkWidget **radios = g_new0(GtkWidget *, (gsize)count);
    for (int i = 0; i < count; i++) {
        radios[i] = gtk_radio_button_new_with_label_from_widget(
            i == 0 ? NULL : GTK_RADIO_BUTTON(radios[0]), options[i]);
        gtk_box_pack_start(GTK_BOX(content), radios[i], FALSE, FALSE, 0);
    }
    gtk_widget_show_all(dialog);

    int choice = -1;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_CANCEL) {
        choice = -1;
    } else {
        for (int i = 0; i < count; i++) {
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radios[i]))) {
                choice = i;
                break;
            }
        }
        /* Tombol respons tidak ada; user menutup lewat tombol jendela. */
        if (choice < 0) choice = -1;
    }
    gtk_widget_destroy(dialog);
    g_free(radios);
    return choice;
}

char *gui_pick_file(const char *title, const char *filter_name,
                    const char *filter_pattern)
{
    if (!gui_available()) {
        if (have("zenity")) {
            /* zenity mencetak path ke stdout; tangkap lewat popen lebih
             * sederhana daripada fork manual di sini. */
            char *cmd = pn_asprintf("zenity --file-selection --title '%s' 2>/dev/null",
                                    title ? title : "Pilih berkas");
            FILE *pipe = popen(cmd, "r");
            free(cmd);
            if (!pipe) return NULL;
            char path[4096];
            char *result = NULL;
            if (fgets(path, sizeof path, pipe)) {
                char *nl = strchr(path, '\n');
                if (nl) *nl = '\0';
                if (*path) result = xstrdup(path);
            }
            pclose(pipe);
            return result;
        }
        printf("%s\nPath: ", title ? title : "Path");
        fflush(stdout);
        char path[4096];
        if (!fgets(path, sizeof path, stdin)) return NULL;
        char *trimmed = str_trim(path);
        return *trimmed ? xstrdup(trimmed) : NULL;
    }

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        title ? title : "Pilih berkas", NULL, GTK_FILE_CHOOSER_ACTION_OPEN,
        "Batal", GTK_RESPONSE_CANCEL, "Pilih", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), g_get_home_dir());

    if (filter_name && filter_pattern) {
        GtkFileFilter *filter = gtk_file_filter_new();
        gtk_file_filter_set_name(filter, filter_name);
        gtk_file_filter_add_pattern(filter, filter_pattern);
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
    }

    char *result = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        result = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    return result;
}

char *gui_pick_dir(const char *title)
{
    if (!gui_available()) {
        if (have("zenity")) {
            char *cmd = pn_asprintf("zenity --file-selection --directory --title '%s' 2>/dev/null",
                                    title ? title : "Pilih folder");
            FILE *pipe = popen(cmd, "r");
            free(cmd);
            if (!pipe) return NULL;
            char path[4096];
            char *result = NULL;
            if (fgets(path, sizeof path, pipe)) {
                char *nl = strchr(path, '\n');
                if (nl) *nl = '\0';
                if (*path) result = xstrdup(path);
            }
            pclose(pipe);
            return result;
        }
        printf("%s\nFolder: ", title ? title : "Folder");
        fflush(stdout);
        char path[4096];
        if (!fgets(path, sizeof path, stdin)) return NULL;
        char *trimmed = str_trim(path);
        return *trimmed ? xstrdup(trimmed) : NULL;
    }

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        title ? title : "Pilih folder", NULL, GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        "Batal", GTK_RESPONSE_CANCEL, "Pilih", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), g_get_home_dir());

    char *result = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        result = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    return result;
}

/* ---------------------------------------------------------------- progress */
static GtkWidget *progress_window;
static GtkWidget *progress_bar;
static GtkWidget *progress_label;

void gui_progress_begin(const char *title)
{
    if (!gui_available()) return;

    progress_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(progress_window), title ? title : PVZ_APP_NAME);
    gtk_window_set_default_size(GTK_WINDOW(progress_window), 420, -1);
    gtk_window_set_position(GTK_WINDOW(progress_window), GTK_WIN_POS_CENTER);
    gtk_window_set_resizable(GTK_WINDOW(progress_window), FALSE);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    gtk_container_add(GTK_CONTAINER(progress_window), box);

    progress_label = gtk_label_new("Menyiapkan…");
    gtk_label_set_xalign(GTK_LABEL(progress_label), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(progress_label), PANGO_ELLIPSIZE_MIDDLE);
    gtk_box_pack_start(GTK_BOX(box), progress_label, FALSE, FALSE, 0);

    progress_bar = gtk_progress_bar_new();
    gtk_box_pack_start(GTK_BOX(box), progress_bar, FALSE, FALSE, 0);

    gtk_widget_show_all(progress_window);

    /* Proses tiap event supaya jendela benar-benar tergambar sebelum kerja
     * berat dimulai (menyalin 42 MB tanpa ini = jendela putih). */
    while (gtk_events_pending()) gtk_main_iteration();
}

void gui_progress_update(const char *label, int percent)
{
    if (!gui_available() || !progress_window) {
        if (label && !gui_available()) {
            fprintf(stderr, "\r%s (%d%%)   ", label, percent);
            fflush(stderr);
        }
        return;
    }
    if (label) gtk_label_set_text(GTK_LABEL(progress_label), label);
    if (percent < 0) gtk_progress_bar_pulse(GTK_PROGRESS_BAR(progress_bar));
    else gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress_bar), percent / 100.0);

    while (gtk_events_pending()) gtk_main_iteration();
}

void gui_progress_end(void)
{
    if (progress_window) {
        gtk_widget_destroy(progress_window);
        progress_window = NULL;
        progress_bar = NULL;
        progress_label = NULL;
        while (gtk_events_pending()) gtk_main_iteration();
    } else if (!gui_available()) {
        fprintf(stderr, "\n");
    }
}
