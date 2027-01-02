#include "mvd_video.h"
#include "video_android.h"
#include "platform.h"

#include <android/log.h>
#include <android/native_window.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

/* Android's hardware H.264 decoder (MediaCodec) behind mvd_video.h. Encoded
 * access units queue up from the stream thread; a decoder thread feeds each
 * to MediaCodec, which decodes and renders straight into the SurfaceView's
 * Surface (the ANativeWindow attached from JNI). The rest of the API keeps
 * the shape the shared code expects (see source/vita/video.c). */

#define TAG "ProjetDevVideo"
#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

#define QUEUE 32
#define PS_MAX 256
#define FRAME_WAIT_US 5000

typedef struct {
    unsigned char *data;
    size_t size;
} Unit;

static Unit g_queue[QUEUE];
static unsigned g_queue_head, g_queue_count;
static PlatLock g_queue_lock = PLAT_LOCK_INIT;
static PlatEvent g_queue_event;
static bool g_event_ready;

static PlatLock g_window_lock = PLAT_LOCK_INIT;
static struct ANativeWindow *g_window;

static PlatLock g_csd_lock = PLAT_LOCK_INIT;
static unsigned char g_sps[PS_MAX], g_pps[PS_MAX];
static size_t g_sps_len, g_pps_len;

static PlatThread g_thread;
static volatile bool g_quit, g_active, g_failed, g_skip_to_idr, g_resync_request;
static volatile unsigned g_decoded, g_errors, g_lost;
static unsigned g_width = 960, g_height = 544;
static volatile unsigned g_pic_w = 960, g_pic_h = 544;
static unsigned long long g_decode_sum_us;
static unsigned g_decode_count, g_decode_max_us;
static char g_status[96] = "idle";

/* Codec, owned by the decoder thread. */
static AMediaCodec *g_codec;

/* Zoom: 0 off, then 1.5x, 2x and 3x, centred at a point (percent). */
static unsigned g_zoom, g_zoom_x = 50, g_zoom_y = 50;
static const float ZOOMS[4] = { 1.0f, 1.5f, 2.0f, 3.0f };

static void set_status(const char *text)
{
    snprintf(g_status, sizeof(g_status), "%s", text);
}

/* ---- Window and parameter sets (called from JNI / the stream thread) ---- */

void video_android_attach_window(struct ANativeWindow *window)
{
    plat_lock(&g_window_lock);
    if (g_window && g_window != window) ANativeWindow_release(g_window);
    if (window) ANativeWindow_acquire(window);
    g_window = window;
    plat_unlock(&g_window_lock);
    if (g_event_ready) plat_event_signal(&g_queue_event);
}

void video_android_set_parameter_sets(const unsigned char *sps, size_t sps_size,
                                      const unsigned char *pps, size_t pps_size)
{
    if (!sps || !pps || !sps_size || !pps_size || sps_size > PS_MAX || pps_size > PS_MAX) return;
    plat_lock(&g_csd_lock);
    memcpy(g_sps, sps, sps_size);
    g_sps_len = sps_size;
    memcpy(g_pps, pps, pps_size);
    g_pps_len = pps_size;
    plat_unlock(&g_csd_lock);
}

static struct ANativeWindow *window_get(void)
{
    plat_lock(&g_window_lock);
    struct ANativeWindow *window = g_window;
    plat_unlock(&g_window_lock);
    return window;
}

/* ---- Queue of encoded access units -------------------------------------- */

static void free_queue(void)
{
    while (g_queue_count) {
        free(g_queue[g_queue_head].data);
        g_queue[g_queue_head].data = NULL;
        g_queue_head = (g_queue_head + 1) % QUEUE;
        --g_queue_count;
    }
}

static bool queue_pop(Unit *out)
{
    plat_lock(&g_queue_lock);
    if (!g_queue_count) {
        plat_unlock(&g_queue_lock);
        return false;
    }
    *out = g_queue[g_queue_head];
    g_queue[g_queue_head].data = NULL;
    g_queue_head = (g_queue_head + 1) % QUEUE;
    --g_queue_count;
    plat_unlock(&g_queue_lock);
    return true;
}

/* An IDR slice or an SPS: decoding can start (again) here. */
static bool has_keyframe(const unsigned char *data, size_t size)
{
    for (size_t i = 0; i + 3 < size; ++i) {
        if (data[i] == 0 && data[i + 1] == 0 && data[i + 2] == 1) {
            const unsigned type = data[i + 3] & 0x1F;
            if (type == 5 || type == 7) return true;
            i += 2;
        }
    }
    return false;
}

/* Keeps the SPS/PPS seen in-band as decoder parameter sets. */
static void scan_parameter_sets(const unsigned char *data, size_t size)
{
    unsigned char sps[PS_MAX], pps[PS_MAX];
    size_t sps_len = 0, pps_len = 0;
    size_t i = 0;
    while (i + 3 < size) {
        size_t sc = 0;
        if (data[i] == 0 && data[i + 1] == 0 && data[i + 2] == 1) sc = 3;
        else if (i + 4 <= size && data[i] == 0 && data[i + 1] == 0 && data[i + 2] == 0 && data[i + 3] == 1) sc = 4;
        if (!sc) {
            ++i;
            continue;
        }
        const size_t nal = i + sc;
        if (nal >= size) break;
        const unsigned type = data[nal] & 0x1F;
        size_t end = nal + 1;
        while (end + 3 <= size) {
            if (end + 3 < size && data[end] == 0 && data[end + 1] == 0 && data[end + 2] == 1) break;
            if (end + 4 < size && data[end] == 0 && data[end + 1] == 0 && data[end + 2] == 0 && data[end + 3] == 1) break;
            if (end == size) break;
            ++end;
        }
        while (end > nal && data[end - 1] == 0) --end;
        const size_t len = end - nal;
        if (type == 7 && len + 4 <= sizeof(sps)) {
            sps[0] = 0; sps[1] = 0; sps[2] = 0; sps[3] = 1;
            memcpy(sps + 4, data + nal, len);
            sps_len = len + 4;
        } else if (type == 8 && len + 4 <= sizeof(pps)) {
            pps[0] = 0; pps[1] = 0; pps[2] = 0; pps[3] = 1;
            memcpy(pps + 4, data + nal, len);
            pps_len = len + 4;
        }
        i = end > i ? end : i + 1;
    }
    if (sps_len && pps_len) video_android_set_parameter_sets(sps, sps_len, pps, pps_len);
}

/* ---- MediaCodec --------------------------------------------------------- */

static void release_codec(void)
{
    if (!g_codec) return;
    AMediaCodec_stop(g_codec);
    AMediaCodec_delete(g_codec);
    g_codec = NULL;
    LOG_I("decoder released");
}

static bool configure_codec(void)
{
    struct ANativeWindow *window = window_get();
    if (!window) return false;
    const unsigned w = g_width ? g_width : 960, h = g_height ? g_height : 544;
    unsigned char sps[PS_MAX], pps[PS_MAX];
    size_t sps_len, pps_len;
    plat_lock(&g_csd_lock);
    memcpy(sps, g_sps, g_sps_len > PS_MAX ? PS_MAX : g_sps_len);
    memcpy(pps, g_pps, g_pps_len > PS_MAX ? PS_MAX : g_pps_len);
    sps_len = g_sps_len;
    pps_len = g_pps_len;
    plat_unlock(&g_csd_lock);

    AMediaFormat *format = AMediaFormat_new();
    if (!format) {
        set_status("mémoire insuffisante (MediaFormat)");
        return false;
    }
    AMediaFormat_setString(format, AMEDIAFORMAT_KEY_MIME, "video/avc");
    AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_WIDTH, (int32_t)w);
    AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_HEIGHT, (int32_t)h);
    AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_MAX_INPUT_SIZE, 2 * 1024 * 1024);
    if (sps_len && pps_len) {
        AMediaFormat_setBuffer(format, "csd-0", (void *)sps, sps_len);
        AMediaFormat_setBuffer(format, "csd-1", (void *)pps, pps_len);
    }

    AMediaCodec *codec = AMediaCodec_createDecoderByType("video/avc");
    if (!codec) {
        AMediaFormat_delete(format);
        set_status("pas de décodeur H.264 sur cet appareil");
        g_failed = true;
        LOG_E("no video/avc decoder");
        return false;
    }
    media_status_t rc = AMediaCodec_configure(codec, format, window, NULL, 0);
    AMediaFormat_delete(format);
    if (rc != AMEDIA_OK) {
        LOG_E("configure failed %d", (int)rc);
        AMediaCodec_delete(codec);
        snprintf(g_status, sizeof(g_status), "config décodeur refusée (%d)", (int)rc);
        return false;
    }
    rc = AMediaCodec_start(codec);
    if (rc != AMEDIA_OK) {
        LOG_E("start failed %d", (int)rc);
        AMediaCodec_delete(codec);
        snprintf(g_status, sizeof(g_status), "démarrage décodeur refusé (%d)", (int)rc);
        return false;
    }
    g_codec = codec;
    g_failed = false;
    snprintf(g_status, sizeof(g_status), "MediaCodec H.264 %ux%u", w, h);
    LOG_I("decoder configured %ux%u (%s)", w, h, sps_len && pps_len ? "csd" : "in-band");
    return true;
}

static void drain_output(void)
{
    if (!g_codec) return;
    for (int n = 0; n < 8; ++n) {
        AMediaCodecBufferInfo info;
        const ssize_t index = AMediaCodec_dequeueOutputBuffer(g_codec, &info, 0);
        if (index == AMEDIACODEC_INFO_TRY_AGAIN_LATER) break;
        if (index == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
            AMediaFormat *out = AMediaCodec_getOutputFormat(g_codec);
            if (out) {
                int32_t w = 0, h = 0;
                AMediaFormat_getInt32(out, AMEDIAFORMAT_KEY_WIDTH, &w);
                AMediaFormat_getInt32(out, AMEDIAFORMAT_KEY_HEIGHT, &h);
                AMediaFormat_delete(out);
                if (w > 0 && h > 0) {
                    g_pic_w = (unsigned)w;
                    g_pic_h = (unsigned)h;
                    snprintf(g_status, sizeof(g_status), "Lecture %dx%d", (int)w, (int)h);
                    LOG_I("picture %dx%d", (int)w, (int)h);
                }
            }
            continue;
        }
        if (index == AMEDIACODEC_INFO_OUTPUT_BUFFERS_CHANGED) continue;
        if (index < 0) break;
        const bool rendered = info.size > 0;
        if (rendered) {
            /* Each access unit carries its enqueue time (plat_ticks, in
             * microseconds) as its presentation time: the gap to the output
             * is the time the decoder spent on that frame. */
            const u64 now = plat_ticks();
            const s64 queued = (s64)info.presentationTimeUs;
            if (queued > 0 && (s64)now >= queued) {
                const unsigned us = (unsigned)((s64)now - queued);
                g_decode_sum_us += us;
                ++g_decode_count;
                if (us > g_decode_max_us) g_decode_max_us = us;
            }
        }
        AMediaCodec_releaseOutputBuffer(g_codec, (size_t)index, rendered);
        if (rendered) ++g_decoded;
    }
}

/* Feeds one access unit, waiting a little if the decoder is busy. */
static void feed_unit(const Unit *unit)
{
    if (!g_codec) return;
    if (g_skip_to_idr && !has_keyframe(unit->data, unit->size)) return;
    for (int tries = 0; tries < 40; ++tries) {
        if (g_quit || !g_codec) return;
        const ssize_t index = AMediaCodec_dequeueInputBuffer(g_codec, FRAME_WAIT_US);
        if (index >= 0) {
            g_skip_to_idr = false;
            size_t capacity = 0;
            uint8_t *buffer = AMediaCodec_getInputBuffer(g_codec, (size_t)index, &capacity);
            if (buffer && capacity >= unit->size) {
                memcpy(buffer, unit->data, unit->size);
                AMediaCodec_queueInputBuffer(g_codec, (size_t)index, 0, unit->size, (uint64_t)plat_ticks(), 0);
            } else {
                AMediaCodec_queueInputBuffer(g_codec, (size_t)index, 0, 0, 0, 0);
                ++g_errors;
                g_skip_to_idr = true;
                g_resync_request = true;
                snprintf(g_status, sizeof(g_status), "image trop grande (%u octets)", (unsigned)unit->size);
                LOG_E("access unit %u bytes too big for the decoder", (unsigned)unit->size);
            }
            return;
        }
        drain_output();
        if (index != AMEDIACODEC_INFO_TRY_AGAIN_LATER) break;
    }
    ++g_lost;
    g_skip_to_idr = true;
    g_resync_request = true;
    LOG_E("decoder busy: access unit dropped");
}

static void decoder_main(void *arg)
{
    (void)arg;
    unsigned failures = 0;
    while (!g_quit) {
        if (g_codec) {
            drain_output();
            Unit unit;
            if (queue_pop(&unit)) {
                feed_unit(&unit);
                free(unit.data);
                continue;
            }
        } else if (window_get()) {
            if (configure_codec()) {
                failures = 0;
            } else if (++failures >= 5) {
                /* Do not spin on a codec that refuses this device. */
                plat_sleep_ns(500000000LL);
                failures = 0;
            }
        }
        plat_event_wait_timeout(&g_queue_event, failures ? 100000000LL : 10000000LL);
    }
    free_queue();
    release_codec();
    set_status("closed");
}

/* ---- mvd_video.h interface ---------------------------------------------- */

bool mvd_video_init(unsigned input_width, unsigned input_height)
{
    const unsigned w = input_width ? input_width : 960, h = input_height ? input_height : 544;
    if (g_active && w == g_width && h == g_height) return true;
    if (g_active) mvd_video_close();
    if (w > 4096 || h > 4096) {
        snprintf(g_status, sizeof(g_status), "%ux%u is too big for the decoder", w, h);
        g_failed = true;
        return false;
    }
    if (!g_event_ready) {
        plat_event_init(&g_queue_event, false);
        g_event_ready = true;
    }
    g_width = w;
    g_height = h;
    g_pic_w = w;
    g_pic_h = h;
    g_failed = false;
    g_skip_to_idr = true;
    g_resync_request = false;
    g_errors = 0;
    g_decoded = 0;
    g_lost = 0;
    g_decode_sum_us = 0;
    g_decode_count = 0;
    g_decode_max_us = 0;
    g_quit = false;
    g_thread = plat_thread_create(decoder_main, NULL, 256 * 1024, plat_thread_priority() - 1,
                                  PLAT_CORE_ANY, false);
    if (!g_thread) {
        set_status("impossible de lancer le thread décodeur");
        g_failed = true;
        return false;
    }
    g_active = true;
    set_status(window_get() ? "décodeur prêt" : "en attente de la surface");
    LOG_I("decoder thread started for %ux%u", w, h);
    return true;
}

void mvd_video_close(void)
{
    if (g_thread) {
        g_quit = true;
        if (g_event_ready) plat_event_signal(&g_queue_event);
        plat_thread_join(g_thread);
        g_thread = NULL;
    }
    plat_lock(&g_queue_lock);
    free_queue();
    plat_unlock(&g_queue_lock);
    g_active = false;
    g_zoom = 0;
    set_status("closed");
}

bool mvd_video_submit(const unsigned char *annex_b, size_t size)
{
    if (!g_active || !annex_b || !size) return false;
    scan_parameter_sets(annex_b, size);
    unsigned char *copy = malloc(size);
    if (!copy) return false;
    memcpy(copy, annex_b, size);
    plat_lock(&g_queue_lock);
    if (g_queue_count == QUEUE) {
        g_lost += g_queue_count;
        free_queue();
        if (!has_keyframe(copy, size)) {
            g_skip_to_idr = true;
            g_resync_request = true;
        }
    }
    g_queue[(g_queue_head + g_queue_count) % QUEUE] = (Unit){ copy, size };
    ++g_queue_count;
    plat_unlock(&g_queue_lock);
    if (g_event_ready) plat_event_signal(&g_queue_event);
    return true;
}

/* Android has six 3DS decode modes and two memory sizes: not applicable. */
void mvd_video_set_hd_mode(int mode) { (void)mode; }
void mvd_video_set_big_work(bool big) { (void)big; }
bool mvd_video_failed(void) { return g_failed; }
bool mvd_video_hd(void) { return g_width > 960; }
bool mvd_video_wide(void) { return true; }

void mvd_video_wide_size(unsigned *width, unsigned *height)
{
    *width = g_pic_w;
    *height = g_pic_h;
}

void mvd_video_set_visible(unsigned width, unsigned height)
{
    (void)width;
    (void)height;
}

/* MediaCodec renders into the Surface itself; there is no GPU surface to
 * take back from the decoder. */
const void *mvd_video_take_gpu_frame(void) { return NULL; }
void mvd_video_release_gpu_frame(void) {}
unsigned mvd_video_ready_frames(void) { return 0; }
void mvd_video_skip_oldest_frame(void) {}
size_t mvd_video_ready_frame_bytes(unsigned index) { (void)index; return 0; }
unsigned mvd_video_ready_frame_age_us(unsigned index) { (void)index; return 0; }
void mvd_video_hd_skip_one(void) {}
bool mvd_video_hd_halving(void) { return false; }
void mvd_video_skip_ready_frame(unsigned index) { (void)index; }

void mvd_video_resync(void)
{
    g_skip_to_idr = true;
    ++g_lost;
}

bool mvd_video_take_resync_request(void)
{
    const bool requested = g_resync_request;
    g_resync_request = false;
    return requested;
}

unsigned mvd_video_drop_backlog(void)
{
    plat_lock(&g_queue_lock);
    const unsigned dropped = g_queue_count;
    free_queue();
    plat_unlock(&g_queue_lock);
    g_skip_to_idr = true;
    g_resync_request = true;
    return dropped;
}

bool mvd_video_toggle_zoom(void)
{
    g_zoom = (g_zoom + 1) % 4;
    return g_zoom != 0;
}

bool mvd_video_set_zoom(unsigned level, unsigned x_percent, unsigned y_percent)
{
    g_zoom = level < 4 ? level : 0;
    g_zoom_x = x_percent <= 100 ? x_percent : 50;
    g_zoom_y = y_percent <= 100 ? y_percent : 50;
    return g_zoom != 0;
}

bool mvd_video_pan_to_touch(unsigned touch_x, unsigned touch_y)
{
    if (!g_zoom) return false;
    g_zoom_x = touch_x * 100 / 320;
    g_zoom_y = touch_y * 100 / 240;
    if (g_zoom_x > 100) g_zoom_x = 100;
    if (g_zoom_y > 100) g_zoom_y = 100;
    return true;
}

bool mvd_video_pan_to(unsigned x_permille, unsigned y_permille)
{
    if (!g_zoom) return false;
    g_zoom_x = (x_permille > 1000 ? 1000 : x_permille) / 10;
    g_zoom_y = (y_permille > 1000 ? 1000 : y_permille) / 10;
    return true;
}

bool mvd_video_zoomed(void) { return g_zoom != 0; }

void mvd_video_view_crop(float *x, float *y, float *w, float *h)
{
    const float size = 1.0f / ZOOMS[g_zoom];
    float cx = (float)g_zoom_x / 100.0f - size / 2.0f, cy = (float)g_zoom_y / 100.0f - size / 2.0f;
    cx = cx < 0.0f ? 0.0f : cx > 1.0f - size ? 1.0f - size : cx;
    cy = cy < 0.0f ? 0.0f : cy > 1.0f - size ? 1.0f - size : cy;
    *x = cx;
    *y = cy;
    *w = *h = size;
}

unsigned mvd_video_zoom_level(void) { return g_zoom; }

void mvd_video_zoom_position(unsigned *x, unsigned *y)
{
    *x = g_zoom_x;
    *y = g_zoom_y;
}

bool mvd_video_active(void) { return g_active; }
unsigned mvd_video_decoded_frames(void) { return g_decoded; }
unsigned mvd_video_pending_units(void) { return g_queue_count; }
unsigned mvd_video_frames_lost(void) { return g_lost; }

void mvd_video_decode_totals(unsigned long long *sum_us, unsigned *count, unsigned *max_us, bool reset_max)
{
    *sum_us = g_decode_sum_us;
    *count = g_decode_count;
    *max_us = g_decode_max_us;
    if (reset_max) g_decode_max_us = 0;
}

unsigned mvd_video_errors(void) { return g_errors; }
bool mvd_video_picture_dark(void) { return false; }
const char *mvd_video_status(void) { return g_status; }
