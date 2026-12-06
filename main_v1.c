/*
 * 1MB WebView — a tiny Linux browser shell.
 *
 * Uses the system WebKitGTK 4.1 engine (shared runtime), so the executable
 * stays small. Build:
 *
 *   gcc -O2 -Wall -Wextra main.c -o webview \
 *       $(pkg-config --cflags --libs gtk+-3.0 webkit2gtk-4.1)
 */

#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <gdk/gdkkeysyms.h>
#include <string.h>

static GtkWidget *window;
static GtkWidget *webview;
static GtkWidget *url_entry;
static GtkWidget *back_btn;
static GtkWidget *forward_btn;
static GtkWidget *progress;
static GtkWidget *status;
static gboolean is_fullscreen;

static char *normalize_url(const char *input) {
    if (!input) return g_strdup("https://www.youtube.com/");
    while (g_ascii_isspace(*input)) input++;
    if (*input == '\0') return g_strdup("https://www.youtube.com/");

    if (g_str_has_prefix(input, "http://") ||
        g_str_has_prefix(input, "https://") ||
        g_str_has_prefix(input, "file://") ||
        g_str_has_prefix(input, "about:")) {
        return g_strdup(input);
    }

    /* No dot or contains spaces: treat it as a search. */
    if (!strchr(input, '.') || strchr(input, ' ')) {
        char *q = g_uri_escape_string(input, NULL, TRUE);
        char *url = g_strdup_printf("https://duckduckgo.com/?q=%s", q);
        g_free(q);
        return url;
    }

    return g_strdup_printf("https://%s", input);
}

static void update_nav_buttons(void) {
    WebKitWebView *view = WEBKIT_WEB_VIEW(webview);
    gtk_widget_set_sensitive(back_btn, webkit_web_view_can_go_back(view));
    gtk_widget_set_sensitive(forward_btn, webkit_web_view_can_go_forward(view));
}

static void navigate(const char *text) {
    char *url = normalize_url(text);
    webkit_web_view_load_uri(WEBKIT_WEB_VIEW(webview), url);
    g_free(url);
}

static void on_go_clicked(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    navigate(gtk_entry_get_text(GTK_ENTRY(url_entry)));
}

static void on_url_activate(GtkEntry *entry, gpointer data) {
    (void)data;
    navigate(gtk_entry_get_text(entry));
}

static void on_back_clicked(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    WebKitWebView *view = WEBKIT_WEB_VIEW(webview);
    if (webkit_web_view_can_go_back(view)) webkit_web_view_go_back(view);
}

static void on_forward_clicked(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    WebKitWebView *view = WEBKIT_WEB_VIEW(webview);
    if (webkit_web_view_can_go_forward(view)) webkit_web_view_go_forward(view);
}

static void on_reload_clicked(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    webkit_web_view_reload(WEBKIT_WEB_VIEW(webview));
}

static void on_load_changed(WebKitWebView *view, WebKitLoadEvent event, gpointer data) {
    (void)data;
    switch (event) {
        case WEBKIT_LOAD_STARTED:
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress), 0.0);
            gtk_widget_show(progress);
            break;
        case WEBKIT_LOAD_COMMITTED:
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress), 0.35);
            break;
        case WEBKIT_LOAD_FINISHED:
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress), 1.0);
            gtk_widget_hide(progress);
            break;
        default:
            break;
    }
    update_nav_buttons();

    const char *uri = webkit_web_view_get_uri(view);
    if (uri) gtk_entry_set_text(GTK_ENTRY(url_entry), uri);
}

static void on_uri_changed(GObject *object, GParamSpec *pspec, gpointer data) {
    (void)pspec; (void)data;
    const char *uri = webkit_web_view_get_uri(WEBKIT_WEB_VIEW(object));
    if (uri) gtk_entry_set_text(GTK_ENTRY(url_entry), uri);
}

static void on_title_changed(GObject *object, GParamSpec *pspec, gpointer data) {
    (void)pspec; (void)data;
    const char *title = webkit_web_view_get_title(WEBKIT_WEB_VIEW(object));
    char *label = g_strdup_printf("%s — 1MB WebView",
                                  (title && *title) ? title : "Browser");
    gtk_window_set_title(GTK_WINDOW(window), label);
    g_free(label);
}

static gboolean on_decide_policy(WebKitWebView *view,
                                 WebKitPolicyDecision *decision,
                                 WebKitPolicyDecisionType type,
                                 gpointer data) {
    (void)data;
    if (type == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        WebKitNavigationAction *action =
            webkit_navigation_policy_decision_get_navigation_action(
                WEBKIT_NAVIGATION_POLICY_DECISION(decision));
        WebKitURIRequest *request = webkit_navigation_action_get_request(action);
        const char *uri = request ? webkit_uri_request_get_uri(request) : NULL;
        if (uri && *uri) webkit_web_view_load_uri(view, uri);
        webkit_policy_decision_ignore(decision);
        return TRUE;
    }
    return FALSE;
}

static GtkWidget *on_create(WebKitWebView *view,
                            WebKitNavigationAction *action,
                            gpointer data) {
    (void)view; (void)action; (void)data;
    /* Block scripted popups; normal target=_blank links are handled by
       decide-policy above. */
    return NULL;
}

static gboolean on_permission_request(WebKitWebView *view,
                                      WebKitPermissionRequest *request,
                                      gpointer data) {
    (void)view; (void)data;
    webkit_permission_request_deny(request);
    return TRUE;
}

static void on_download_started(WebKitWebView *view,
                                WebKitDownload *download,
                                gpointer data) {
    (void)view; (void)data;
    WebKitURIRequest *request = webkit_download_get_request(download);
    const char *uri = request ? webkit_uri_request_get_uri(request) : NULL;
    const char *name = uri ? strrchr(uri, '/') : NULL;
    if (name && name[1]) name++;
    else name = "download";

    const char *dir = g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD);
    if (!dir) dir = g_get_home_dir();
    char *path = g_build_filename(dir, name, NULL);
    webkit_download_set_destination(download, path);
    g_free(path);

    const char *dest = webkit_download_get_destination(download);
    gtk_label_set_text(GTK_LABEL(status), dest ? dest : "Downloading…");
}

static void on_mouse_target_changed(WebKitWebView *view,
                                    WebKitHitTestResult *hit,
                                    guint modifiers,
                                    gpointer data) {
    (void)view; (void)modifiers; (void)data;
    const char *uri = webkit_hit_test_result_get_link_uri(hit);
    gtk_label_set_text(GTK_LABEL(status), (uri && *uri) ? uri : "");
}

static void on_load_failed(WebKitWebView *view,
                           WebKitLoadEvent event,
                           const char *uri,
                           GError *error,
                           gpointer data) {
    (void)view; (void)event; (void)data;
    char *msg = g_strdup_printf("Could not load %s\n%s",
                                uri ? uri : "(unknown)",
                                error ? error->message : "unknown error");
    gtk_label_set_text(GTK_LABEL(status), msg);
    g_free(msg);
}

static gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget; (void)data;
    guint mods = event->state & gtk_accelerator_get_default_mod_mask();

    if (mods == GDK_CONTROL_MASK && event->keyval == GDK_KEY_l) {
        gtk_widget_grab_focus(url_entry);
        gtk_editable_select_region(GTK_EDITABLE(url_entry), 0, -1);
        return TRUE;
    }
    if (mods == GDK_CONTROL_MASK && event->keyval == GDK_KEY_r) {
        webkit_web_view_reload(WEBKIT_WEB_VIEW(webview));
        return TRUE;
    }
    if (mods == GDK_MOD1_MASK && event->keyval == GDK_KEY_Left) {
        on_back_clicked(NULL, NULL);
        return TRUE;
    }
    if (mods == GDK_MOD1_MASK && event->keyval == GDK_KEY_Right) {
        on_forward_clicked(NULL, NULL);
        return TRUE;
    }
    if (event->keyval == GDK_KEY_F11) {
        is_fullscreen = !is_fullscreen;
        if (is_fullscreen) gtk_window_fullscreen(GTK_WINDOW(window));
        else gtk_window_unfullscreen(GTK_WINDOW(window));
        return TRUE;
    }
    if (event->keyval == GDK_KEY_Escape && is_fullscreen) {
        is_fullscreen = FALSE;
        gtk_window_unfullscreen(GTK_WINDOW(window));
        return TRUE;
    }
    return FALSE;
}

static void activate(GtkApplication *app, gpointer data) {
    const char *start_url = (const char *)data;

    window = gtk_application_window_new(app);
    gtk_window_set_default_size(GTK_WINDOW(window), 1280, 820);
    gtk_window_set_title(GTK_WINDOW(window), "1MB WebView");

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), box);

    /* Toolbar */
    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_container_set_border_width(GTK_CONTAINER(toolbar), 4);

    GtkWidget *brand = gtk_label_new("1MB WEBVIEW");
    gtk_widget_set_margin_end(brand, 6);
    gtk_box_pack_start(GTK_BOX(toolbar), brand, FALSE, FALSE, 0);

    back_btn = gtk_button_new_with_label("←");
    forward_btn = gtk_button_new_with_label("→");
    GtkWidget *reload_btn = gtk_button_new_with_label("⟳");
    GtkWidget *go_btn = gtk_button_new_with_label("Go");
    url_entry = gtk_entry_new();

    gtk_widget_set_tooltip_text(back_btn, "Back (Alt+Left)");
    gtk_widget_set_tooltip_text(forward_btn, "Forward (Alt+Right)");
    gtk_widget_set_tooltip_text(reload_btn, "Reload (Ctrl+R)");
    gtk_widget_set_tooltip_text(url_entry, "URL or search (Ctrl+L)");
    gtk_entry_set_placeholder_text(GTK_ENTRY(url_entry), "Search or enter address");

    gtk_box_pack_start(GTK_BOX(toolbar), back_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), forward_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), reload_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), url_entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), go_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), toolbar, FALSE, FALSE, 0);

    progress = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(progress), FALSE);
    gtk_widget_set_size_request(progress, -1, 3);
    gtk_box_pack_start(GTK_BOX(box), progress, FALSE, FALSE, 0);
    gtk_widget_hide(progress);

    /* Web view */
    webview = webkit_web_view_new();
    gtk_box_pack_start(GTK_BOX(box), webview, TRUE, TRUE, 0);

    WebKitSettings *settings = webkit_web_view_get_settings(WEBKIT_WEB_VIEW(webview));
    webkit_settings_set_enable_javascript(settings, TRUE);
    webkit_settings_set_enable_webgl(settings, TRUE);
    webkit_settings_set_enable_webaudio(settings, TRUE);
    webkit_settings_set_media_playback_requires_user_gesture(settings, FALSE);
    webkit_settings_set_enable_developer_extras(settings, TRUE);
    webkit_settings_set_hardware_acceleration_policy(
        settings, WEBKIT_HARDWARE_ACCELERATION_POLICY_ALWAYS);

    /* Status line */
    status = gtk_label_new("");
    gtk_label_set_ellipsize(GTK_LABEL(status), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_xalign(GTK_LABEL(status), 0.0f);
    gtk_widget_set_margin_start(status, 6);
    gtk_widget_set_margin_end(status, 6);
    gtk_widget_set_margin_top(status, 2);
    gtk_widget_set_margin_bottom(status, 2);
    gtk_box_pack_start(GTK_BOX(box), status, FALSE, FALSE, 0);

    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_back_clicked), NULL);
    g_signal_connect(forward_btn, "clicked", G_CALLBACK(on_forward_clicked), NULL);
    g_signal_connect(reload_btn, "clicked", G_CALLBACK(on_reload_clicked), NULL);
    g_signal_connect(go_btn, "clicked", G_CALLBACK(on_go_clicked), NULL);
    g_signal_connect(url_entry, "activate", G_CALLBACK(on_url_activate), NULL);

    g_signal_connect(webview, "load-changed", G_CALLBACK(on_load_changed), NULL);
    g_signal_connect(webview, "notify::uri", G_CALLBACK(on_uri_changed), NULL);
    g_signal_connect(webview, "notify::title", G_CALLBACK(on_title_changed), NULL);
    g_signal_connect(webview, "decide-policy", G_CALLBACK(on_decide_policy), NULL);
    g_signal_connect(webview, "create", G_CALLBACK(on_create), NULL);
    g_signal_connect(webview, "permission-request", G_CALLBACK(on_permission_request), NULL);
    g_signal_connect(webkit_web_view_get_context(WEBKIT_WEB_VIEW(webview)),
                     "download-started", G_CALLBACK(on_download_started), NULL);
    g_signal_connect(webview, "mouse-target-changed", G_CALLBACK(on_mouse_target_changed), NULL);
    g_signal_connect(webview, "load-failed", G_CALLBACK(on_load_failed), NULL);
    g_signal_connect(window, "key-press-event", G_CALLBACK(on_key_press), NULL);

    gtk_widget_show_all(window);
    gtk_widget_hide(progress);
    gtk_window_present(GTK_WINDOW(window));

    navigate((start_url && *start_url) ? start_url : "https://www.youtube.com/");
}

int main(int argc, char **argv) {
    const char *start_url = (argc > 1) ? argv[1] : "https://www.youtube.com/";

    GtkApplication *app = gtk_application_new(
        "io.rythamo.webview", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), (gpointer)start_url);

    /* Do not let GtkApplication treat the URL as a file argument. */
    char *app_argv[] = { argv[0], NULL };
    int status_code = g_application_run(G_APPLICATION(app), 1, app_argv);
    g_object_unref(app);
    return status_code;
}
