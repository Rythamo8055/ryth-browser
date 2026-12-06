/*
 * Ryth — a small Search-like Linux browser shell.
 *
 * System engine: WebKitGTK 4.1 (shared runtime). Our binary is the UI,
 * tabs, reader, adblock, history, bookmarks, downloads and commands.
 */

#define _GNU_SOURCE
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <gdk/gdkkeysyms.h>
#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#endif
#include <cairo.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <glib/gstdio.h>

#define APP_ID "io.rythamo.ryth"
#define APP_NAME "Ryth"
#define APP_SLUG "ryth"
#define LEGACY_SLUG "1mb-webview"

typedef struct {
    GtkWidget *page;          /* GtkPaned */
    WebKitWebView *view;      /* primary */
    WebKitWebView *split;     /* optional */
    GtkWidget *tab_box;
    GtkWidget *title_label;
    GtkWidget *side_row;
    GtkWidget *side_label;
    GtkWidget *side_sub;
    GtkWidget *side_avatar;
    GtkWidget *notebook;
    int space;
    char *url;
    char *title;
    gboolean private;
    gboolean playing;
    gboolean reader;
    gboolean closing;
} Tab;

typedef struct {
    char *name;
    char *color;
    GtkWidget *notebook;
} Space;

typedef struct {
    GtkWidget *window;
    GtkWidget *notebook;
    GtkWidget *sidebar;
    GtkWidget *sidebar_revealer;
    GtkWidget *url_entry;
    GtkWidget *progress;
    GtkWidget *status;
    GtkWidget *find_revealer;
    GtkWidget *find_entry;
    GtkWidget *back_btn;
    GtkWidget *forward_btn;
    GtkWidget *reload_btn;
    GtkWidget *menu_btn;
    GtkWidget *search_btn;
    GtkWidget *sidebar_toggle;
    GtkWidget *floating_toggle;
    GtkWidget *stack;
    GtkWidget *space_btn;
    GtkWidget *space_dot;
    GtkWidget *space_name;
    GtkWidget *split_btn;
    GtkWidget *shield_btn;
    GPtrArray *spaces;
    int active_space;
    char *space_spec;
    char *start_url;
    int saved_space;
    GPtrArray *tabs;
    Tab *active;
    WebKitWebView *active_view;
    GQueue *closed;
    guint status_timer;
    GtkListStore *downloads;
    GtkWidget *downloads_dialog;
    GtkCssProvider *css;
    WebKitUserContentFilter *ad_filter;
    gboolean dark_ui;
    gboolean dark_pages;
    gboolean adblock;
    gboolean yt_adskip;
    gboolean sidebar_on;
    gboolean fullscreen;
    char *search_engine;
    char *home;
} App;

static App app;

static void tab_close(Tab *t);
static Space *space_new(const char *name, const char *color);
static void space_switch(int index);
static void space_update_button(void);
static gboolean on_view_focus(GtkWidget *widget, GdkEventFocus *event, gpointer data);
static void on_sidebar_row(GtkListBox *list, GtkListBoxRow *row, gpointer data);
static void on_tab_close_clicked(GtkButton *button, gpointer data);
static void on_download_started(WebKitWebContext *ctx, WebKitDownload *d, gpointer data);
static void on_switch_page(GtkNotebook *nb, GtkWidget *page, guint n, gpointer data);
static void on_split_clicked(GtkButton *button, gpointer data);
static void on_load_changed(WebKitWebView *v, WebKitLoadEvent ev, gpointer data);
static void on_uri_changed(GObject *obj, GParamSpec *pspec, gpointer data);
static void on_title_changed(GObject *obj, GParamSpec *pspec, gpointer data);
static void on_audio_changed(GObject *obj, GParamSpec *pspec, gpointer data);
static gboolean on_decide_policy(WebKitWebView *v, WebKitPolicyDecision *d,
                                 WebKitPolicyDecisionType type, gpointer data);
static GtkWidget *on_create(WebKitWebView *v, WebKitNavigationAction *a, gpointer d);
static gboolean on_permission(WebKitWebView *v, WebKitPermissionRequest *r, gpointer d);
static void on_mouse_target(WebKitWebView *v, WebKitHitTestResult *hit,
                            guint mods, gpointer data);
static void on_load_failed(WebKitWebView *v, WebKitLoadEvent ev,
                           const char *uri, GError *err, gpointer data);
static void on_history_clicked(GtkButton *b, gpointer d);
static void on_bookmarks_clicked(GtkButton *b, gpointer d);
static void on_downloads_clicked(GtkButton *b, gpointer d);
static void on_settings_clicked(GtkButton *b, gpointer d);
static void on_reader(GtkButton *b, gpointer d);

/* ------------------------------------------------------------------ */
/* paths and small helpers                                            */
/* ------------------------------------------------------------------ */

static void copy_if_missing(const char *src, const char *dst) {
    if (g_file_test(dst, G_FILE_TEST_EXISTS) ||
        !g_file_test(src, G_FILE_TEST_IS_REGULAR))
        return;
    char *data = NULL;
    gsize len = 0;
    if (g_file_get_contents(src, &data, &len, NULL)) {
        g_file_set_contents(dst, data, (gssize)len, NULL);
        g_free(data);
    }
}

static void migrate_file_set(const char *base, const char *old_slug,
                             const char *const *files, guint n_files) {
    char *new_dir = g_build_filename(base, APP_SLUG, NULL);
    char *old_dir = g_build_filename(base, old_slug, NULL);
    g_mkdir_with_parents(new_dir, 0700);
    for (guint i = 0; i < n_files; i++) {
        char *src = g_build_filename(old_dir, files[i], NULL);
        char *dst = g_build_filename(new_dir, files[i], NULL);
        copy_if_missing(src, dst);
        g_free(src);
        g_free(dst);
    }
    g_free(new_dir);
    g_free(old_dir);
}

static void migrate_legacy(void) {
    static const char *config_files[] = { "settings.ini", "site-rules.ini" };
    static const char *data_files[] = { "history.tsv", "bookmarks.tsv" };
    migrate_file_set(g_get_user_config_dir(), "tern", config_files,
                     G_N_ELEMENTS(config_files));
    migrate_file_set(g_get_user_config_dir(), LEGACY_SLUG, config_files,
                     G_N_ELEMENTS(config_files));
    migrate_file_set(g_get_user_data_dir(), "tern", data_files,
                     G_N_ELEMENTS(data_files));
    migrate_file_set(g_get_user_data_dir(), LEGACY_SLUG, data_files,
                     G_N_ELEMENTS(data_files));
}

static char *data_file(const char *name) {
    char *dir = g_build_filename(g_get_user_data_dir(), APP_SLUG, NULL);
    g_mkdir_with_parents(dir, 0700);
    char *path = g_build_filename(dir, name, NULL);
    g_free(dir);
    return path;
}

static char *config_file(const char *name) {
    char *dir = g_build_filename(g_get_user_config_dir(), APP_SLUG, NULL);
    g_mkdir_with_parents(dir, 0700);
    char *path = g_build_filename(dir, name, NULL);
    g_free(dir);
    return path;
}

static char *host_of(const char *url) {
    if (!url) return g_strdup("");
    GUri *uri = g_uri_parse(url, G_URI_FLAGS_NONE, NULL);
    const char *h = uri ? g_uri_get_host(uri) : NULL;
    char *host = g_strdup(h ? h : "");
    if (uri) g_uri_unref(uri);
    return host;
}

static void sanitize_tsv(char *s) {
    if (!s) return;
    for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' ';
}

static char *replace_all(const char *s, const char *old, const char *new) {
    if (!s) return NULL;
    gchar **parts = g_strsplit(s, old, -1);
    char *out = g_strjoinv(new, parts);
    g_strfreev(parts);
    return out;
}

static gboolean is_newtab(const char *url) {
    return url && (!strcmp(url, "about:newtab") ||
                   !strcmp(url, "ryth:newtab") ||
                   !strcmp(url, "tern:newtab") ||
                   !strcmp(url, "1mb:newtab"));
}

/* ------------------------------------------------------------------ */
/* settings and per-site rules (GKeyFile)                             */
/* ------------------------------------------------------------------ */

static GKeyFile *rules_file(void) {
    GKeyFile *kf = g_key_file_new();
    char *path = config_file("site-rules.ini");
    g_key_file_load_from_file(kf, path, G_KEY_FILE_KEEP_COMMENTS, NULL);
    g_free(path);
    return kf;
}

static void rules_save(GKeyFile *kf) {
    char *path = config_file("site-rules.ini");
    gsize len = 0;
    char *data = g_key_file_to_data(kf, &len, NULL);
    g_file_set_contents(path, data, (gssize)len, NULL);
    g_free(data);
    g_free(path);
}

static char *site_get(const char *host, const char *key) {
    GKeyFile *kf = rules_file();
    char *v = g_key_file_get_string(kf, host, key, NULL);
    g_key_file_free(kf);
    return v;
}

static void site_set(const char *host, const char *key, const char *value) {
    if (!host || !*host) return;
    GKeyFile *kf = rules_file();
    if (value && *value) g_key_file_set_string(kf, host, key, value);
    else g_key_file_remove_key(kf, host, key, NULL);
    rules_save(kf);
    g_key_file_free(kf);
}

static void settings_load(void) {
    app.dark_ui = TRUE;
    app.dark_pages = TRUE;
    app.adblock = TRUE;
    app.yt_adskip = FALSE;
    app.sidebar_on = TRUE;
    app.search_engine = g_strdup("duckduckgo");
    app.home = g_strdup("about:newtab");

    GKeyFile *kf = g_key_file_new();
    char *path = config_file("settings.ini");
    if (g_key_file_load_from_file(kf, path, 0, NULL)) {
        if (g_key_file_has_key(kf, "ui", "dark", NULL))
            app.dark_ui = g_key_file_get_boolean(kf, "ui", "dark", NULL);
        if (g_key_file_has_key(kf, "ui", "dark_pages", NULL))
            app.dark_pages = g_key_file_get_boolean(kf, "ui", "dark_pages", NULL);
        if (g_key_file_has_key(kf, "ui", "adblock", NULL))
            app.adblock = g_key_file_get_boolean(kf, "ui", "adblock", NULL);
        if (g_key_file_has_key(kf, "ui", "yt_adskip", NULL))
            app.yt_adskip = g_key_file_get_boolean(kf, "ui", "yt_adskip", NULL);
        if (g_key_file_has_key(kf, "ui", "sidebar", NULL))
            app.sidebar_on = g_key_file_get_boolean(kf, "ui", "sidebar", NULL);
        char *se = g_key_file_get_string(kf, "ui", "search_engine", NULL);
        char *home = g_key_file_get_string(kf, "ui", "home", NULL);
        char *spaces = g_key_file_get_string(kf, "ui", "spaces", NULL);
        if (se) { g_free(app.search_engine); app.search_engine = se; }
        if (home) {
            if (!strcmp(home, "1mb:newtab") || !strcmp(home, "tern:newtab")) {
                g_free(home);
                home = g_strdup("about:newtab");
            }
            g_free(app.home);
            app.home = home;
        }
        if (spaces) {
            char *fixed = replace_all(spaces, "#ff5c8a", "#ff7a4d");
            g_free(spaces);
            g_free(app.space_spec);
            app.space_spec = fixed;
        }
        app.saved_space = g_key_file_get_integer(kf, "ui", "active_space", NULL);
    }
    g_free(path);
    g_key_file_free(kf);
}

static void settings_save(void) {
    GKeyFile *kf = g_key_file_new();
    g_key_file_set_boolean(kf, "ui", "dark", app.dark_ui);
    g_key_file_set_boolean(kf, "ui", "dark_pages", app.dark_pages);
    g_key_file_set_boolean(kf, "ui", "adblock", app.adblock);
    g_key_file_set_boolean(kf, "ui", "yt_adskip", app.yt_adskip);
    g_key_file_set_boolean(kf, "ui", "sidebar", app.sidebar_on);
    g_key_file_set_string(kf, "ui", "search_engine", app.search_engine);
    g_key_file_set_string(kf, "ui", "home", app.home);
    g_key_file_set_integer(kf, "ui", "active_space", app.active_space);
    if (app.spaces) {
        GString *spec = g_string_new("");
        for (guint i = 0; i < app.spaces->len; i++) {
            Space *s = g_ptr_array_index(app.spaces, i);
            g_string_append_printf(spec, "%s|%s;", s->name, s->color);
        }
        g_key_file_set_string(kf, "ui", "spaces", spec->str);
        g_string_free(spec, TRUE);
    }
    char *path = config_file("settings.ini");
    gsize len = 0;
    char *data = g_key_file_to_data(kf, &len, NULL);
    g_file_set_contents(path, data, (gssize)len, NULL);
    g_free(data);
    g_free(path);
    g_key_file_free(kf);
}

/* ------------------------------------------------------------------ */
/* dark UI                                                            */
/* ------------------------------------------------------------------ */

static void apply_ui_theme(void) {
    GtkSettings *s = gtk_settings_get_default();
    g_object_set(s, "gtk-application-prefer-dark-theme", app.dark_ui, NULL);

    if (!app.css) {
        app.css = gtk_css_provider_new();
        gtk_style_context_add_provider_for_screen(
            gdk_screen_get_default(), GTK_STYLE_PROVIDER(app.css),
            GTK_STYLE_PROVIDER_PRIORITY_USER);
    }

    const char *css = app.dark_ui
        ? "window{background:#151519;font-family:'Cantarell','Noto Sans',sans-serif;}"
          ".sidebar{background:#1b1b20;color:#e8e8e8;}"
          ".side-top{background:#1b1b20;}"
          ".side-top button{background:transparent;color:#c8c8d0;border:0;"
          "border-radius:9px;padding:6px 9px;font-size:20px;"
          "min-width:34px;min-height:34px;}"
          ".side-top button:hover{background:#2a2a32;color:#fff;}"
          ".brand{color:#ffb08e;font-size:12px;font-weight:bold;}"
          ".brand-dot{color:#ff7a4d;font-size:10px;}"
          ".topbar{background:#151519;padding:4px;}"
          ".topbar button{background:transparent;color:#c8c8d0;border:0;"
          "border-radius:9px;padding:6px 9px;font-size:20px;"
          "min-width:34px;min-height:34px;}"
          ".topbar button:hover{background:#24242b;color:#fff;}"
          ".pin-row{padding:2px 0;}"
          ".pin-btn{background:#24242b;color:#cfcfd8;border-radius:17px;"
          "min-width:34px;min-height:34px;padding:0;font-weight:bold;font-size:14px;}"
          ".pin-btn:hover{background:#33221b;color:#fff;}"
          ".search-pill{background:#24242b;color:#9a9aa8;border:0;"
          "border-radius:18px;padding:11px 14px;font-size:14px;}"
          ".search-pill:hover{background:#2c2c35;color:#e8e8e8;}"
          ".space-label{color:#ffb08e;font-size:14px;font-weight:bold;}"
          ".space-btn{background:transparent;border:0;border-radius:9px;padding:4px 8px;}"
          ".space-btn:hover{background:#24242b;}"
          ".space-name{font-size:14px;font-weight:bold;color:#e8e8e8;}"
          ".space-chev{color:#8a8a96;font-size:12px;}"
          ".tab-sub{font-size:10px;color:#777;}"
          ".topbar button:checked{background:#33221b;color:#ffb08e;}"
          ".side-title{font-size:11px;font-weight:bold;"
          "color:#8a8a96;margin-bottom:2px;}"
          ".side-footer{background:#1b1b20;}"
          ".side-footer button{background:transparent;color:#9a9aa8;border:0;"
          "border-radius:9px;padding:8px;font-size:20px;"
          "min-width:40px;min-height:36px;}"
          ".side-footer button:hover{background:#2a2a32;color:#fff;}"
          "popover{background:#24242b;border-radius:14px;padding:2px;}"
          "entry{background:#2a2a32;color:#f2f2f2;"
          "border-radius:12px;padding:9px 13px;min-height:36px;font-size:14px;}"
          ".favicon{background:#3a241e;color:#ffb08e;border-radius:15px;"
          "font-weight:bold;font-size:14px;min-width:30px;min-height:30px;}"
          ".tab-close{background:transparent;color:#8a8a96;border:0;padding:0;"
          "opacity:0.45;font-size:16px;min-width:24px;min-height:24px;}"
          ".sidebar row{color:#d8d8d8;border-radius:9px;margin:3px 8px;}"
          ".sidebar row:hover{background:#26262e;}"
          ".sidebar row:hover .tab-close{opacity:1;}"
          ".sidebar row:selected{background:#33221b;color:#fff;}"
          ".floating-toggle{background:rgba(36,36,43,0.86);color:#d8d8d8;"
          "border:0;border-radius:18px;padding:7px 11px;font-size:20px;}"
          ".status{background:#151519;color:#777;font-size:11px;}"
          "notebook tab{background:#222228;color:#d8d8d8;padding:4px 10px;}"
          "notebook tab:checked{background:#33333c;color:#fff;}"
        : "window{background:#f4ece4;font-family:'Cantarell','Noto Sans',sans-serif;}"
          ".sidebar{background:#fbf5ee;color:#2b2b33;}"
          ".side-top{background:#fbf5ee;}"
          ".side-top button{background:transparent;color:#555;border:0;"
          "border-radius:9px;padding:6px 9px;font-size:20px;"
          "min-width:34px;min-height:34px;}"
          ".side-top button:hover{background:#eee3d7;color:#111;}"
          ".brand{color:#b3471f;font-size:12px;font-weight:bold;}"
          ".brand-dot{color:#d9622f;font-size:10px;}"
          ".topbar{background:#f4ece4;padding:4px;}"
          ".topbar button{background:transparent;color:#555;border:0;"
          "border-radius:9px;padding:6px 9px;font-size:20px;"
          "min-width:34px;min-height:34px;}"
          ".topbar button:hover{background:#eee3d7;color:#111;}"
          ".pin-row{padding:2px 0;}"
          ".pin-btn{background:#efe4d8;color:#555;border-radius:17px;"
          "min-width:34px;min-height:34px;padding:0;font-weight:bold;font-size:14px;}"
          ".pin-btn:hover{background:#f7d9c9;color:#111;}"
          ".search-pill{background:#efe4d8;color:#777;border:0;"
          "border-radius:18px;padding:11px 14px;font-size:14px;}"
          ".search-pill:hover{background:#e7d8c8;color:#222;}"
          ".space-label{color:#b3471f;font-size:14px;font-weight:bold;}"
          ".space-btn{background:transparent;border:0;border-radius:9px;padding:4px 8px;}"
          ".space-btn:hover{background:#efe3d8;}"
          ".space-name{font-size:14px;font-weight:bold;color:#222;}"
          ".space-chev{color:#888;font-size:12px;}"
          ".tab-sub{font-size:10px;color:#888;}"
          ".topbar button:checked{background:#f7d9c9;color:#b3471f;}"
          ".side-title{font-size:11px;font-weight:bold;"
          "color:#888;margin-bottom:2px;}"
          ".side-footer{background:#fbf5ee;}"
          ".side-footer button{background:transparent;color:#777;border:0;"
          "border-radius:9px;padding:8px;font-size:20px;"
          "min-width:40px;min-height:36px;}"
          ".side-footer button:hover{background:#eee3d7;color:#111;}"
          "popover{background:#fffaf4;border-radius:14px;padding:2px;}"
          "entry{background:#fff;color:#111;"
          "border-radius:12px;padding:9px 13px;min-height:36px;font-size:14px;}"
          ".favicon{background:#f7d9c9;color:#b3471f;border-radius:15px;"
          "font-weight:bold;font-size:14px;min-width:30px;min-height:30px;}"
          ".tab-close{background:transparent;color:#888;border:0;padding:0;"
          "opacity:0.45;font-size:16px;min-width:24px;min-height:24px;}"
          ".sidebar row{color:#333;border-radius:9px;margin:3px 8px;}"
          ".sidebar row:hover{background:#efe3d8;}"
          ".sidebar row:hover .tab-close{opacity:1;}"
          ".sidebar row:selected{background:#f7d9c9;color:#222;}"
          ".floating-toggle{background:rgba(255,250,244,0.9);color:#555;"
          "border:0;border-radius:18px;padding:7px 11px;font-size:20px;}"
          ".status{background:#f4ece4;color:#888;font-size:11px;}"
          "notebook tab{background:#eee3d7;color:#333;padding:4px 10px;}"
          "notebook tab:checked{background:#f7d9c9;color:#111;}";

    gtk_css_provider_load_from_data(app.css, css, -1, NULL);
}

/* ------------------------------------------------------------------ */
/* page style: dark pages, per-site CSS, hidden elements              */
/* ------------------------------------------------------------------ */

static void apply_page_css(Tab *t, WebKitWebView *v) {
    if (!t || !v) return;

    char *host = host_of(t->url);
    char *site_css = site_get(host, "css");
    char *hide = site_get(host, "hide");
    char *zoom = site_get(host, "zoom");

    GString *css = g_string_new("");
    if (app.dark_pages) {
        g_string_append(css,
            "html{background:#111!important;color:#ddd!important;}"
            "body{background:#111!important;color:#ddd!important;}"
            "a{color:#8ab4f8!important;}"
            "input,textarea,select{background:#222!important;color:#eee!important;}"
            "img,video,picture,canvas,svg{filter:none!important;}");
    }
    if (site_css && *site_css) g_string_append(css, site_css);

    if (host && (strstr(host, "youtube.com") || strstr(host, "youtu.be"))) {
        g_string_append(css,
            "ytd-promoted-sparkles-web-renderer,"
            "ytd-display-ad-renderer,"
            "ytd-promoted-video-renderer,"
            "ytd-ad-slot-renderer,"
            "ytd-in-feed-ad-layout-renderer,"
            "ytd-banner-promo-renderer,"
            "#masthead-ad,#player-ads,"
            ".ytp-ad-overlay-container,"
            ".ytp-ad-image-overlay,"
            "ytd-engagement-panel-section-list-renderer[target-id=\"engagement-panel-ads\"]"
            "{display:none!important;}");
    }

    if (hide && *hide) {
        gchar **parts = g_strsplit(hide, ";;", -1);
        for (int i = 0; parts[i]; i++) {
            if (*parts[i]) {
                g_string_append(css, parts[i]);
                g_string_append(css, "{display:none!important;}");
            }
        }
        g_strfreev(parts);
    }

    if (css->len) {
        char *b64 = g_base64_encode((const guchar *)css->str, css->len);
        char *js = g_strdup_printf(
            "(function(){var s=document.getElementById('__ryth_style');"
            "if(!s){s=document.createElement('style');s.id='__ryth_style';"
            "(document.head||document.documentElement).appendChild(s);}"
            "s.textContent=atob('%s');})();", b64);
        webkit_web_view_evaluate_javascript(v, js, -1, NULL, NULL, NULL, NULL, NULL);
        g_free(js);
        g_free(b64);
    }

    if (zoom && *zoom) {
        double z = g_ascii_strtod(zoom, NULL);
        if (z >= 0.25 && z <= 5.0) webkit_web_view_set_zoom_level(v, z);
    } else {
        webkit_web_view_set_zoom_level(v, 1.0);
    }

    if (t->reader) {
        /* Re-apply reader after a navigation. */
    }

    g_free(host);
    g_free(site_css);
    g_free(hide);
    g_free(zoom);
    g_string_free(css, TRUE);
}

/* Document-start scriptlet: prune YouTube ad placements before the player
 * reads them, and remove sponsored cards. This is the uBO-style approach;
 * it is not a full filter-list engine. */
static const char *YT_BLOCK_JS =
    "(function(){"
    "if(!/(^|\\.)youtube\\.com$/.test(location.hostname))return;"
    "function prune(o){if(!o||typeof o!=='object')return o;try{"
    "delete o.adPlacements;delete o.playerAds;delete o.adSlots;"
    "delete o.adBreakHeartbeatParams;delete o.adBreakParams;"
    "if(o.playerResponse)prune(o.playerResponse);"
    "if(o.response)prune(o.response);"
    "}catch(e){}return o;}"
    "try{var _yt;Object.defineProperty(window,'ytInitialPlayerResponse',{"
    "configurable:true,get:function(){return _yt;},"
    "set:function(v){_yt=prune(v);}});}catch(e){}"
    "var of=window.fetch;"
    "if(of)window.fetch=function(input,init){"
    "var url=(typeof input==='string')?input:(input&&input.url)||'';"
    "return of.apply(this,arguments).then(function(r){"
    "if(url.indexOf('/youtubei/v1/player')>=0){"
    "return r.clone().json().then(function(j){"
    "var h=new Headers(r.headers);"
    "return new Response(JSON.stringify(prune(j)),"
    "{status:r.status,statusText:r.statusText,headers:h});"
    "}).catch(function(){return r;});}"
    "return r;});};"
    "new MutationObserver(function(){"
    "document.querySelectorAll('ytd-promoted-sparkles-web-renderer,"
    "ytd-display-ad-renderer,ytd-ad-slot-renderer,#masthead-ad,"
    ".ytp-ad-overlay-container').forEach(function(e){e.remove();});"
    "}).observe(document.documentElement,{childList:true,subtree:true});"
    "})();";

static const char *YT_SKIP_JS =
    "(function(){if(window.__rythYtSkip)return;window.__rythYtSkip=true;"
    "setInterval(function(){"
    "var p=document.querySelector('.ad-showing');"
    "var v=document.querySelector('video');"
    "if(p&&v&&isFinite(v.duration)&&v.duration>0){v.currentTime=v.duration;}"
    "var b=document.querySelector('.ytp-ad-skip-button,.ytp-skip-ad-button,"
    ".ytp-ad-skip-button-modern,.ytp-skip-ad-button-modern');"
    "if(b)b.click();"
    "},700);})();";

static void maybe_youtube_adskip(Tab *t) {
    if (!app.yt_adskip || !t || !t->url) return;
    char *host = host_of(t->url);
    if (host && strstr(host, "youtube.com")) {
        webkit_web_view_evaluate_javascript(t->view, YT_SKIP_JS, -1, NULL, NULL,
                                            NULL, NULL, NULL);
    }
    g_free(host);
}

/* ------------------------------------------------------------------ */
/* ad blocking                                                        */
/* ------------------------------------------------------------------ */

static const char *AD_FILTER_JSON =
    "["
    "{\"trigger\":{\"url-filter\":\".*doubleclick\\\\.net.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*googlesyndication\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*adservice\\\\.google\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*taboola\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*outbrain\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*criteo\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*googleads\\\\.g\\\\.doubleclick\\\\.net.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*googletagservices\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*google-analytics\\\\.com.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*youtube\\\\.com/api/stats/ads.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*youtube\\\\.com/pagead/.*\"},\"action\":{\"type\":\"block\"}},"
    "{\"trigger\":{\"url-filter\":\".*\"},\"action\":{\"type\":\"css-display-none\","
    "\"selector\":\".ad,.ads,.advert,.advertisement,[id^=\\\"google_ads\\\"],"
    "[class*=\\\"sponsored\\\"]\"}}"
    "]";

static void on_filter_saved(GObject *source, GAsyncResult *res, gpointer data) {
    (void)data;
    GError *err = NULL;
    WebKitUserContentFilter *filter =
        webkit_user_content_filter_store_save_finish(
            WEBKIT_USER_CONTENT_FILTER_STORE(source), res, &err);
    if (!filter) {
        g_warning("adblock filter failed: %s", err ? err->message : "unknown");
        if (err) g_error_free(err);
        return;
    }
    app.ad_filter = filter;
    for (guint i = 0; i < app.tabs->len; i++) {
        Tab *t = g_ptr_array_index(app.tabs, i);
        if (app.adblock) {
            WebKitUserContentManager *ucm =
                webkit_web_view_get_user_content_manager(t->view);
            webkit_user_content_manager_add_filter(ucm, filter);
        }
    }
}

static void adblock_init(void) {
    char *dir = g_build_filename(g_get_user_cache_dir(), APP_SLUG, "filters", NULL);
    g_mkdir_with_parents(dir, 0700);
    WebKitUserContentFilterStore *store =
        webkit_user_content_filter_store_new(dir);

    /* A full WebKit content-blocker JSON list can be dropped in here.
       This keeps the binary tiny while allowing uBO/EasyList-size data. */
    char *custom_path = config_file("adblock.json");
    char *json = NULL;
    gsize len = 0;
    if (!g_file_get_contents(custom_path, &json, &len, NULL)) {
        json = g_strdup(AD_FILTER_JSON);
        len = strlen(json);
    }
    g_free(custom_path);

    GBytes *bytes = g_bytes_new_take(json, len);
    webkit_user_content_filter_store_save(store, "ads", bytes, NULL,
                                          on_filter_saved, NULL);
    g_bytes_unref(bytes);
    g_object_unref(store);
    g_free(dir);
}

static void adblock_apply(Tab *t) {
    if (!app.ad_filter || !t) return;
    WebKitUserContentManager *ucm =
        webkit_web_view_get_user_content_manager(t->view);
    if (app.adblock) webkit_user_content_manager_add_filter(ucm, app.ad_filter);
    else webkit_user_content_manager_remove_filter(ucm, app.ad_filter);
}

/* ------------------------------------------------------------------ */
/* history / bookmarks                                                */
/* ------------------------------------------------------------------ */

static void history_add(const char *url, const char *title) {
    if (!url || is_newtab(url) || g_str_has_prefix(url, "file://")) return;
    char *path = data_file("history.tsv");
    FILE *f = fopen(path, "a");
    if (f) {
        char *t = g_strdup(title ? title : "");
        char *u = g_strdup(url);
        sanitize_tsv(t); sanitize_tsv(u);
        fprintf(f, "%ld\t%s\t%s\n", (long)time(NULL), u, t);
        fclose(f);
        g_free(t); g_free(u);
    }
    g_free(path);
}

static void bookmark_toggle(const char *url, const char *title) {
    if (!url || is_newtab(url)) return;
    char *path = data_file("bookmarks.tsv");
    char *data = NULL;
    gsize len = 0;
    GString *out = g_string_new("");
    gboolean removed = FALSE;

    if (g_file_get_contents(path, &data, &len, NULL)) {
        gchar **lines = g_strsplit(data, "\n", -1);
        for (int i = 0; lines[i]; i++) {
            if (!*lines[i]) continue;
            gchar **p = g_strsplit(lines[i], "\t", 2);
            if (p[0] && !strcmp(p[0], url)) {
                removed = TRUE;
            } else if (lines[i] && *lines[i]) {
                g_string_append(out, lines[i]);
                g_string_append_c(out, '\n');
            }
            g_strfreev(p);
        }
        g_strfreev(lines);
        g_free(data);
    }

    if (!removed) {
        char *t = g_strdup(title ? title : url);
        sanitize_tsv(t);
        g_string_append_printf(out, "%s\t%s\n", url, t);
        g_free(t);
    }
    g_file_set_contents(path, out->str, (gssize)out->len, NULL);
    g_string_free(out, TRUE);
    g_free(path);
    gtk_label_set_text(GTK_LABEL(app.status),
                       removed ? "Bookmark removed" : "Bookmarked");
}

/* ------------------------------------------------------------------ */
/* tabs                                                              */
/* ------------------------------------------------------------------ */

static Tab *tab_from_view(WebKitWebView *v) {
    return g_object_get_data(G_OBJECT(v), "tab");
}

static void update_window_title(Tab *t) {
    if (!app.window) return;
    char *s;
    if (!t || is_newtab(t->url) || !t->title || !*t->title)
        s = g_strdup(APP_NAME);
    else
        s = g_strdup_printf("%s — %s", t->title, APP_NAME);
    gtk_window_set_title(GTK_WINDOW(app.window), s);
    g_free(s);
}

static void tab_update_label(Tab *t) {
    if (!t) return;
    const char *title = (t->title && *t->title) ? t->title : "New Tab";
    char *label = t->playing ? g_strdup_printf("♪ %s", title) : g_strdup(title);
    if (t->title_label) gtk_label_set_text(GTK_LABEL(t->title_label), label);
    if (t->side_label) gtk_label_set_text(GTK_LABEL(t->side_label), label);
    if (t->side_sub) {
        char *host = host_of(t->url);
        gtk_label_set_text(GTK_LABEL(t->side_sub),
                           (host && *host) ? host : "Start page");
        g_free(host);
    }
    if (t->side_avatar) {
        char buf[8] = { 0 };
        gunichar ch = g_utf8_get_char(title);
        if (ch) g_unichar_to_utf8(g_unichar_toupper(ch), buf);
        gtk_label_set_text(GTK_LABEL(t->side_avatar), buf[0] ? buf : "•");
    }
    g_free(label);
}

static void tab_update_url(Tab *t, const char *url) {
    if (!t) return;
    g_free(t->url);
    t->url = g_strdup(url ? url : "");
}

static gboolean clear_status(gpointer data) {
    (void)data;
    app.status_timer = 0;
    if (app.status) {
        gtk_label_set_text(GTK_LABEL(app.status), "");
        gtk_widget_hide(app.status);
    }
    return G_SOURCE_REMOVE;
}

static void set_status(const char *msg) {
    if (!app.status) return;
    if (app.status_timer) {
        g_source_remove(app.status_timer);
        app.status_timer = 0;
    }
    gtk_label_set_text(GTK_LABEL(app.status), msg ? msg : "");
    if (msg && *msg) {
        gtk_widget_show(app.status);
        app.status_timer = g_timeout_add_seconds(5, clear_status, NULL);
    } else {
        gtk_widget_hide(app.status);
    }
}

static void set_url_entry(const char *url) {
    if (!app.url_entry) return;
    gtk_entry_set_text(GTK_ENTRY(app.url_entry), url ? url : "");
}

static void update_nav(void) {
    WebKitWebView *v = app.active_view;
    if (!v) return;
    gtk_widget_set_sensitive(app.back_btn, webkit_web_view_can_go_back(v));
    gtk_widget_set_sensitive(app.forward_btn, webkit_web_view_can_go_forward(v));
}

static void tab_load(Tab *t, const char *url);

static void on_hide_message(WebKitUserContentManager *ucm,
                            WebKitJavascriptResult *result,
                            gpointer data) {
    (void)data;
    Tab *t = g_object_get_data(G_OBJECT(ucm), "tab");
    if (!t || t->closing) return;
    JSCValue *value = webkit_javascript_result_get_js_value(result);
    char *selector = value ? jsc_value_to_string(value) : NULL;
    if (selector && *selector) {
        char *host = host_of(t->url);
        char *old = site_get(host, "hide");
        char *next = (old && *old) ? g_strdup_printf("%s;;%s", old, selector)
                                   : g_strdup(selector);
        site_set(host, "hide", next);
        g_free(host); g_free(old); g_free(next);
        set_status("Element hidden");
        apply_page_css(t, t->view);
    }
    g_free(selector);
}

static void setup_view(Tab *t, WebKitWebView *v) {
    g_object_set_data(G_OBJECT(v), "tab", t);

    WebKitSettings *s = webkit_web_view_get_settings(v);
    webkit_settings_set_enable_javascript(s, TRUE);
    webkit_settings_set_enable_webgl(s, TRUE);
    webkit_settings_set_enable_webaudio(s, TRUE);
    webkit_settings_set_media_playback_requires_user_gesture(s, FALSE);
    webkit_settings_set_enable_developer_extras(s, TRUE);
    webkit_settings_set_hardware_acceleration_policy(
        s, WEBKIT_HARDWARE_ACCELERATION_POLICY_ALWAYS);

    WebKitUserContentManager *ucm = webkit_web_view_get_user_content_manager(v);
    g_object_set_data(G_OBJECT(ucm), "tab", t);
    webkit_user_content_manager_register_script_message_handler(ucm, "hidePicker");
    g_signal_connect(ucm, "script-message-received::hidePicker",
                     G_CALLBACK(on_hide_message), NULL);

    WebKitUserScript *yt_block = webkit_user_script_new(
        YT_BLOCK_JS,
        WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
        WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START,
        NULL, NULL);
    webkit_user_content_manager_add_script(ucm, yt_block);
    webkit_user_script_unref(yt_block);

    g_signal_connect(v, "focus-in-event", G_CALLBACK(on_view_focus), NULL);
    g_signal_connect(v, "load-changed", G_CALLBACK(on_load_changed), NULL);
    g_signal_connect(v, "notify::uri", G_CALLBACK(on_uri_changed), NULL);
    g_signal_connect(v, "notify::title", G_CALLBACK(on_title_changed), NULL);
    g_signal_connect(v, "notify::is-playing-audio", G_CALLBACK(on_audio_changed), NULL);
    g_signal_connect(v, "decide-policy", G_CALLBACK(on_decide_policy), NULL);
    g_signal_connect(v, "create", G_CALLBACK(on_create), NULL);
    g_signal_connect(v, "permission-request", G_CALLBACK(on_permission), NULL);
    g_signal_connect(v, "mouse-target-changed", G_CALLBACK(on_mouse_target), NULL);
    g_signal_connect(v, "load-failed", G_CALLBACK(on_load_failed), NULL);
}

static gboolean on_view_focus(GtkWidget *widget, GdkEventFocus *event, gpointer data) {
    (void)event; (void)data;
    WebKitWebView *view = WEBKIT_WEB_VIEW(widget);
    Tab *tab = tab_from_view(view);
    if (tab && !tab->closing) {
        app.active = tab;
        app.active_view = view;
        update_window_title(tab);
        set_url_entry(tab->url);
        update_nav();
    }
    return FALSE;
}

static Tab *tab_new(const char *url, gboolean private) {
    Tab *t = g_new0(Tab, 1);
    t->private = private;
    t->space = app.active_space;
    t->notebook = app.notebook;
    t->page = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    if (private) {
        WebKitWebContext *ctx = webkit_web_context_new_ephemeral();
        t->view = WEBKIT_WEB_VIEW(webkit_web_view_new_with_context(ctx));
        g_object_unref(ctx);
    } else {
        t->view = WEBKIT_WEB_VIEW(webkit_web_view_new());
    }

    setup_view(t, t->view);
    if (private) {
        g_signal_connect(webkit_web_view_get_context(t->view),
                         "download-started", G_CALLBACK(on_download_started), NULL);
    }
    gtk_box_pack_start(GTK_BOX(t->page), GTK_WIDGET(t->view), TRUE, TRUE, 0);

    GtkWidget *tab_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *label = gtk_label_new("New Tab");
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(label), 20);
    GtkWidget *close = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(close), GTK_RELIEF_NONE);
    gtk_widget_set_size_request(close, 22, 22);
    gtk_box_pack_start(GTK_BOX(tab_box), label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tab_box), close, FALSE, FALSE, 0);
    t->tab_box = tab_box;
    t->title_label = label;

    gtk_notebook_append_page(GTK_NOTEBOOK(t->notebook), t->page, tab_box);
    gtk_widget_show_all(t->page);
    gtk_widget_show_all(tab_box);

    /* sidebar row: letter avatar + title + close */
    GtkWidget *row = gtk_list_box_row_new();
    GtkWidget *row_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *avatar = gtk_label_new("N");
    gtk_widget_set_size_request(avatar, 30, 30);
    gtk_widget_set_valign(avatar, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(avatar), "favicon");
    GtkWidget *text_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(text_box, TRUE);
    GtkWidget *row_label = gtk_label_new("New Tab");
    gtk_label_set_xalign(GTK_LABEL(row_label), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(row_label), PANGO_ELLIPSIZE_END);
    GtkWidget *row_sub = gtk_label_new("Start page");
    gtk_label_set_xalign(GTK_LABEL(row_sub), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(row_sub), PANGO_ELLIPSIZE_END);
    gtk_style_context_add_class(gtk_widget_get_style_context(row_sub), "tab-sub");
    gtk_box_pack_start(GTK_BOX(text_box), row_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(text_box), row_sub, FALSE, FALSE, 0);
    GtkWidget *row_close = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(row_close), GTK_RELIEF_NONE);
    gtk_widget_set_size_request(row_close, 26, 26);
    gtk_style_context_add_class(gtk_widget_get_style_context(row_close), "tab-close");
    gtk_box_pack_start(GTK_BOX(row_box), avatar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row_box), text_box, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(row_box), row_close, FALSE, FALSE, 0);
    gtk_widget_set_margin_start(row_box, 8);
    gtk_widget_set_margin_end(row_box, 6);
    gtk_widget_set_margin_top(row_box, 6);
    gtk_widget_set_margin_bottom(row_box, 6);
    gtk_container_add(GTK_CONTAINER(row), row_box);
    gtk_list_box_insert(GTK_LIST_BOX(app.sidebar), row, -1);
    gtk_widget_show_all(row);
    t->side_row = row;
    t->side_label = row_label;
    t->side_sub = row_sub;
    t->side_avatar = avatar;
    g_signal_connect(row_close, "clicked", G_CALLBACK(on_tab_close_clicked), t);
    g_object_set_data(G_OBJECT(row), "tab", t);
    g_object_set_data(G_OBJECT(t->page), "tab", t);

    g_signal_connect(close, "clicked", G_CALLBACK(on_tab_close_clicked), t);

    g_ptr_array_add(app.tabs, t);
    int page = gtk_notebook_page_num(GTK_NOTEBOOK(t->notebook), t->page);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(t->notebook), page);
    app.active = t;
    app.active_view = t->view;

    adblock_apply(t);
    tab_load(t, url);
    return t;
}

static gboolean free_tab_idle(gpointer data) {
    Tab *t = (Tab *)data;
    g_free(t->url);
    g_free(t->title);
    g_free(t);
    return G_SOURCE_REMOVE;
}

static void tab_close(Tab *t) {
    if (!t || t->closing) return;
    t->closing = TRUE;
    if (!t->private && t->url && *t->url && !is_newtab(t->url)) {
        g_queue_push_head(app.closed, g_strdup(t->url));
        while (g_queue_get_length(app.closed) > 20)
            g_free(g_queue_pop_tail(app.closed));
    }
    int sp = t->space;
    int n = gtk_notebook_page_num(GTK_NOTEBOOK(t->notebook), t->page);
    if (n >= 0) gtk_notebook_remove_page(GTK_NOTEBOOK(t->notebook), n);
    if (t->side_row) {
        g_object_set_data(G_OBJECT(t->side_row), "tab", NULL);
        gtk_widget_destroy(t->side_row);
        t->side_row = NULL;
    }
    g_ptr_array_remove(app.tabs, t);
    g_idle_add(free_tab_idle, t);

    if (app.tabs->len == 0) {
        gtk_window_close(GTK_WINDOW(app.window));
        return;
    }
    if (sp == app.active_space) {
        int cur = gtk_notebook_get_current_page(GTK_NOTEBOOK(app.notebook));
        if (cur < 0) {
            tab_new(app.home, FALSE);
            return;
        }
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app.notebook), cur);
        Tab *nt = page ? g_object_get_data(G_OBJECT(page), "tab") : NULL;
        app.active = nt;
        app.active_view = nt ? nt->view : NULL;
        update_window_title(nt);
        set_url_entry(nt ? nt->url : "");
        update_nav();
    }
}

static Space *space_new(const char *name, const char *color) {
    Space *s = g_new0(Space, 1);
    s->name = g_strdup(name);
    s->color = g_strdup(color);
    s->notebook = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(s->notebook), TRUE);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(s->notebook), FALSE);
    g_signal_connect(s->notebook, "switch-page",
                     G_CALLBACK(on_switch_page), NULL);
    if (!app.spaces) app.spaces = g_ptr_array_new();
    g_ptr_array_add(app.spaces, s);
    gtk_notebook_set_show_tabs(GTK_NOTEBOOK(s->notebook), !app.sidebar_on);
    if (app.stack) {
        char *id = g_strdup_printf("space-%u", app.spaces->len);
        gtk_stack_add_named(GTK_STACK(app.stack), s->notebook, id);
        g_free(id);
    }
    return s;
}

static void sync_notebook_tabs(void) {
    if (!app.spaces) return;
    for (guint i = 0; i < app.spaces->len; i++) {
        Space *s = g_ptr_array_index(app.spaces, i);
        if (s && s->notebook)
            gtk_notebook_set_show_tabs(GTK_NOTEBOOK(s->notebook),
                                       !app.sidebar_on);
    }
}

static void space_update_button(void) {
    if (!app.spaces || app.active_space < 0 ||
        app.active_space >= (int)app.spaces->len) return;
    Space *s = g_ptr_array_index(app.spaces, app.active_space);
    if (app.space_dot) {
        char *markup = g_strdup_printf("<span foreground='%s'>●</span>",
                                       s->color ? s->color : "#ff7a4d");
        gtk_label_set_markup(GTK_LABEL(app.space_dot), markup);
        g_free(markup);
    }
    if (app.space_name) gtk_label_set_text(GTK_LABEL(app.space_name), s->name);
}

static void space_switch(int index) {
    if (!app.spaces || index < 0 || index >= (int)app.spaces->len) return;
    Space *s = g_ptr_array_index(app.spaces, index);
    app.active_space = index;
    app.notebook = s->notebook;
    sync_notebook_tabs();
    if (app.stack) gtk_stack_set_visible_child(GTK_STACK(app.stack), s->notebook);

    for (guint i = 0; i < app.tabs->len; i++) {
        Tab *t = g_ptr_array_index(app.tabs, i);
        if (t->side_row && !t->closing)
            gtk_widget_set_visible(t->side_row, t->space == index);
    }
    space_update_button();

    int cur = gtk_notebook_get_current_page(GTK_NOTEBOOK(s->notebook));
    if (cur < 0) {
        tab_new(app.start_url ? app.start_url : app.home, FALSE);
        if (app.start_url) {
            g_free(app.start_url);
            app.start_url = NULL;
        }
        return;
    }
    GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(s->notebook), cur);
    Tab *t = page ? g_object_get_data(G_OBJECT(page), "tab") : NULL;
    app.active = t;
    app.active_view = t ? t->view : NULL;
    update_window_title(t);
    set_url_entry(t ? t->url : "");
    update_nav();
    set_status(s->name);
    settings_save();
}

static void on_tab_close_clicked(GtkButton *button, gpointer data) {
    (void)button;
    Tab *t = (Tab *)data;
    if (!t || t->closing) return;
    tab_close(t);
}

static void on_sidebar_row(GtkListBox *list, GtkListBoxRow *row, gpointer data) {
    (void)list; (void)data;
    Tab *tab = g_object_get_data(G_OBJECT(row), "tab");
    if (tab && !tab->closing) {
        if (tab->space != app.active_space) space_switch(tab->space);
        int n = gtk_notebook_page_num(GTK_NOTEBOOK(tab->notebook), tab->page);
        gtk_notebook_set_current_page(GTK_NOTEBOOK(tab->notebook), n);
    }
}

static void on_switch_page(GtkNotebook *nb, GtkWidget *page, guint n, gpointer data) {
    (void)n; (void)data;
    if (nb != GTK_NOTEBOOK(app.notebook)) return;
    Tab *t = g_object_get_data(G_OBJECT(page), "tab");
    if (t && !t->closing) {
        app.active = t;
        app.active_view = t->view;
        update_window_title(t);
        set_url_entry(t->url);
        update_nav();
    }
}



static void on_split_clicked(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    Tab *t = app.active;
    if (!t || t->closing) return;
    if (t->split) {
        gtk_widget_destroy(GTK_WIDGET(t->split));
        t->split = NULL;
        return;
    }
    t->split = WEBKIT_WEB_VIEW(webkit_web_view_new());
    setup_view(t, t->split);
    gtk_box_pack_start(GTK_BOX(t->page), GTK_WIDGET(t->split), TRUE, TRUE, 0);
    gtk_widget_show_all(GTK_WIDGET(t->split));
    gtk_widget_show_all(t->page);
    const char *u = (t->url && *t->url) ? t->url : "about:newtab";
    if (is_newtab(u)) {
        webkit_web_view_load_html(t->split,
            "<html><body style='margin:0;min-height:100vh;display:flex;"
            "align-items:center;justify-content:center;background:#151519;"
            "color:#ddd;font-family:sans-serif'><div style='text-align:center'>"
            "<h1>Split view</h1><p style='color:#888'>Type an address to open "
            "the second pane.</p></div></body></html>", "about:blank");
    } else {
        webkit_web_view_load_uri(t->split, u);
    }
}

/* ------------------------------------------------------------------ */
/* URL handling / commands                                            */
/* ------------------------------------------------------------------ */

static const char *engine_url(void) {
    if (!strcmp(app.search_engine, "google")) return "https://www.google.com/search?q=";
    if (!strcmp(app.search_engine, "bing")) return "https://www.bing.com/search?q=";
    if (!strcmp(app.search_engine, "brave")) return "https://search.brave.com/search?q=";
    if (!strcmp(app.search_engine, "startpage")) return "https://www.startpage.com/sp/search?query=";
    return "https://duckduckgo.com/?q=";
}

static char *search_url(const char *q) {
    char *e = g_uri_escape_string(q, NULL, TRUE);
    char *u = g_strdup_printf("%s%s", engine_url(), e);
    g_free(e);
    return u;
}

static void show_history(void);
static void show_bookmarks(void);
static void show_downloads(void);
static void show_settings(void);

static gboolean run_command(const char *cmd) {
    if (!strcmp(cmd, ":history")) { show_history(); return TRUE; }
    if (!strcmp(cmd, ":bookmarks")) { show_bookmarks(); return TRUE; }
    if (!strcmp(cmd, ":downloads")) { show_downloads(); return TRUE; }
    if (!strcmp(cmd, ":settings")) { show_settings(); return TRUE; }
    if (!strcmp(cmd, ":reader")) { on_reader(NULL, NULL); return TRUE; }
    if (!strcmp(cmd, ":dark")) {
        app.dark_ui = TRUE; app.dark_pages = TRUE;
        apply_ui_theme(); settings_save();
        for (guint i = 0; i < app.tabs->len; i++) {
            Tab *t = g_ptr_array_index(app.tabs, i);
            apply_page_css(t, t->view);
        }
        return TRUE;
    }
    if (!strcmp(cmd, ":light")) {
        app.dark_ui = FALSE; app.dark_pages = FALSE;
        apply_ui_theme(); settings_save();
        for (guint i = 0; i < app.tabs->len; i++) {
            Tab *t = g_ptr_array_index(app.tabs, i);
            apply_page_css(t, t->view);
        }
        return TRUE;
    }
    if (!strcmp(cmd, ":newtab")) { tab_new("about:newtab", FALSE); return TRUE; }
    if (!strcmp(cmd, ":private")) { tab_new("about:newtab", TRUE); return TRUE; }
    if (!strcmp(cmd, ":split")) { /* handled by toolbar */ return TRUE; }
    if (!strcmp(cmd, ":quit")) { gtk_window_close(GTK_WINDOW(app.window)); return TRUE; }
    return FALSE;
}

static char *normalize_url(const char *input) {
    if (!input) return g_strdup("about:newtab");
    while (g_ascii_isspace(*input)) input++;
    if (!*input) return g_strdup("about:newtab");

    if (!strcmp(input, "ryth:newtab") || !strcmp(input, "tern:newtab") ||
        !strcmp(input, "1mb:newtab") || !strcmp(input, "about:newtab"))
        return g_strdup("about:newtab");

    if (input[0] == ':' && run_command(input)) return NULL;

    if (g_str_has_prefix(input, "!yt ")) {
        char *q = g_uri_escape_string(input + 4, NULL, TRUE);
        char *u = g_strdup_printf(
            "https://www.youtube.com/results?search_query=%s", q);
        g_free(q);
        return u;
    }
    if (g_str_has_prefix(input, "!w ")) {
        char *q = g_uri_escape_string(input + 3, NULL, TRUE);
        char *u = g_strdup_printf("https://en.wikipedia.org/wiki/Special:Search?search=%s", q);
        g_free(q);
        return u;
    }
    if (g_str_has_prefix(input, "!gh ")) {
        char *q = g_uri_escape_string(input + 4, NULL, TRUE);
        char *u = g_strdup_printf("https://github.com/search?q=%s", q);
        g_free(q);
        return u;
    }
    if (g_str_has_prefix(input, "!g ")) {
        char *q = g_uri_escape_string(input + 3, NULL, TRUE);
        char *u = g_strdup_printf("https://www.google.com/search?q=%s", q);
        g_free(q);
        return u;
    }
    if (g_str_has_prefix(input, "!ddg ")) {
        char *q = g_uri_escape_string(input + 5, NULL, TRUE);
        char *u = g_strdup_printf("https://duckduckgo.com/?q=%s", q);
        g_free(q);
        return u;
    }

    if (g_str_has_prefix(input, "http://") || g_str_has_prefix(input, "https://") ||
        g_str_has_prefix(input, "file://") || g_str_has_prefix(input, "about:"))
        return g_strdup(input);

    if (!strchr(input, '.') || strchr(input, ' ')) return search_url(input);
    return g_strdup_printf("https://%s", input);
}

static const char *NEWTAB_HTML =
    "<!doctype html><html><head><meta charset='utf-8'><title>Ryth</title>"
    "<style>"
    "*{box-sizing:border-box}body{margin:0;min-height:100vh;display:flex;"
    "align-items:center;justify-content:center;background:#151519;color:#f4efe6;"
    "font-family:system-ui,sans-serif}main{width:min(680px,90vw)}"
    ".brand{display:flex;align-items:center;gap:10px;margin-bottom:24px}"
    ".mark{width:34px;height:34px}.name{font-size:12px;font-weight:700;"
    "letter-spacing:4px;color:#ffb08e}h1{font-size:56px;line-height:1.02;"
    "margin:0 0 14px;letter-spacing:-1.8px;font-weight:700}p{color:#96a0a8;"
    "margin:0 0 24px;font-size:16px;line-height:1.55;max-width:560px}"
    "form{display:flex;gap:8px}input{flex:1;padding:14px 18px;border-radius:12px;"
    "border:1px solid #33333d;background:#202026;color:#fff;font-size:17px;"
    "outline:none}input:focus{border-color:#ff7a4d}"
    "button{padding:14px 20px;border-radius:12px;border:0;background:#ff7a4d;"
    "color:#1b120d;font-weight:700;font-size:16px;cursor:pointer}"
    ".links{display:flex;flex-wrap:wrap;gap:10px;margin-top:26px}"
    ".links a{color:#cfcfd8;text-decoration:none;background:#202026;"
    "border:1px solid #30303a;padding:8px 12px;border-radius:10px;font-size:14px}"
    ".links a:hover{border-color:#ff7a4d;color:#fff}"
    ".foot{margin-top:30px;color:#6f7880;font-size:12px;letter-spacing:.4px}"
    "</style></head><body><main>"
    "<div class='brand'>"
    "<svg class='mark' viewBox='0 0 64 64' fill='none' stroke='#f4efe6' "
    "stroke-width='4.5' stroke-linecap='round' stroke-linejoin='round'>"
    "<path d='M5 29c12 0 21-6 27-18 6 12 15 18 27 18'/>"
    "<path d='M32 11v25'/><path d='M32 36l-8 8M32 36l8 8'/></svg>"
    "<span class='name'>RYTH</span></div>"
    "<h1>Small bird.<br>Big engine.</h1>"
    "<p>A sub-100KB browser shell for Linux. Search or type an address.<br>"
    "Try !w, !gh, !yt, !g.</p>"
    "<form onsubmit=\"location.href='%s'+"
    "encodeURIComponent(this.q.value);return false\">"
    "<input name='q' placeholder='Search the web' autofocus>"
    "<button>Search</button></form>"
    "<div class='links'>"
    "<a href='https://www.youtube.com/'>YouTube</a>"
    "<a href='https://inv.nadeko.net/'>YouTube (ad-free)</a>"
    "<a href='https://en.wikipedia.org/'>Wikipedia</a>"
    "<a href='https://news.ycombinator.com/'>Hacker News</a>"
    "<a href='https://github.com/'>GitHub</a>"
    "<a href='https://github.com/Rythamo8055/ryth-browser'>Source</a>"
    "</div><p class='foot'>WEBKITGTK 4.1 &nbsp;·&nbsp; LINUX &nbsp;·&nbsp; "
    "SUB-100KB SHELL</p></main></body></html>";

static void tab_load(Tab *t, const char *url) {
    if (!t) return;
    if (!url) url = "about:newtab";
    if (is_newtab(url)) {
        tab_update_url(t, "about:newtab");
        char *html = g_strdup_printf(NEWTAB_HTML, engine_url());
        webkit_web_view_load_html(t->view, html, "about:blank");
        g_free(html);
        return;
    }
    char *u = normalize_url(url);
    if (!u) return;
    tab_update_url(t, u);
    webkit_web_view_load_uri(t->view, u);
    g_free(u);
}

/* ------------------------------------------------------------------ */
/* view signals                                                       */
/* ------------------------------------------------------------------ */

static void on_load_changed(WebKitWebView *v, WebKitLoadEvent ev, gpointer data) {
    (void)data;
    Tab *t = tab_from_view(v);
    if (!t || t->closing) return;

    switch (ev) {
        case WEBKIT_LOAD_STARTED:
            if (v == app.active_view) {
                gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app.progress), 0.0);
                gtk_widget_show(app.progress);
            }
            break;
        case WEBKIT_LOAD_COMMITTED:
            if (v == app.active_view) {
                gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app.progress), 0.35);
                set_url_entry(webkit_web_view_get_uri(v));
            }
            break;
        case WEBKIT_LOAD_FINISHED: {
            const char *uri = webkit_web_view_get_uri(v);
            if (!is_newtab(t->url)) tab_update_url(t, uri);
            if (v == app.active_view) {
                gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app.progress), 1.0);
                gtk_widget_hide(app.progress);
                set_url_entry(is_newtab(t->url) ? "" : uri);
                update_nav();
            }
            if (v == t->view) {
                apply_page_css(t, v);
                maybe_youtube_adskip(t);
                if (g_getenv("RYTH_AUTOPLAY")) {
                    webkit_web_view_evaluate_javascript(v,
                        "var q=document.querySelector('video');"
                        "if(q){q.muted=true;q.play().catch(function(){});}",
                        -1, NULL, NULL, NULL, NULL, NULL);
                }
                if (!t->private && !is_newtab(t->url)) history_add(uri, t->title);
            }
            break;
        }
        default: break;
    }
}

static void on_uri_changed(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec; (void)data;
    WebKitWebView *v = WEBKIT_WEB_VIEW(obj);
    Tab *t = tab_from_view(v);
    if (!t || t->closing) return;
    const char *uri = webkit_web_view_get_uri(v);
    if (v == t->view && !is_newtab(t->url)) tab_update_url(t, uri);
    if (v == app.active_view) set_url_entry(is_newtab(t->url) ? "" : uri);
}

static void on_title_changed(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec; (void)data;
    WebKitWebView *v = WEBKIT_WEB_VIEW(obj);
    Tab *t = tab_from_view(v);
    if (!t || t->closing || v != t->view) return;
    const char *title = webkit_web_view_get_title(v);
    g_free(t->title);
    t->title = g_strdup(title ? title : "New Tab");
    tab_update_label(t);
    if (app.active == t) update_window_title(t);
}

static void on_audio_changed(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec; (void)data;
    WebKitWebView *v = WEBKIT_WEB_VIEW(obj);
    Tab *t = tab_from_view(v);
    if (!t || t->closing || v != t->view) return;
    t->playing = webkit_web_view_is_playing_audio(v);
    tab_update_label(t);
}

static gboolean on_decide_policy(WebKitWebView *v, WebKitPolicyDecision *d,
                                 WebKitPolicyDecisionType type, gpointer data) {
    (void)v; (void)data;
    if (type == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        WebKitNavigationAction *a =
            webkit_navigation_policy_decision_get_navigation_action(
                WEBKIT_NAVIGATION_POLICY_DECISION(d));
        WebKitURIRequest *r = webkit_navigation_action_get_request(a);
        const char *uri = r ? webkit_uri_request_get_uri(r) : NULL;
        if (uri && *uri) tab_new(uri, FALSE);
        webkit_policy_decision_ignore(d);
        return TRUE;
    }
    return FALSE;
}

static GtkWidget *on_create(WebKitWebView *v, WebKitNavigationAction *a, gpointer d) {
    (void)v; (void)a; (void)d;
    return NULL;
}

static gboolean on_permission(WebKitWebView *v, WebKitPermissionRequest *r, gpointer d) {
    (void)v; (void)d;
    webkit_permission_request_deny(r);
    return TRUE;
}

static void on_mouse_target(WebKitWebView *v, WebKitHitTestResult *hit,
                            guint mods, gpointer data) {
    (void)v; (void)mods; (void)data;
    const char *uri = webkit_hit_test_result_get_link_uri(hit);
    if (uri && *uri) set_status(uri);
}

static void on_load_failed(WebKitWebView *v, WebKitLoadEvent ev,
                           const char *uri, GError *err, gpointer data) {
    (void)v; (void)ev; (void)data;
    char *msg = g_strdup_printf("Could not load %s — %s",
                                uri ? uri : "?", err ? err->message : "error");
    set_status(msg);
    g_free(msg);
}

/* ------------------------------------------------------------------ */
/* toolbar actions                                                    */
/* ------------------------------------------------------------------ */

static void load_active(const char *input) {
    Tab *t = app.active;
    if (!t) return;
    WebKitWebView *v = app.active_view ? app.active_view : t->view;
    if (v != t->view) {
        char *u = normalize_url(input);
        if (u) {
            webkit_web_view_load_uri(v, u);
            g_free(u);
        }
    } else {
        tab_load(t, input);
    }
}

static gboolean on_address_key(GtkWidget *w, GdkEventKey *e, gpointer d) {
    (void)d;
    if (e->keyval == GDK_KEY_Return || e->keyval == GDK_KEY_KP_Enter) {
        load_active(gtk_entry_get_text(GTK_ENTRY(w)));
        return TRUE;
    }
    return FALSE;
}

static void on_back(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (app.active_view && webkit_web_view_can_go_back(app.active_view))
        webkit_web_view_go_back(app.active_view);
}

static void on_forward(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (app.active_view && webkit_web_view_can_go_forward(app.active_view))
        webkit_web_view_go_forward(app.active_view);
}

static void on_reload(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (app.active_view) webkit_web_view_reload(app.active_view);
}

static void on_home(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (app.active) tab_load(app.active, app.home);
}

static void on_new_tab(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    tab_new("about:newtab", FALSE);
}

static void on_new_private(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    tab_new("about:newtab", TRUE);
}

static void on_pin_clicked(GtkButton *b, gpointer data) {
    (void)b;
    tab_new((const char *)data, FALSE);
}

static void on_reader(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    Tab *t = app.active;
    if (!t) return;
    WebKitWebView *v = app.active_view ? app.active_view : t->view;
    if (!v) return;
    static const char *READER_JS =
        "window.__reader=function(){"
        "if(window.__readerOn){document.body.innerHTML=window.__readerOld;"
        "window.__readerOn=false;return;}"
        "var cand=document.querySelector('article')||document.querySelector('main');"
        "if(!cand){var best=null,score=0;document.querySelectorAll('div,section').forEach("
        "function(e){var s=(e.innerText||'').length;if(s>score){score=s;best=e;}});cand=best;}"
        "if(!cand)cand=document.body;"
        "window.__readerOld=document.body.innerHTML;"
        "var c=cand.cloneNode(true);"
        "c.querySelectorAll('script,style,nav,aside,header,footer,form,button,iframe').forEach("
        "function(e){e.remove();});"
        "document.body.innerHTML='<div id=__reader>'+c.innerHTML+'</div>';"
        "var s=document.createElement('style');s.textContent="
        "'#__reader{max-width:720px;margin:40px auto;padding:0 22px;font:19px/1.65 system-ui;"
        "color:#222;background:#fff}#__reader img{max-width:100%;height:auto}#__reader h1,"
        "#__reader h2{line-height:1.2}';document.head.appendChild(s);"
        "window.__readerOn=true;};window.__reader();";
    webkit_web_view_evaluate_javascript(v, READER_JS, -1, NULL, NULL, NULL, NULL, NULL);
}

static void on_hide(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    static const char *HIDE_JS =
        "window.__hidePicker=function(){"
        "var h=null;function over(e){if(h)h.style.outline='';h=e.target;"
        "h.style.outline='2px solid #ff7a4d';}"
        "function click(e){e.preventDefault();e.stopPropagation();"
        "var el=e.target;el.style.outline='';var sel=el.tagName.toLowerCase();"
        "if(el.id)sel+='#'+el.id;else if(el.className&&typeof el.className==='string')"
        "sel+='.'+el.className.trim().split(/\\s+/).join('.');"
        "window.webkit.messageHandlers.hidePicker.postMessage(sel);"
        "document.removeEventListener('mouseover',over,true);"
        "document.removeEventListener('click',click,true);document.body.style.cursor='';}"
        "document.body.style.cursor='crosshair';"
        "document.addEventListener('mouseover',over,true);"
        "document.addEventListener('click',click,true);};window.__hidePicker();";
    if (app.active_view)
        webkit_web_view_evaluate_javascript(app.active_view, HIDE_JS, -1, NULL, NULL, NULL, NULL, NULL);
}

static void on_find(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    gtk_revealer_set_reveal_child(GTK_REVEALER(app.find_revealer), TRUE);
    gtk_widget_grab_focus(app.find_entry);
}

static void on_find_changed(GtkSearchEntry *e, gpointer d) {
    (void)d;
    const char *text = gtk_entry_get_text(GTK_ENTRY(e));
    if (app.active_view && text && *text) {
        WebKitFindController *fc =
            webkit_web_view_get_find_controller(app.active_view);
        webkit_find_controller_search(fc, text,
            WEBKIT_FIND_OPTIONS_CASE_INSENSITIVE |
            WEBKIT_FIND_OPTIONS_WRAP_AROUND, 100);
    }
}

static gboolean on_find_key(GtkWidget *w, GdkEventKey *e, gpointer d) {
    (void)w; (void)d;
    if (e->keyval == GDK_KEY_Escape) {
        gtk_revealer_set_reveal_child(GTK_REVEALER(app.find_revealer), FALSE);
        if (app.active_view) {
            WebKitFindController *fc =
                webkit_web_view_get_find_controller(app.active_view);
            webkit_find_controller_search_finish(fc);
        }
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* dialogs: history, bookmarks, downloads, settings                   */
/* ------------------------------------------------------------------ */

static GtkWidget *make_list_dialog(const char *title, GtkWidget **out_view,
                                   GtkListStore **out_store, GtkListStore *store) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        title, GTK_WINDOW(app.window), GTK_DIALOG_MODAL,
        "Close", GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 720, 480);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    if (!store) store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    GtkCellRenderer *r = gtk_cell_renderer_text_new();
    gtk_tree_view_append_column(GTK_TREE_VIEW(view),
        gtk_tree_view_column_new_with_attributes("Title", r, "text", 0, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(view),
        gtk_tree_view_column_new_with_attributes("URL", r, "text", 1, NULL));
    gtk_container_add(GTK_CONTAINER(scroll), view);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))),
                       scroll, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);
    *out_view = view;
    *out_store = store;
    return dlg;
}

static void on_row_activated(GtkTreeView *view, GtkTreePath *path,
                             GtkTreeViewColumn *col, gpointer data) {
    (void)col; (void)data;
    GtkTreeModel *model = gtk_tree_view_get_model(view);
    GtkTreeIter it;
    if (gtk_tree_model_get_iter(model, &it, path)) {
        char *url = NULL;
        gtk_tree_model_get(model, &it, 1, &url, -1);
        if (url) {
            Tab *t = app.active;
            if (t) tab_load(t, url);
            g_free(url);
            GtkWidget *dlg = gtk_widget_get_toplevel(GTK_WIDGET(view));
            if (GTK_IS_WINDOW(dlg)) gtk_widget_destroy(dlg);
        }
    }
}

static void show_history(void) {
    GtkWidget *view; GtkListStore *store = NULL;
    GtkWidget *dlg = make_list_dialog("History", &view, &store, NULL);
    char *path = data_file("history.tsv");
    char *data = NULL; gsize len = 0;
    if (g_file_get_contents(path, &data, &len, NULL)) {
        gchar **lines = g_strsplit(data, "\n", -1);
        for (int i = 0; lines[i]; i++) {
            gchar **p = g_strsplit(lines[i], "\t", 3);
            if (p[0] && p[1] && p[2]) {
                GtkTreeIter it;
                gtk_list_store_prepend(store, &it);
                gtk_list_store_set(store, &it, 0, p[2], 1, p[1], -1);
            }
            g_strfreev(p);
        }
        g_strfreev(lines);
        g_free(data);
    }
    g_free(path);
    g_signal_connect(view, "row-activated", G_CALLBACK(on_row_activated), NULL);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void show_bookmarks(void) {
    GtkWidget *view; GtkListStore *store = NULL;
    GtkWidget *dlg = make_list_dialog("Bookmarks", &view, &store, NULL);
    char *path = data_file("bookmarks.tsv");
    char *data = NULL; gsize len = 0;
    if (g_file_get_contents(path, &data, &len, NULL)) {
        gchar **lines = g_strsplit(data, "\n", -1);
        for (int i = 0; lines[i]; i++) {
            gchar **p = g_strsplit(lines[i], "\t", 2);
            if (p[0] && p[1]) {
                GtkTreeIter it;
                gtk_list_store_append(store, &it);
                gtk_list_store_set(store, &it, 0, p[1], 1, p[0], -1);
            }
            g_strfreev(p);
        }
        g_strfreev(lines);
        g_free(data);
    }
    g_free(path);
    g_signal_connect(view, "row-activated", G_CALLBACK(on_row_activated), NULL);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void on_download_progress(GObject *obj, GParamSpec *pspec, gpointer data) {
    (void)pspec; (void)data;
    WebKitDownload *d = WEBKIT_DOWNLOAD(obj);
    GtkTreeIter *it = g_object_get_data(obj, "iter");
    if (it && app.downloads) {
        double p = webkit_download_get_estimated_progress(d);
        char buf[32];
        snprintf(buf, sizeof(buf), "%d%%", (int)(p * 100));
        gtk_list_store_set(app.downloads, it, 1, buf, -1);
    }
}

static void on_download_finished(WebKitDownload *d, gpointer data) {
    (void)data;
    on_download_progress(G_OBJECT(d), NULL, NULL);
    set_status("Download finished");
}

static void on_download_failed(WebKitDownload *d, GError *err, gpointer data) {
    (void)d; (void)data;
    set_status(err ? err->message : "Download failed");
}

static void on_download_started(WebKitWebContext *ctx, WebKitDownload *d, gpointer data) {
    (void)ctx; (void)data;
    const char *uri = webkit_uri_request_get_uri(webkit_download_get_request(d));
    const char *base = uri ? strrchr(uri, '/') : NULL;
    if (base && base[1]) base++; else base = "download";
    const char *dir = g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD);
    if (!dir) dir = g_get_home_dir();
    char *path = g_build_filename(dir, base, NULL);
    webkit_download_set_destination(d, path);

    GtkTreeIter it;
    gtk_list_store_append(app.downloads, &it);
    gtk_list_store_set(app.downloads, &it, 0, base, 1, "0%", -1);
    GtkTreeIter *copy = g_new(GtkTreeIter, 1);
    *copy = it;
    g_object_set_data_full(G_OBJECT(d), "iter", copy, g_free);
    g_signal_connect(d, "notify::estimated-progress",
                     G_CALLBACK(on_download_progress), NULL);
    g_signal_connect(d, "finished", G_CALLBACK(on_download_finished), NULL);
    g_signal_connect(d, "failed", G_CALLBACK(on_download_failed), NULL);
    set_status(path);
    g_free(path);
}

static void show_downloads(void) {
    if (!app.downloads_dialog) {
        GtkWidget *view = NULL;
        app.downloads_dialog = make_list_dialog("Downloads", &view,
                                                &app.downloads, app.downloads);
    }
    gtk_widget_show_all(app.downloads_dialog);
    gtk_dialog_run(GTK_DIALOG(app.downloads_dialog));
    gtk_widget_hide(app.downloads_dialog);
}

static void on_dark_toggled(GtkToggleButton *b, gpointer data) {
    (void)data;
    app.dark_ui = gtk_toggle_button_get_active(b);
    apply_ui_theme();
    settings_save();
}

static void on_pages_toggled(GtkToggleButton *b, gpointer data) {
    (void)data;
    app.dark_pages = gtk_toggle_button_get_active(b);
    settings_save();
    for (guint i = 0; i < app.tabs->len; i++) {
        Tab *t = g_ptr_array_index(app.tabs, i);
        apply_page_css(t, t->view);
    }
}

static void on_ads_toggled(GtkToggleButton *b, gpointer data) {
    (void)data;
    app.adblock = gtk_toggle_button_get_active(b);
    settings_save();
    for (guint i = 0; i < app.tabs->len; i++)
        adblock_apply(g_ptr_array_index(app.tabs, i));
}

static void on_shield_toggled(GtkToggleButton *b, gpointer data) {
    (void)data;
    on_ads_toggled(b, NULL);
    set_status(app.adblock ? "Ad blocking on" : "Ad blocking off");
}

static void on_sidebar_toggled(GtkToggleButton *b, gpointer data) {
    (void)data;
    app.sidebar_on = gtk_toggle_button_get_active(b);
    gtk_revealer_set_reveal_child(GTK_REVEALER(app.sidebar_revealer), app.sidebar_on);
    sync_notebook_tabs();
    settings_save();
}

static void on_yt_toggled(GtkToggleButton *b, gpointer data) {
    (void)data;
    app.yt_adskip = gtk_toggle_button_get_active(b);
    settings_save();
}

static void on_engine_changed(GtkComboBox *combo, gpointer data) {
    (void)data;
    const char *id = gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo));
    if (id && *id) {
        g_free(app.search_engine);
        app.search_engine = g_strdup(id);
        settings_save();
        set_status("Search engine changed");
    }
}

static void show_settings(void) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Ryth Settings", GTK_WINDOW(app.window), GTK_DIALOG_MODAL,
        "Close", GTK_RESPONSE_CLOSE, NULL);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 14);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 16);

    GtkWidget *dark = gtk_check_button_new_with_label("Dark interface");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(dark), app.dark_ui);
    GtkWidget *pages = gtk_check_button_new_with_label("Darken light pages");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(pages), app.dark_pages);
    GtkWidget *ads = gtk_check_button_new_with_label("Block ad/tracker requests and YouTube ad placements");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ads), app.adblock);
    GtkWidget *yt = gtk_check_button_new_with_label("Fallback: skip remaining YouTube ads");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(yt), app.yt_adskip);
    GtkWidget *side = gtk_check_button_new_with_label("Sidebar tabs");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(side), app.sidebar_on);

    GtkWidget *engine_label = gtk_label_new("Search engine");
    gtk_label_set_xalign(GTK_LABEL(engine_label), 0.0f);
    GtkWidget *engine = gtk_combo_box_text_new();
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(engine), "duckduckgo", "DuckDuckGo");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(engine), "google", "Google");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(engine), "bing", "Bing");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(engine), "brave", "Brave Search");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(engine), "startpage", "Startpage");
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(engine), app.search_engine);

    gtk_grid_attach(GTK_GRID(grid), dark, 0, 0, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), pages, 0, 1, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), ads, 0, 2, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), yt, 0, 3, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), side, 0, 4, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), engine_label, 0, 5, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), engine, 1, 5, 1, 1);
    gtk_box_pack_start(GTK_BOX(box), grid, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);

    g_signal_connect(dark, "toggled", G_CALLBACK(on_dark_toggled), NULL);
    g_signal_connect(pages, "toggled", G_CALLBACK(on_pages_toggled), NULL);
    g_signal_connect(ads, "toggled", G_CALLBACK(on_ads_toggled), NULL);
    g_signal_connect(yt, "toggled", G_CALLBACK(on_yt_toggled), NULL);
    g_signal_connect(side, "toggled", G_CALLBACK(on_sidebar_toggled), NULL);
    g_signal_connect(engine, "changed", G_CALLBACK(on_engine_changed), NULL);

    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void show_about(void) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "About Ryth", GTK_WINDOW(app.window), GTK_DIALOG_MODAL,
        "Close", GTK_RESPONSE_CLOSE, NULL);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(box), 24);

    GtkWidget *name = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(name),
                         "<span size='xx-large' weight='bold'>Ryth</span>");
    GtkWidget *tag = gtk_label_new("Small bird. Big engine.");
    GtkWidget *desc = gtk_label_new(
        "A sub-100KB browser shell for Linux.\n"
        "Tabs, spaces, split view, reader and ad blocking.\n"
        "Powered by the system WebKitGTK 4.1 engine.");
    gtk_label_set_justify(GTK_LABEL(desc), GTK_JUSTIFY_CENTER);
    gtk_label_set_xalign(GTK_LABEL(desc), 0.5f);
    gtk_widget_set_margin_top(desc, 10);

    gtk_box_pack_start(GTK_BOX(box), name, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), tag, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(box), desc, FALSE, FALSE, 0);
    gtk_widget_show_all(dlg);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

/* ------------------------------------------------------------------ */
/* address focus + sidebar toggle                                     */
/* ------------------------------------------------------------------ */

static void on_focus_address(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    if (app.url_entry) {
        gtk_widget_grab_focus(app.url_entry);
        gtk_editable_select_region(GTK_EDITABLE(app.url_entry), 0, -1);
    }
}

static void on_sidebar_toggle_btn(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    app.sidebar_on = !app.sidebar_on;
    gtk_revealer_set_reveal_child(GTK_REVEALER(app.sidebar_revealer),
                                  app.sidebar_on);
    sync_notebook_tabs();
    if (app.floating_toggle)
        gtk_widget_set_visible(app.floating_toggle, !app.sidebar_on);
    settings_save();
}

/* ------------------------------------------------------------------ */
/* keyboard                                                           */
/* ------------------------------------------------------------------ */

static gboolean on_key(GtkWidget *w, GdkEventKey *e, gpointer d) {
    (void)w; (void)d;
    guint m = e->state & gtk_accelerator_get_default_mod_mask();

    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_t) {
        tab_new("about:newtab", FALSE);
        if (app.url_entry) gtk_widget_grab_focus(app.url_entry);
        return TRUE;
    }
    if (m == (GDK_CONTROL_MASK | GDK_SHIFT_MASK) && e->keyval == GDK_KEY_T) {
        char *u = g_queue_pop_head(app.closed);
        if (u) { tab_new(u, FALSE); g_free(u); }
        return TRUE;
    }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_w) {
        if (app.tabs->len > 1) tab_close(app.active);
        else gtk_window_close(GTK_WINDOW(app.window));
        return TRUE;
    }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_l) {
        if (app.url_entry) {
            gtk_widget_grab_focus(app.url_entry);
            gtk_editable_select_region(GTK_EDITABLE(app.url_entry), 0, -1);
        }
        return TRUE;
    }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_s) {
        on_sidebar_toggle_btn(NULL, NULL);
        return TRUE;
    }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_r) {
        if (app.active_view) webkit_web_view_reload(app.active_view);
        return TRUE;
    }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_f) { on_find(NULL, NULL); return TRUE; }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_d) {
        if (app.active) bookmark_toggle(app.active->url, app.active->title);
        return TRUE;
    }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_h) { show_history(); return TRUE; }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_b) { show_bookmarks(); return TRUE; }
    if (m == GDK_CONTROL_MASK && e->keyval == GDK_KEY_j) { show_downloads(); return TRUE; }
    if (m == GDK_MOD1_MASK && e->keyval == GDK_KEY_Left) { on_back(NULL, NULL); return TRUE; }
    if (m == GDK_MOD1_MASK && e->keyval == GDK_KEY_Right) { on_forward(NULL, NULL); return TRUE; }
    if (e->keyval == GDK_KEY_F11) {
        app.fullscreen = !app.fullscreen;
        if (app.fullscreen) gtk_window_fullscreen(GTK_WINDOW(app.window));
        else gtk_window_unfullscreen(GTK_WINDOW(app.window));
        return TRUE;
    }
    if (e->keyval == GDK_KEY_Escape && app.fullscreen) {
        app.fullscreen = FALSE;
        gtk_window_unfullscreen(GTK_WINDOW(app.window));
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* menu                                                               */
/* ------------------------------------------------------------------ */

static void on_history_clicked(GtkButton *b, gpointer d) { (void)b; (void)d; show_history(); }
static void on_bookmarks_clicked(GtkButton *b, gpointer d) { (void)b; (void)d; show_bookmarks(); }
static void on_downloads_clicked(GtkButton *b, gpointer d) { (void)b; (void)d; show_downloads(); }
static void on_settings_clicked(GtkButton *b, gpointer d) { (void)b; (void)d; show_settings(); }
static void on_about_clicked(GtkButton *b, gpointer d) { (void)b; (void)d; show_about(); }
static void on_quit_clicked(GtkButton *b, gpointer d) { (void)b; (void)d; gtk_window_close(GTK_WINDOW(app.window)); }

static void on_inspector(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (app.active_view) {
        WebKitWebInspector *i = webkit_web_view_get_inspector(app.active_view);
        webkit_web_inspector_show(i);
    }
}

static void on_toggle_dark(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    app.dark_ui = !app.dark_ui;
    app.dark_pages = app.dark_ui;
    apply_ui_theme();
    settings_save();
    for (guint i = 0; i < app.tabs->len; i++) {
        Tab *t = g_ptr_array_index(app.tabs, i);
        apply_page_css(t, t->view);
    }
}

static void menu_close(GtkPopover *pop, gpointer data) {
    (void)data;
    /* Popovers are parented to their button; pop them down instead of
       destroying them from a second signal handler. */
    gtk_popover_popdown(GTK_POPOVER(pop));
}

static void on_space_selected(GtkButton *button, gpointer data) {
    (void)button;
    int index = GPOINTER_TO_INT(data) - 1;
    if (index >= 0) space_switch(index);
}

static void on_new_space(GtkButton *button, gpointer data) {
    (void)button; (void)data;
    static const char *colors[] = {
        "#ff7a4d", "#6ec6ff", "#b28dff", "#8be28b", "#ffc36e"
    };
    int n = app.spaces ? (int)app.spaces->len : 0;
    char name[32];
    snprintf(name, sizeof(name), "Space %d", n + 1);
    space_new(name, colors[n % G_N_ELEMENTS(colors)]);
    space_switch(n);
    settings_save();
}

static gboolean new_space_idle(gpointer data) {
    (void)data;
    on_new_space(NULL, NULL);
    return G_SOURCE_REMOVE;
}

static gboolean split_idle(gpointer data) {
    (void)data;
    on_split_clicked(NULL, NULL);
    return G_SOURCE_REMOVE;
}

static gboolean split_off_idle(gpointer data) {
    (void)data;
    if (app.active && app.active->split) on_split_clicked(NULL, NULL);
    return G_SOURCE_REMOVE;
}

static gboolean close_tab_idle(gpointer data) {
    (void)data;
    Tab *t = app.active;
    if (t) {
        tab_close(t);
        tab_close(t); /* regression test: second close must be a no-op */
    }
    return G_SOURCE_REMOVE;
}

static gboolean quit_idle(gpointer data) {
    (void)data;
    gtk_window_close(GTK_WINDOW(app.window));
    return G_SOURCE_REMOVE;
}

static void on_space_menu(GtkButton *button, gpointer data) {
    (void)data;
    GtkWidget *pop = gtk_popover_new(GTK_WIDGET(button));
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_set_border_width(GTK_CONTAINER(box), 6);

    for (guint i = 0; app.spaces && i < app.spaces->len; i++) {
        Space *s = g_ptr_array_index(app.spaces, i);
        GtkWidget *b = gtk_button_new_with_label(s->name);
        gtk_button_set_relief(GTK_BUTTON(b), GTK_RELIEF_NONE);
        gtk_widget_set_halign(b, GTK_ALIGN_FILL);
        g_signal_connect(b, "clicked", G_CALLBACK(on_space_selected),
                         GINT_TO_POINTER((int)i + 1));
        g_signal_connect_swapped(b, "clicked", G_CALLBACK(menu_close), pop);
        gtk_box_pack_start(GTK_BOX(box), b, FALSE, FALSE, 0);
    }

    GtkWidget *add = gtk_button_new_with_label("＋  New space");
    gtk_button_set_relief(GTK_BUTTON(add), GTK_RELIEF_NONE);
    gtk_widget_set_halign(add, GTK_ALIGN_FILL);
    g_signal_connect(add, "clicked", G_CALLBACK(on_new_space), NULL);
    g_signal_connect_swapped(add, "clicked", G_CALLBACK(menu_close), pop);
    gtk_box_pack_start(GTK_BOX(box), add, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(pop), box);
    gtk_widget_show_all(box);
    gtk_popover_popup(GTK_POPOVER(pop));
}

static void on_menu(GtkButton *button, gpointer data) {
    (void)data;
    GtkWidget *pop = gtk_popover_new(GTK_WIDGET(button));
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_set_border_width(GTK_CONTAINER(box), 6);

    struct { const char *label; GCallback cb; } items[] = {
        { "New tab", G_CALLBACK(on_new_tab) },
        { "New private tab", G_CALLBACK(on_new_private) },
        { "Split view", G_CALLBACK(on_split_clicked) },
        { "Reading mode", G_CALLBACK(on_reader) },
        { "Hide element", G_CALLBACK(on_hide) },
        { "Find on page", G_CALLBACK(on_find) },
        { "History", G_CALLBACK(on_history_clicked) },
        { "Bookmarks", G_CALLBACK(on_bookmarks_clicked) },
        { "Downloads", G_CALLBACK(on_downloads_clicked) },
        { "Web inspector", G_CALLBACK(on_inspector) },
        { "Toggle dark mode", G_CALLBACK(on_toggle_dark) },
        { "Toggle sidebar", G_CALLBACK(on_sidebar_toggle_btn) },
        { "Settings", G_CALLBACK(on_settings_clicked) },
        { "About Ryth", G_CALLBACK(on_about_clicked) },
        { "Quit", G_CALLBACK(on_quit_clicked) },
    };

    for (guint i = 0; i < G_N_ELEMENTS(items); i++) {
        GtkWidget *b = gtk_button_new_with_label(items[i].label);
        gtk_button_set_relief(GTK_BUTTON(b), GTK_RELIEF_NONE);
        gtk_widget_set_halign(b, GTK_ALIGN_FILL);
        g_signal_connect(b, "clicked", items[i].cb, NULL);
        g_signal_connect_swapped(b, "clicked", G_CALLBACK(menu_close), pop);
        gtk_box_pack_start(GTK_BOX(box), b, FALSE, FALSE, 0);
    }
    gtk_container_add(GTK_CONTAINER(pop), box);
    gtk_widget_show_all(box);
    gtk_popover_popup(GTK_POPOVER(pop));
}

/* ------------------------------------------------------------------ */
/* UI                                                                 */
/* ------------------------------------------------------------------ */

static void set_window_icon(void) {
    char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe) return;
    char *dir = g_path_get_dirname(exe);
    char *path = g_build_filename(dir, "assets", "ryth.svg", NULL);
    if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
        g_free(path);
        path = g_build_filename(dir, "ryth.svg", NULL);
    }
    if (g_file_test(path, G_FILE_TEST_EXISTS))
        gtk_window_set_default_icon_from_file(path, NULL);
    g_free(path);
    g_free(dir);
    g_free(exe);
}

static void activate(GtkApplication *gapp, gpointer data) {
    (void)data;

    app.downloads = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);
    app.window = gtk_application_window_new(gapp);
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1280, 820);
    gtk_window_set_title(GTK_WINDOW(app.window), APP_NAME);
    set_window_icon();

    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_container_add(GTK_CONTAINER(app.window), paned);

    /* ---------------- sidebar ---------------- */
    app.sidebar_revealer = gtk_revealer_new();
    gtk_revealer_set_transition_type(GTK_REVEALER(app.sidebar_revealer),
                                     GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT);

    GtkWidget *side = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(side), "sidebar");
    gtk_widget_set_size_request(side, 260, -1);

    GtkWidget *side_top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_style_context_add_class(gtk_widget_get_style_context(side_top), "side-top");
    gtk_widget_set_margin_start(side_top, 10);
    gtk_widget_set_margin_end(side_top, 8);
    gtk_widget_set_margin_top(side_top, 8);
    gtk_widget_set_margin_bottom(side_top, 6);

    GtkWidget *brand_dot = gtk_label_new("●");
    gtk_style_context_add_class(gtk_widget_get_style_context(brand_dot),
                                "brand-dot");
    GtkWidget *brand = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(brand),
                         "<span letter_spacing='1200'>RYTH</span>");
    gtk_style_context_add_class(gtk_widget_get_style_context(brand), "brand");
    gtk_widget_set_tooltip_text(brand, "Ryth — small bird. Big engine.");

    GtkWidget *new_tab_btn = gtk_button_new_with_label("＋");
    app.sidebar_toggle = gtk_button_new_with_label("«");

    gtk_widget_set_tooltip_text(new_tab_btn, "New tab (Ctrl+T)");
    gtk_widget_set_tooltip_text(app.sidebar_toggle, "Hide sidebar (Ctrl+S)");
    gtk_widget_set_size_request(new_tab_btn, 36, 36);
    gtk_widget_set_size_request(app.sidebar_toggle, 36, 36);

    gtk_box_pack_start(GTK_BOX(side_top), brand_dot, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(side_top), brand, FALSE, FALSE, 0);
    GtkWidget *side_spacer = gtk_label_new(NULL);
    gtk_widget_set_hexpand(side_spacer, TRUE);
    gtk_box_pack_start(GTK_BOX(side_top), side_spacer, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(side_top), new_tab_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(side_top), app.sidebar_toggle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(side), side_top, FALSE, FALSE, 0);

    app.search_btn = gtk_button_new_with_label("⌕   Search");
    gtk_style_context_add_class(gtk_widget_get_style_context(app.search_btn),
                                "search-pill");
    gtk_widget_set_halign(app.search_btn, GTK_ALIGN_FILL);
    gtk_widget_set_size_request(app.search_btn, -1, 42);
    gtk_widget_set_margin_start(app.search_btn, 10);
    gtk_widget_set_margin_end(app.search_btn, 10);
    gtk_widget_set_margin_bottom(app.search_btn, 8);
    g_signal_connect(app.search_btn, "clicked", G_CALLBACK(on_focus_address), NULL);
    gtk_box_pack_start(GTK_BOX(side), app.search_btn, FALSE, FALSE, 0);

    app.space_btn = gtk_button_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(app.space_btn),
                                "space-btn");
    gtk_button_set_relief(GTK_BUTTON(app.space_btn), GTK_RELIEF_NONE);
    gtk_widget_set_halign(app.space_btn, GTK_ALIGN_FILL);
    gtk_widget_set_size_request(app.space_btn, -1, 40);
    gtk_widget_set_margin_start(app.space_btn, 10);
    gtk_widget_set_margin_end(app.space_btn, 10);
    gtk_widget_set_margin_top(app.space_btn, 4);
    gtk_widget_set_margin_bottom(app.space_btn, 4);
    GtkWidget *space_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    app.space_dot = gtk_label_new("●");
    app.space_name = gtk_label_new("Personal");
    gtk_label_set_xalign(GTK_LABEL(app.space_name), 0.0f);
    gtk_style_context_add_class(gtk_widget_get_style_context(app.space_name),
                                "space-name");
    GtkWidget *space_chev = gtk_label_new("⌄");
    gtk_style_context_add_class(gtk_widget_get_style_context(space_chev),
                                "space-chev");
    gtk_box_pack_start(GTK_BOX(space_box), app.space_dot, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(space_box), app.space_name, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(space_box), space_chev, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(app.space_btn), space_box);
    g_signal_connect(app.space_btn, "clicked", G_CALLBACK(on_space_menu), NULL);
    gtk_box_pack_start(GTK_BOX(side), app.space_btn, FALSE, FALSE, 0);

    GtkWidget *pin_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(pin_row), "pin-row");
    gtk_widget_set_margin_start(pin_row, 14);
    gtk_widget_set_margin_end(pin_row, 14);
    gtk_widget_set_margin_bottom(pin_row, 8);
    const struct { const char *label; const char *url; const char *tip; } pins[] = {
        { "▶", "https://www.youtube.com/", "YouTube" },
        { "W", "https://en.wikipedia.org/", "Wikipedia" },
        { "G", "https://github.com/", "GitHub" },
        { "H", "https://news.ycombinator.com/", "Hacker News" },
    };
    for (guint i = 0; i < G_N_ELEMENTS(pins); i++) {
        GtkWidget *b = gtk_button_new_with_label(pins[i].label);
        gtk_style_context_add_class(gtk_widget_get_style_context(b), "pin-btn");
        gtk_button_set_relief(GTK_BUTTON(b), GTK_RELIEF_NONE);
        gtk_widget_set_size_request(b, 34, 34);
        gtk_widget_set_tooltip_text(b, pins[i].tip);
        g_signal_connect(b, "clicked", G_CALLBACK(on_pin_clicked),
                         (gpointer)pins[i].url);
        gtk_box_pack_start(GTK_BOX(pin_row), b, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(side), pin_row, FALSE, FALSE, 0);

    GtkWidget *tabs_label = gtk_label_new("Tabs");
    gtk_style_context_add_class(gtk_widget_get_style_context(tabs_label), "side-title");
    gtk_label_set_xalign(GTK_LABEL(tabs_label), 0.0f);
    gtk_widget_set_margin_start(tabs_label, 14);
    gtk_widget_set_margin_bottom(tabs_label, 4);
    gtk_box_pack_start(GTK_BOX(side), tabs_label, FALSE, FALSE, 0);

    app.sidebar = gtk_list_box_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(app.sidebar), "sidebar");
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app.sidebar), GTK_SELECTION_SINGLE);
    GtkWidget *side_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(side_scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(side_scroll), app.sidebar);
    gtk_box_pack_start(GTK_BOX(side), side_scroll, TRUE, TRUE, 0);

    GtkWidget *side_footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
    gtk_style_context_add_class(gtk_widget_get_style_context(side_footer),
                                "side-footer");
    gtk_container_set_border_width(GTK_CONTAINER(side_footer), 5);
    const struct { const char *glyph; const char *tip; GCallback cb; } foot[] = {
        { "◷", "History", G_CALLBACK(on_history_clicked) },
        { "★", "Bookmarks", G_CALLBACK(on_bookmarks_clicked) },
        { "↓", "Downloads", G_CALLBACK(on_downloads_clicked) },
        { "⚙", "Settings", G_CALLBACK(on_settings_clicked) },
    };
    for (guint i = 0; i < G_N_ELEMENTS(foot); i++) {
        GtkWidget *b = gtk_button_new_with_label(foot[i].glyph);
        gtk_button_set_relief(GTK_BUTTON(b), GTK_RELIEF_NONE);
        gtk_widget_set_size_request(b, 44, 36);
        gtk_widget_set_tooltip_text(b, foot[i].tip);
        g_signal_connect(b, "clicked", foot[i].cb, NULL);
        gtk_box_pack_start(GTK_BOX(side_footer), b, TRUE, TRUE, 0);
    }
    gtk_box_pack_start(GTK_BOX(side), side_footer, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(app.sidebar_revealer), side);
    gtk_paned_pack1(GTK_PANED(paned), app.sidebar_revealer, FALSE, FALSE);
    gtk_paned_set_position(GTK_PANED(paned), 260);

    /* ---------------- main content ---------------- */
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    GtkWidget *topbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_style_context_add_class(gtk_widget_get_style_context(topbar), "topbar");
    gtk_container_set_border_width(GTK_CONTAINER(topbar), 6);

    app.back_btn = gtk_button_new_with_label("←");
    app.forward_btn = gtk_button_new_with_label("→");
    app.reload_btn = gtk_button_new_with_label("⟳");
    GtkWidget *home_btn = gtk_button_new_with_label("⌂");
    app.split_btn = gtk_toggle_button_new_with_label("◫");
    app.shield_btn = gtk_toggle_button_new_with_label("⛨");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app.shield_btn), app.adblock);
    app.url_entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.url_entry),
                                   "Search or enter address");
    gtk_widget_set_hexpand(app.url_entry, TRUE);
    app.menu_btn = gtk_button_new_with_label("⋯");

    gtk_widget_set_tooltip_text(app.back_btn, "Back (Alt+Left)");
    gtk_widget_set_tooltip_text(app.forward_btn, "Forward (Alt+Right)");
    gtk_widget_set_tooltip_text(app.reload_btn, "Reload (Ctrl+R)");
    gtk_widget_set_tooltip_text(home_btn, "Home");
    gtk_widget_set_tooltip_text(app.split_btn, "Split view");
    gtk_widget_set_tooltip_text(app.shield_btn, "Ad blocking on/off");
    gtk_widget_set_tooltip_text(app.url_entry, "Address or search (Ctrl+L)");
    gtk_widget_set_tooltip_text(app.menu_btn, "Menu");
    GtkWidget *top_buttons[] = { app.back_btn, app.forward_btn, app.reload_btn,
                                 home_btn, app.split_btn, app.shield_btn,
                                 app.menu_btn };
    for (guint i = 0; i < G_N_ELEMENTS(top_buttons); i++)
        gtk_widget_set_size_request(top_buttons[i], 36, 36);

    gtk_box_pack_start(GTK_BOX(topbar), app.back_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(topbar), app.forward_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(topbar), app.reload_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(topbar), home_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(topbar), app.url_entry, TRUE, TRUE, 4);
    gtk_box_pack_end(GTK_BOX(topbar), app.menu_btn, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(topbar), app.shield_btn, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(topbar), app.split_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(main_box), topbar, FALSE, FALSE, 0);

    app.progress = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(app.progress), FALSE);
    gtk_widget_set_size_request(app.progress, -1, 2);
    gtk_box_pack_start(GTK_BOX(main_box), app.progress, FALSE, FALSE, 0);
    gtk_widget_hide(app.progress);

    app.find_revealer = gtk_revealer_new();
    gtk_revealer_set_transition_type(GTK_REVEALER(app.find_revealer),
                                     GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
    GtkWidget *find_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    app.find_entry = gtk_search_entry_new();
    gtk_box_pack_start(GTK_BOX(find_box), app.find_entry, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(app.find_revealer), find_box);
    gtk_box_pack_start(GTK_BOX(main_box), app.find_revealer, FALSE, FALSE, 0);

    GtkWidget *overlay = gtk_overlay_new();
    app.stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app.stack),
                                  GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(app.stack), 120);
    gtk_container_add(GTK_CONTAINER(overlay), app.stack);

    if (app.space_spec && *app.space_spec) {
        gchar **items = g_strsplit(app.space_spec, ";", -1);
        for (int i = 0; items[i]; i++) {
            if (!*items[i]) continue;
            gchar **kv = g_strsplit(items[i], "|", 2);
            if (kv[0] && *kv[0])
                space_new(kv[0], (kv[1] && *kv[1]) ? kv[1] : "#ff7a4d");
            g_strfreev(kv);
        }
        g_strfreev(items);
    }
    if (!app.spaces || app.spaces->len == 0)
        space_new("Personal", "#ff7a4d");
    int start_space = app.saved_space;
    if (start_space < 0 || start_space >= (int)app.spaces->len) start_space = 0;
    app.active_space = start_space;
    app.notebook = ((Space *)g_ptr_array_index(app.spaces, start_space))->notebook;
    gtk_stack_set_visible_child(GTK_STACK(app.stack), app.notebook);
    space_update_button();

    GtkWidget *floating_toggle = gtk_button_new_with_label("☰");
    app.floating_toggle = floating_toggle;
    gtk_style_context_add_class(gtk_widget_get_style_context(floating_toggle),
                                "floating-toggle");
    gtk_widget_set_halign(floating_toggle, GTK_ALIGN_START);
    gtk_widget_set_valign(floating_toggle, GTK_ALIGN_START);
    gtk_widget_set_margin_start(floating_toggle, 10);
    gtk_widget_set_margin_top(floating_toggle, 10);
    gtk_widget_set_tooltip_text(floating_toggle, "Show sidebar (Ctrl+S)");
    g_signal_connect(floating_toggle, "clicked",
                     G_CALLBACK(on_sidebar_toggle_btn), NULL);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), floating_toggle);

    gtk_box_pack_start(GTK_BOX(main_box), overlay, TRUE, TRUE, 0);

    app.status = gtk_label_new("");
    gtk_style_context_add_class(gtk_widget_get_style_context(app.status), "status");
    gtk_label_set_xalign(GTK_LABEL(app.status), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(app.status), PANGO_ELLIPSIZE_MIDDLE);
    gtk_widget_set_margin_start(app.status, 8);
    gtk_widget_set_margin_end(app.status, 8);
    gtk_widget_set_margin_top(app.status, 2);
    gtk_widget_set_margin_bottom(app.status, 2);
    gtk_box_pack_start(GTK_BOX(main_box), app.status, FALSE, FALSE, 0);

    gtk_paned_pack2(GTK_PANED(paned), main_box, TRUE, FALSE);

    /* ---------------- signals ---------------- */
    g_signal_connect(app.back_btn, "clicked", G_CALLBACK(on_back), NULL);
    g_signal_connect(app.forward_btn, "clicked", G_CALLBACK(on_forward), NULL);
    g_signal_connect(app.reload_btn, "clicked", G_CALLBACK(on_reload), NULL);
    g_signal_connect(new_tab_btn, "clicked", G_CALLBACK(on_new_tab), NULL);
    g_signal_connect(app.sidebar_toggle, "clicked",
                     G_CALLBACK(on_sidebar_toggle_btn), NULL);
    g_signal_connect(app.menu_btn, "clicked", G_CALLBACK(on_menu), NULL);
    g_signal_connect(app.split_btn, "clicked",
                     G_CALLBACK(on_split_clicked), NULL);
    g_signal_connect(app.shield_btn, "toggled",
                     G_CALLBACK(on_shield_toggled), NULL);
    g_signal_connect(home_btn, "clicked", G_CALLBACK(on_home), NULL);
    g_signal_connect(app.url_entry, "key-press-event",
                     G_CALLBACK(on_address_key), NULL);
    g_signal_connect(app.find_entry, "search-changed",
                     G_CALLBACK(on_find_changed), NULL);
    g_signal_connect(app.find_entry, "key-press-event",
                     G_CALLBACK(on_find_key), NULL);
    g_signal_connect(app.sidebar, "row-activated",
                     G_CALLBACK(on_sidebar_row), NULL);
    g_signal_connect(app.notebook, "switch-page",
                     G_CALLBACK(on_switch_page), NULL);
    g_signal_connect(app.window, "key-press-event", G_CALLBACK(on_key), NULL);
    g_signal_connect(webkit_web_context_get_default(), "download-started",
                     G_CALLBACK(on_download_started), NULL);

    gtk_widget_show_all(app.window);
    gtk_widget_hide(app.progress);
    gtk_widget_hide(app.status);
    if (app.floating_toggle)
        gtk_widget_set_visible(app.floating_toggle, !app.sidebar_on);
    gtk_revealer_set_reveal_child(GTK_REVEALER(app.find_revealer), FALSE);
    gtk_revealer_set_reveal_child(GTK_REVEALER(app.sidebar_revealer),
                                  app.sidebar_on);
    sync_notebook_tabs();

    space_switch(start_space);

    if (g_getenv("RYTH_ONTOP"))
        gtk_window_set_keep_above(GTK_WINDOW(app.window), TRUE);
#ifdef GDK_WINDOWING_X11
    if (g_getenv("RYTH_PRINT_XID")) {
        GdkWindow *gw = gtk_widget_get_window(app.window);
        if (gw) g_print("XID=%lu\n", (unsigned long)gdk_x11_window_get_xid(gw));
    }
#endif

    apply_ui_theme();
    adblock_init();
    if (app.tabs->len == 0)
        tab_new(app.start_url ? app.start_url : app.home, FALSE);
    if (app.start_url) {
        g_free(app.start_url);
        app.start_url = NULL;
    }
    gtk_window_present(GTK_WINDOW(app.window));
    if (g_getenv("RYTH_NEW_SPACE")) g_idle_add(new_space_idle, NULL);
    if (g_getenv("RYTH_CLOSE_TAB")) {
        tab_new("https://example.com/", FALSE);
        g_timeout_add(5000, close_tab_idle, NULL);
    }
    if (g_getenv("RYTH_SPLIT")) {
        g_timeout_add(2500, split_idle, NULL);
        if (g_getenv("RYTH_SPLIT_OFF"))
            g_timeout_add(6000, split_off_idle, NULL);
    }
    if (g_getenv("RYTH_QUIT")) {
        int ms = g_getenv("RYTH_CLOSE_TAB") ? 7000 : 4000;
        g_timeout_add(ms, quit_idle, NULL);
    }
}

int main(int argc, char **argv) {
    g_set_application_name(APP_NAME);
    g_set_prgname(APP_SLUG);
    migrate_legacy();
    settings_load();
    if (argc > 1) app.start_url = g_strdup(argv[1]);
    app.tabs = g_ptr_array_new();
    app.closed = g_queue_new();

    GtkApplication *gapp = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gapp, "activate", G_CALLBACK(activate), NULL);
    char *argv0[] = { argv[0], NULL };
    int rc = g_application_run(G_APPLICATION(gapp), 1, argv0);
    g_object_unref(gapp);
    return rc;
}
