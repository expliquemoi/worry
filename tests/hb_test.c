/* Host test for the Homebrew Hub client: parse a search answer saved on
 * disk (tests/hb_sample.json) through fake HTTP callbacks.
 *
 *   gcc -O2 -Wall -Wextra -Iinclude tests/hb_test.c source/homebrew_hub.c \
 *       $(pkg-config --cflags --libs jansson) -o /tmp/hb_test
 *   /tmp/hb_test tests/hb_sample.json GB [query]
 */
#include "homebrew_hub.h"
#include "http_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *g_sample;

bool http_request(const char *method, const char *url, const char *user_agent, const char *const *headers,
                  size_t header_count, const char *body, size_t max_response, HttpResponse *r)
{
    (void)method; (void)user_agent; (void)headers; (void)header_count; (void)body; (void)max_response;
    memset(r, 0, sizeof(*r));
    printf("url: %s\n", url);
    if (!strstr(url, "/api/search")) {
        snprintf(r->error, sizeof(r->error), "unexpected URL %s", url);
        return false;
    }
    FILE *f = fopen(g_sample, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    r->body = calloc(1, (size_t)n + 1);
    r->size = fread(r->body, 1, (size_t)n, f);
    fclose(f);
    r->status = 200;
    return true;
}
void http_response_free(HttpResponse *r) { free(r->body); r->body = NULL; }
void http_next_request(long timeout_seconds, HttpProgress progress, void *context)
{
    (void)timeout_seconds; (void)progress; (void)context;
}

int main(int argc, char **argv)
{
    g_sample = argc > 1 ? argv[1] : "tests/hb_sample.json";
    const char *platform = argc > 2 ? argv[2] : "GB";
    const char *query = argc > 3 ? argv[3] : "";
    const int n = hb_fetch(platform, query, 1);
    if (n < 0) {
        printf("fetch failed: %s\n", hb_error());
        return 1;
    }
    printf("platform %s: page %d/%d, total %d, kept %d\n", platform, hb_page(), hb_pages(), hb_total(), n);
    for (int i = 0; i < hb_count(); ++i) {
        const HbGame *g = hb_at(i);
        char path[256] = "";
        hb_rom_path(i, path, sizeof(path));
        printf("  [%d] %-28s by %-22s file=%s base=%s -> %s\n", i, g->title, g->author, g->file, g->basepath, path);
    }
    return 0;
}
