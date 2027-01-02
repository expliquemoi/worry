#include "youtube.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "http_client.h"
#include <jansson.h>

static bool g_selected = false;

void youtube_select(bool on) { g_selected = on; }
bool youtube_selected(void) { return g_selected; }
bool youtube_load_login(void *client) { (void)client; return false; }
bool youtube_begin_login(void *client) { (void)client; return false; }
void youtube_sign_out(void) { }
bool youtube_available(void) { return true; }

/* Extract the first occurrence of a balanced JSON object starting at *p
 * (which must point at '{'). Returns a malloc'd null-terminated string or
 * NULL on failure. */
static char *extract_balanced_json(const char *p)
{
    if (!p || *p != '{') return NULL;
    int depth = 0;
    bool in_str = false;
    bool esc = false;
    const char *start = p;
    const char *q = p;
    for (; *q; ++q) {
        if (in_str) {
            if (esc) { esc = false; continue; }
            if (*q == '\\') { esc = true; continue; }
            if (*q == '"') in_str = false;
            continue;
        }
        if (*q == '"') { in_str = true; continue; }
        if (*q == '{') depth++;
        else if (*q == '}') {
            depth--;
            if (depth == 0) {
                size_t len = (size_t)(q - start + 1);
                char *out = (char *)malloc(len + 1);
                if (!out) return NULL;
                memcpy(out, start, len);
                out[len] = '\0';
                return out;
            }
        }
    }
    return NULL;
}

bool youtube_resolve_stream(const char *video_id, char *out_url, size_t size,
                            unsigned *width, unsigned *height)
{
    if (out_url && size) out_url[0] = '\0';
    if (width) *width = 0;
    if (height) *height = 0;

    if (!video_id || !video_id[0]) {
        fprintf(stderr, "youtube_resolve_stream: missing video id\n");
        return false;
    }

    /* Build watch URL. */
    char url[256];
    snprintf(url, sizeof(url), "https://www.youtube.com/watch?v=%s", video_id);

    const char *headers[] = {
        "Accept-Language: en-US,en;q=0.9",
    };
    HttpResponse resp;
    memset(&resp, 0, sizeof(resp));
    if (!http_request("GET", url, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36",
                      headers, 1, NULL, 0, &resp) || resp.status != 200 || !resp.body) {
        fprintf(stderr, "youtube_resolve_stream: http fetch failed (status=%ld): %s\n",
                resp.status, resp.error);
        http_response_free(&resp);
        return false;
    }

    /* Find ytInitialPlayerResponse. */
    const char *marker = "ytInitialPlayerResponse";
    const char *p = strstr(resp.body, marker);
    char *json = NULL;
    if (p) {
        p = strchr(p, '{');
        if (p) json = extract_balanced_json(p);
    }
    if (!json) {
        /* Try the alternate marker used in some pages. */
        const char *m2 = "playerResponse";
        p = strstr(resp.body, m2);
        if (p) {
            p = strchr(p, '{');
            if (p) json = extract_balanced_json(p);
        }
    }
    http_response_free(&resp);

    if (!json) {
        fprintf(stderr, "youtube_resolve_stream: could not extract player response\n");
        return false;
    }

    json_error_t err;
    json_t *root = json_loads(json, 0, &err);
    free(json);
    if (!root) {
        fprintf(stderr, "youtube_resolve_stream: json parse error: %s\n", err.text);
        return false;
    }

    json_t *streaming = json_object_get(root, "streamingData");
    if (!json_is_object(streaming)) {
        fprintf(stderr, "youtube_resolve_stream: no streamingData (video may be unavailable or age-restricted)\n");
        json_decref(root);
        return false;
    }

    /* Collect candidate formats from both 'formats' (progressive) and
     * 'adaptiveFormats' (video-only). Prefer combined (audio+video) up to
     * 1440p; fall back to highest video-only up to 1440p. */
    struct { char url[2048]; unsigned h; bool has_audio; } best;
    memset(&best, 0, sizeof(best));
    best.h = 0;

    const char *keys[2] = { "formats", "adaptiveFormats" };
    for (int ki = 0; ki < 2; ++ki) {
        json_t *arr = json_object_get(streaming, keys[ki]);
        if (!json_is_array(arr)) continue;
        size_t n = json_array_size(arr);
        for (size_t i = 0; i < n; ++i) {
            json_t *f = json_array_get(arr, i);
            if (!json_is_object(f)) continue;
            json_t *urlj = json_object_get(f, "url");
            const char *u = json_is_string(urlj) ? json_string_value(urlj) : NULL;
            if (!u) continue; /* ciphered/signature URLs not supported here */
            unsigned h = 0;
            json_t *hj = json_object_get(f, "height");
            if (json_is_integer(hj)) h = (unsigned)json_integer_value(hj);
            /* Some adaptive entries report qualityLabel instead of height. */
            if (h == 0) {
                json_t *ql = json_object_get(f, "qualityLabel");
                if (json_is_string(ql)) {
                    const char *s = json_string_value(ql);
                    unsigned v = 0;
                    sscanf(s, "%u", &v);
                    if (v > 0) h = v;
                }
            }
            if (h == 0 || h > 1440) continue;

            /* Determine if the format carries audio. */
            bool has_audio = false;
            json_t *mc = json_object_get(f, "mimeType");
            const char *mt = json_is_string(mc) ? json_string_value(mc) : "";
            if (strstr(mt, "audio") || json_object_get(f, "audioQuality")) has_audio = true;
            /* Progressive formats always have audio; adaptive video-only lack audioQuality. */
            if (strcmp(keys[ki], "formats") == 0) has_audio = true;

            /* Prefer: has_audio over not, then higher height. */
            bool better = false;
            if (best.h == 0) better = true;
            else if (has_audio && !best.has_audio) better = true;
            else if (has_audio == best.has_audio && h > best.h) better = true;
            if (better) {
                best.h = h;
                best.has_audio = has_audio;
                strncpy(best.url, u, sizeof(best.url) - 1);
                best.url[sizeof(best.url) - 1] = '\0';
                if (width) *width = h;
                /* Guess width from height (16:9). */
                if (height) *height = h;
            }
        }
    }

    json_decref(root);

    if (best.h == 0 || !best.url[0]) {
        fprintf(stderr, "youtube_resolve_stream: no usable format <= 1440p found\n");
        return false;
    }

    if (size && out_url) {
        strncpy(out_url, best.url, size - 1);
        out_url[size - 1] = '\0';
    }
    if (height) *height = best.h;
    if (width) *width = (unsigned)((double)best.h * 16.0 / 9.0);

    if (!best.has_audio) {
        fprintf(stderr, "youtube_resolve_stream: warning: selected format has no audio (video-only)\n");
    }
    return true;
}
