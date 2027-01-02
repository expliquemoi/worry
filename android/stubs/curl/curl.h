#pragma once

/* Temporary libcurl stand-in while the Android port has no libcurl build yet.
 * It has the names source/http_client.c and the updater use; every transfer
 * fails with a clear message, so the app starts and the menus work. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int64_t curl_off_t;
typedef int CURLcode;
typedef int CURLMcode;
typedef int CURLSHcode;
typedef void CURL;
typedef void CURLM;
typedef void CURLSH;

struct curl_slist {
    char *data;
    struct curl_slist *next;
};

struct curl_blob {
    void *data;
    size_t len;
    unsigned int flags;
};

#define CURL_GLOBAL_DEFAULT 0
#define CURL_BLOB_NOCOPY 1
#define CURL_HTTP_VERSION_1_1 2
#define CURL_LOCK_DATA_DNS 1
#define CURL_LOCK_DATA_SSL_SESSION 2
#define CURL_LOCK_DATA_CONNECT 5
#define CURLSHOPT_SHARE 1
#define CURLMSG_DONE 1
#define CURLM_OK 0

#define CURLE_OK 0
#define CURLE_COULDNT_RESOLVE_HOST 6
#define CURLE_SSL_CONNECT_ERROR 35
#define CURLE_ABORTED_BY_CALLBACK 42
#define CURLE_PEER_FAILED_VERIFICATION 51
#define CURLE_SEND_ERROR 55
#define CURLE_RECV_ERROR 56
#define CURLE_SSL_CERTPROBLEM 58
#define CURLE_SSL_CIPHER 59
#define CURLE_SSL_CACERT_BADFILE 77
#define CURLE_AGAIN 81
#define CURLE_SSL_ISSUER_ERROR 83

enum {
    CURLOPT_URL = 10002,
    CURLOPT_WRITEDATA,
    CURLOPT_WRITEFUNCTION,
    CURLOPT_USERAGENT,
    CURLOPT_HTTPHEADER,
    CURLOPT_POST,
    CURLOPT_POSTFIELDS,
    CURLOPT_POSTFIELDSIZE,
    CURLOPT_CUSTOMREQUEST,
    CURLOPT_FOLLOWLOCATION,
    CURLOPT_TIMEOUT,
    CURLOPT_CONNECTTIMEOUT,
    CURLOPT_NOSIGNAL,
    CURLOPT_MAXCONNECTS,
    CURLOPT_SHARE,
    CURLOPT_DNS_CACHE_TIMEOUT,
    CURLOPT_HTTP_VERSION,
    CURLOPT_ACCEPT_ENCODING,
    CURLOPT_SSL_VERIFYPEER,
    CURLOPT_SSL_VERIFYHOST,
    CURLOPT_SSL_CTX_FUNCTION,
    CURLOPT_SSL_CTX_DATA,
    CURLOPT_CAINFO_BLOB,
    CURLOPT_NOPROGRESS,
    CURLOPT_XFERINFOFUNCTION,
    CURLOPT_XFERINFODATA,
    CURLOPT_ERRORBUFFER,
    CURLOPT_CONNECT_ONLY,
};

enum {
    CURLINFO_RESPONSE_CODE = 0x200000,
    CURLINFO_OS_ERRNO,
    CURLINFO_NAMELOOKUP_TIME_T,
    CURLINFO_CONNECT_TIME_T,
    CURLINFO_APPCONNECT_TIME_T,
    CURLINFO_TOTAL_TIME_T,
    CURLINFO_SIZE_UPLOAD_T,
};

typedef struct {
    int msg;
    CURL *easy_handle;
    union {
        CURLcode result;
    } data;
} CURLMsg;

CURLcode curl_global_init(long flags);
void curl_global_cleanup(void);
CURL *curl_easy_init(void);
void curl_easy_cleanup(CURL *curl);
void curl_easy_reset(CURL *curl);
CURLcode curl_easy_setopt(CURL *curl, int option, ...);
CURLcode curl_easy_perform(CURL *curl);
CURLcode curl_easy_getinfo(CURL *curl, int info, ...);
CURLcode curl_easy_send(CURL *curl, const void *buffer, size_t length, size_t *sent);
CURLcode curl_easy_recv(CURL *curl, void *buffer, size_t length, size_t *received);
const char *curl_easy_strerror(CURLcode code);
char *curl_easy_escape(CURL *curl, const char *text, int length);
void curl_free(void *memory);
struct curl_slist *curl_slist_append(struct curl_slist *list, const char *text);
void curl_slist_free_all(struct curl_slist *list);
CURLM *curl_multi_init(void);
CURLMcode curl_multi_add_handle(CURLM *multi, CURL *easy);
CURLMcode curl_multi_remove_handle(CURLM *multi, CURL *easy);
CURLMcode curl_multi_perform(CURLM *multi, int *running);
CURLMsg *curl_multi_info_read(CURLM *multi, int *left);
CURLSH *curl_share_init(void);
CURLSHcode curl_share_setopt(CURLSH *share, int option, ...);

#ifdef __cplusplus
}
#endif
