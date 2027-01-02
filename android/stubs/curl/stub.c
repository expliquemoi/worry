#include <curl/curl.h>

#include <stdarg.h>
#include <stdlib.h>

/* Temporary libcurl stand-in: see curl/curl.h. Requests fail at once so the
 * app's error paths say the network part is not in this build yet. */

static char g_dummy;

CURLcode curl_global_init(long flags)
{
    (void)flags;
    return CURLE_OK;
}
void curl_global_cleanup(void) {}
CURL *curl_easy_init(void) { return (CURL *)&g_dummy; }
void curl_easy_cleanup(CURL *curl) { (void)curl; }
void curl_easy_reset(CURL *curl) { (void)curl; }

CURLcode curl_easy_setopt(CURL *curl, int option, ...)
{
    (void)curl;
    (void)option;
    return CURLE_OK;
}

CURLcode curl_easy_perform(CURL *curl)
{
    (void)curl;
    return CURLE_COULDNT_RESOLVE_HOST;
}

CURLcode curl_easy_getinfo(CURL *curl, int info, ...)
{
    (void)curl;
    (void)info;
    return CURLE_RECV_ERROR;
}

CURLcode curl_easy_send(CURL *curl, const void *buffer, size_t length, size_t *sent)
{
    (void)curl;
    (void)buffer;
    (void)length;
    if (sent) *sent = 0;
    return CURLE_SEND_ERROR;
}

CURLcode curl_easy_recv(CURL *curl, void *buffer, size_t length, size_t *received)
{
    (void)curl;
    (void)buffer;
    (void)length;
    if (received) *received = 0;
    return CURLE_RECV_ERROR;
}

const char *curl_easy_strerror(CURLcode code)
{
    switch (code) {
    case CURLE_OK: return "No error";
    case CURLE_COULDNT_RESOLVE_HOST: return "Network unavailable: this Android build has no libcurl yet";
    default: return "Network unavailable: this Android build has no libcurl yet";
    }
}

char *curl_easy_escape(CURL *curl, const char *text, int length)
{
    (void)curl;
    (void)text;
    (void)length;
    return NULL;
}

void curl_free(void *memory) { free(memory); }

struct curl_slist *curl_slist_append(struct curl_slist *list, const char *text)
{
    (void)text;
    return list;
}

void curl_slist_free_all(struct curl_slist *list) { (void)list; }

CURLM *curl_multi_init(void) { return (CURLM *)&g_dummy; }
CURLMcode curl_multi_add_handle(CURLM *multi, CURL *easy)
{
    (void)multi;
    (void)easy;
    return CURLM_OK;
}
CURLMcode curl_multi_remove_handle(CURLM *multi, CURL *easy)
{
    (void)multi;
    (void)easy;
    return CURLM_OK;
}
CURLMcode curl_multi_perform(CURLM *multi, int *running)
{
    (void)multi;
    if (running) *running = 0;
    return CURLM_OK;
}
CURLMsg *curl_multi_info_read(CURLM *multi, int *left)
{
    (void)multi;
    if (left) *left = 0;
    return NULL;
}
CURLSH *curl_share_init(void) { return (CURLSH *)&g_dummy; }
CURLSHcode curl_share_setopt(CURLSH *share, int option, ...)
{
    (void)share;
    (void)option;
    return 0;
}
