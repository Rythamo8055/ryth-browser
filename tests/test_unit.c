#define main app_main
#include "../main.c"
#undef main

#include <glib/gstdio.h>
#include <unistd.h>

static int failures;
static int checks;

static void ok(int cond, const char *what) {
    checks++;
    if (cond) {
        printf("PASS %s\n", what);
    } else {
        printf("FAIL %s\n", what);
        failures++;
    }
}

static void eq(const char *got, const char *want, const char *what) {
    checks++;
    if (got && want && !strcmp(got, want)) {
        printf("PASS %s\n", what);
    } else {
        printf("FAIL %s (got '%s' want '%s')\n", what,
               got ? got : "(null)", want ? want : "(null)");
        failures++;
    }
}

int main(void) {
    char *tmp = g_strdup_printf("/tmp/tern-unit-%d", (int)getpid());
    g_mkdir_with_parents(tmp, 0700);
    g_setenv("XDG_DATA_HOME", tmp, TRUE);
    g_setenv("XDG_CONFIG_HOME", tmp, TRUE);
    g_setenv("HOME", tmp, TRUE);

    app.search_engine = g_strdup("duckduckgo");
    app.home = g_strdup("about:newtab");
    app.spaces = g_ptr_array_new();

    /* URL normalization */
    char *u;
    u = normalize_url("example.com"); eq(u, "https://example.com", "bare domain gets https"); g_free(u);
    u = normalize_url("https://example.com/a"); eq(u, "https://example.com/a", "https URL unchanged"); g_free(u);
    u = normalize_url("about:newtab"); eq(u, "about:newtab", "newtab URL unchanged"); g_free(u);
    u = normalize_url("tern:newtab"); eq(u, "about:newtab", "tern:newtab alias"); g_free(u);
    u = normalize_url("!w Linux"); ok(u && strstr(u, "en.wikipedia.org") != NULL, "!w Wikipedia"); g_free(u);
    u = normalize_url("!gh gtk"); ok(u && strstr(u, "github.com") != NULL, "!gh GitHub"); g_free(u);
    u = normalize_url("!yt lofi"); ok(u && strstr(u, "youtube.com/results") != NULL, "!yt YouTube"); g_free(u);
    u = normalize_url("!g cats"); ok(u && strstr(u, "google.com/search") != NULL, "!g Google"); g_free(u);
    u = normalize_url("hello world"); ok(u && strstr(u, "duckduckgo.com") != NULL, "plain text searches"); g_free(u);

    /* Hosts / newtab */
    char *h = host_of("https://example.com/path?q=1");
    eq(h, "example.com", "host extraction"); g_free(h);
    h = host_of("about:blank"); eq(h, "", "hostless URI"); g_free(h);
    ok(is_newtab("about:newtab"), "is_newtab true");
    ok(is_newtab("tern:newtab"), "is_newtab tern alias");
    ok(!is_newtab("https://example.com"), "is_newtab false");

    /* Search engines */
    g_free(app.search_engine);
    app.search_engine = g_strdup("google");
    eq(engine_url(), "https://www.google.com/search?q=", "Google engine URL");
    g_free(app.search_engine);
    app.search_engine = g_strdup("bing");
    eq(engine_url(), "https://www.bing.com/search?q=", "Bing engine URL");
    g_free(app.search_engine);
    app.search_engine = g_strdup("brave");
    eq(engine_url(), "https://search.brave.com/search?q=", "Brave engine URL");
    g_free(app.search_engine);
    app.search_engine = g_strdup("startpage");
    eq(engine_url(), "https://www.startpage.com/sp/search?query=", "Startpage engine URL");
    g_free(app.search_engine);
    app.search_engine = g_strdup("duckduckgo");

    /* TSV sanitising */
    char bad[] = "a\tb\nc\rd";
    sanitize_tsv(bad);
    eq(bad, "a b c d", "TSV sanitizer");

    /* History writer */
    history_add("https://example.com/one", "One");
    history_add("https://example.com/two", "Two");
    char *hist = data_file("history.tsv");
    char *data = NULL;
    gsize len = 0;
    ok(g_file_get_contents(hist, &data, &len, NULL) &&
       strstr(data, "https://example.com/one") &&
       strstr(data, "https://example.com/two"), "history writes two rows");
    g_free(data);
    g_free(hist);

    /* Settings + space persistence */
    g_free(app.home);
    app.home = g_strdup("https://example.com/");
    app.active_space = 1;
    Space *s1 = g_new0(Space, 1);
    s1->name = g_strdup("Personal");
    s1->color = g_strdup("#ff7a4d");
    Space *s2 = g_new0(Space, 1);
    s2->name = g_strdup("Work");
    s2->color = g_strdup("#6ec6ff");
    g_ptr_array_add(app.spaces, s1);
    g_ptr_array_add(app.spaces, s2);
    settings_save();

    g_free(app.space_spec);
    app.space_spec = NULL;
    settings_load();
    ok(app.space_spec && strstr(app.space_spec, "Personal|#ff7a4d") &&
       strstr(app.space_spec, "Work|#6ec6ff"), "settings round-trip spaces");
    eq(app.home, "https://example.com/", "settings round-trip home");
    ok(app.saved_space == 1, "settings round-trip active space");

    printf("\n%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
