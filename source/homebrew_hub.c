#include "homebrew_hub.h"

#include "app_paths.h"
#include "http_client.h"

#include <jansson.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define HB_API "https://hh3.gbdev.io/api/search?platform="
#define HB_STATIC "https://hh3.gbdev.io/static/"
#define HB_MAX_ROM (8u * 1024u * 1024u)
#define HB_RETRO_DIR APP_DATA_DIR "/retro"

static HbGame g_games[HB_PAGE_MAX];
static int g_count;
static int g_page, g_pages, g_total;
static char g_error[160];
static char g_last_path[512];

static void encode_path(const char *in, char *out, size_t size);

static bool gem_ext(const char *file)
{
    const size_t n = strlen(file);
    return (n > 3 && (!strcmp(file + n - 3, ".gb"))) || (n > 4 && !strcmp(file + n - 4, ".gbc"));
}

/* A few entries name several authors, a string, or nothing. */
static void dev_name(const json_t *dev, char *out, size_t size)
{
    out[0] = '\0';
    if (json_is_string(dev)) {
        snprintf(out, size, "%s", json_string_value(dev));
    } else if (json_is_object(dev)) {
        const json_t *name = json_object_get(dev, "name");
        if (json_is_string(name)) snprintf(out, size, "%s", json_string_value(name));
    } else if (json_is_array(dev)) {
        const json_t *first = json_array_get(dev, 0);
        if (json_is_object(first)) {
            const json_t *name = json_object_get(first, "name");
            if (json_is_string(name)) snprintf(out, size, "%s", json_string_value(name));
        }
    }
}

/* The file to download: the default playable ROM, else any playable ROM,
 * else the default file. Manuals, covers and zips are skipped. */
static bool pick_file(const json_t *files, char *out, size_t size)
{
    if (!json_is_array(files)) return false;
    const json_t *fallback = NULL, *def = NULL;
    const size_t n = json_array_size(files);
    for (size_t i = 0; i < n; ++i) {
        const json_t *f = json_array_get(files, i);
        if (!json_is_object(f)) continue;
        const json_t *fn = json_object_get(f, "filename");
        if (!json_is_string(fn)) continue;
        const char *name = json_string_value(fn);
        if (!gem_ext(name)) continue;
        const bool playable = json_is_true(json_object_get(f, "playable"));
        const bool is_default = json_is_true(json_object_get(f, "default"));
        if (playable && is_default) {
            snprintf(out, size, "%s", name);
            return true;
        }
        if (playable && !fallback) fallback = fn;
        if (is_default && !def) def = fn;
    }
    const json_t *chosen = fallback ? fallback : def;
    if (!chosen) return false;
    snprintf(out, size, "%s", json_string_value(chosen));
    return true;
}

int hb_fetch(const char *platform, const char *query, int page)
{
    g_error[0] = '\0';
    g_count = 0;
    if (!platform || !platform[0]) {
        snprintf(g_error, sizeof(g_error), "No platform");
        return -1;
    }
    if (page < 1) page = 1;
    char url[256];
    snprintf(url, sizeof(url), HB_API "%s&page=%d", platform, page);
    if (query && query[0]) {
        /* The API's "title" filter matches any title that contains it. */
        char enc[192];
        encode_path(query, enc, sizeof(enc));
        const size_t used = strlen(url);
        snprintf(url + used, sizeof(url) - used, "&title=%s", enc);
    }
    HttpResponse r;
    memset(&r, 0, sizeof(r));
    http_next_request(45, NULL, NULL);
    if (!http_request("GET", url, "Worry/" APP_VERSION, NULL, 0, NULL, 1u << 20, &r)) {
        snprintf(g_error, sizeof(g_error), "%s", r.error[0] ? r.error : "Network error");
        http_response_free(&r);
        return -1;
    }
    if (r.status != 200 || !r.body) {
        snprintf(g_error, sizeof(g_error), "Homebrew Hub: HTTP %ld", r.status);
        http_response_free(&r);
        return -1;
    }
    json_error_t jerr;
    json_t *root = json_loads(r.body, 0, &jerr);
    http_response_free(&r);
    if (!root) {
        snprintf(g_error, sizeof(g_error), "Bad answer from Homebrew Hub");
        return -1;
    }
    g_total = (int)json_integer_value(json_object_get(root, "results"));
    g_pages = (int)json_integer_value(json_object_get(root, "page_total"));
    g_page = page;
    if (g_pages < 1) g_pages = 1;
    const json_t *entries = json_object_get(root, "entries");
    const size_t n = json_is_array(entries) ? json_array_size(entries) : 0;
    for (size_t i = 0; i < n && g_count < HB_PAGE_MAX; ++i) {
        const json_t *e = json_array_get(entries, i);
        if (!json_is_object(e)) continue;
        const json_t *slug = json_object_get(e, "slug");
        const json_t *title = json_object_get(e, "title");
        if (!json_is_string(slug) || !json_is_string(title)) continue;
        HbGame *g = &g_games[g_count];
        memset(g, 0, sizeof(*g));
        snprintf(g->slug, sizeof(g->slug), "%s", json_string_value(slug));
        snprintf(g->title, sizeof(g->title), "%s", json_string_value(title));
        dev_name(json_object_get(e, "developer"), g->author, sizeof(g->author));
        if (!pick_file(json_object_get(e, "files"), g->file, sizeof(g->file))) continue;
        const json_t *base = json_object_get(e, "basepath");
        snprintf(g->basepath, sizeof(g->basepath), "%s",
                 json_is_string(base) ? json_string_value(base) : "database-gb");
        ++g_count;
    }
    json_decref(root);
    if (g_count == 0)
        snprintf(g_error, sizeof(g_error), query && query[0] ? "No game matches that search" : "No games on this page");
    return g_count;
}

int hb_count(void) { return g_count; }
const HbGame *hb_at(int index) { return index >= 0 && index < g_count ? &g_games[index] : NULL; }
int hb_page(void) { return g_page; }
int hb_pages(void) { return g_pages; }
int hb_total(void) { return g_total; }
const char *hb_error(void) { return g_error; }
const char *hb_last_path(void) { return g_last_path; }

bool hb_rom_path(int index, char *out, size_t size)
{
    const HbGame *g = hb_at(index);
    if (!g || !out || size == 0) return false;
    const size_t n = strlen(g->file);
    const char *ext = (n > 4 && !strcmp(g->file + n - 4, ".gbc")) ? "gbc" : "gb";
    snprintf(out, size, HB_RETRO_DIR "/%s.%s", g->slug, ext);
    return true;
}

bool hb_rom_exists(int index, char *out, size_t size)
{
    char path[512];
    if (!hb_rom_path(index, path, sizeof(path))) return false;
    if (out) snprintf(out, size, "%s", path);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

/* The API's paths may hold folders and spaces; keep '/' and encode the rest. */
static void encode_path(const char *in, char *out, size_t size)
{
    static const char HEX[] = "0123456789ABCDEF";
    size_t o = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && o + 4 < size; ++p) {
        const bool keep = (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') ||
                          *p == '-' || *p == '_' || *p == '.' || *p == '~' || *p == '/';
        if (keep) {
            out[o++] = (char)*p;
        } else {
            out[o++] = '%';
            out[o++] = HEX[*p >> 4];
            out[o++] = HEX[*p & 0x0F];
        }
    }
    out[o] = '\0';
}

bool hb_download(int index, char *out_path, size_t out_size)
{
    g_error[0] = '\0';
    const HbGame *g = hb_at(index);
    if (!g) {
        snprintf(g_error, sizeof(g_error), "No game selected");
        return false;
    }
    char path[512];
    hb_rom_path(index, path, sizeof(path));
    char slug[96], file[256], url[512];
    encode_path(g->slug, slug, sizeof(slug));
    encode_path(g->file, file, sizeof(file));
    snprintf(url, sizeof(url), HB_STATIC "%s/entries/%s/%s", g->basepath, slug, file);

    HttpResponse r;
    memset(&r, 0, sizeof(r));
    http_next_request(120, NULL, NULL);
    if (!http_request("GET", url, "Worry/" APP_VERSION, NULL, 0, NULL, HB_MAX_ROM, &r)) {
        snprintf(g_error, sizeof(g_error), "%s", r.error[0] ? r.error : "Network error");
        http_response_free(&r);
        return false;
    }
    if (r.status != 200 || !r.body || r.size < 0x150) {
        snprintf(g_error, sizeof(g_error), "Download failed: HTTP %ld", r.status);
        http_response_free(&r);
        return false;
    }
    if (r.body[0] == '<') {
        snprintf(g_error, sizeof(g_error), "Download returned a web page, not a ROM");
        http_response_free(&r);
        return false;
    }
    mkdir(APP_DATA_DIR, 0777);
    mkdir(HB_RETRO_DIR, 0777);
    char part[520];
    snprintf(part, sizeof(part), "%s.part", path);
    FILE *f = fopen(part, "wb");
    bool ok = false;
    if (f) {
        ok = fwrite(r.body, 1, r.size, f) == r.size;
        ok = fclose(f) == 0 && ok;
        if (ok) {
            remove(path);
            ok = rename(part, path) == 0;
        }
        if (!ok) remove(part);
    }
    http_response_free(&r);
    if (!ok) {
        snprintf(g_error, sizeof(g_error), "Can't write the ROM to the SD card");
        return false;
    }
    snprintf(g_last_path, sizeof(g_last_path), "%s", path);
    if (out_path && out_size) snprintf(out_path, out_size, "%s", path);
    return true;
}
