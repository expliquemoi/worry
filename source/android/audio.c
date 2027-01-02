#include "platform.h"
#include "diagnostic.h"

#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <stdlib.h>
#include <string.h>

/* The phone has one output for all of Worry's sound, so the channels
 * are mixed here (as on the Vita): a thread fills 256-frame blocks at 48 kHz,
 * resampling each channel and adding them up, and OpenSL ES plays them. */

#define OUT_RATE 48000
#define GRAIN 256
#define SL_BUFFERS 4

/* As ndsp's: free, waiting, playing, finished. */
enum { BUF_FREE, BUF_QUEUED, BUF_PLAYING, BUF_DONE };

typedef struct {
    bool open, paused, smooth;
    unsigned channels;
    float step; /* source frames per output frame */
    float left, right;
    PlatAudioBuffer *head, *tail;
    float position;
} Channel;

static Channel g_channels[PLAT_AUDIO_CHANNELS];
static PlatLock g_lock = PLAT_LOCK_INIT;
static PlatEvent g_event;
static bool g_event_ready;

static SLObjectItf g_engine_obj, g_mix_obj, g_player_obj;
static SLPlayItf g_play;
static SLAndroidSimpleBufferQueueItf g_bufq;
static s16 g_blocks[SL_BUFFERS][GRAIN * 2];
static volatile int g_in_queue;
static unsigned g_next_block;
static volatile bool g_running;
static PlatThread g_thread;

static PlatAudioBuffer *next_of(PlatAudioBuffer *buffer) { return (PlatAudioBuffer *)buffer->voice.next; }

static void drop_queue(Channel *c)
{
    for (PlatAudioBuffer *b = c->head; b;) {
        PlatAudioBuffer *next = next_of(b);
        b->voice.next = NULL;
        b->voice.status = BUF_DONE;
        b = next;
    }
    c->head = c->tail = NULL;
    c->position = 0.0f;
}

/* One sample of the buffer at frame index, both sides. */
static void sample_at(const Channel *c, const PlatAudioBuffer *b, u32 index, float *l, float *r)
{
    if (c->channels == 1) {
        *l = *r = b->data[index];
    } else {
        *l = b->data[index * 2];
        *r = b->data[index * 2 + 1];
    }
}

static void mix_channel(Channel *c, float *out)
{
    for (unsigned i = 0; i < GRAIN && c->head;) {
        PlatAudioBuffer *b = c->head;
        u32 index = (u32)c->position;
        if (index >= b->frames) {
            c->position -= (float)b->frames;
            c->head = next_of(b);
            if (!c->head) c->tail = NULL;
            b->voice.next = NULL;
            b->voice.status = BUF_DONE;
            continue;
        }
        b->voice.status = BUF_PLAYING;
        float l, r;
        sample_at(c, b, index, &l, &r);
        if (c->smooth || c->step != 1.0f) {
            /* Linear between this sample and the next one in the buffer. */
            const float t = c->position - (float)index;
            if (t > 0.0f && index + 1 < b->frames) {
                float l2, r2;
                sample_at(c, b, index + 1, &l2, &r2);
                l += (l2 - l) * t;
                r += (r2 - r) * t;
            }
        }
        out[i * 2] += l * c->left;
        out[i * 2 + 1] += r * c->right;
        c->position += c->step;
        ++i;
    }
}

/* OpenSL ES returns each buffer here once it has played. */
static void buffer_queue_cb(SLAndroidSimpleBufferQueueItf queue, void *context)
{
    (void)queue;
    (void)context;
    --g_in_queue;
    if (g_event_ready) plat_event_signal(&g_event);
}

static void mixer_main(void *arg)
{
    (void)arg;
    static float mix[GRAIN * 2];
    while (g_running) {
        while (g_running && g_in_queue >= SL_BUFFERS)
            plat_event_wait_timeout(&g_event, 100000000LL);
        if (!g_running) break;
        memset(mix, 0, sizeof(mix));
        plat_lock(&g_lock);
        for (unsigned ch = 0; ch < PLAT_AUDIO_CHANNELS; ++ch) {
            Channel *c = &g_channels[ch];
            if (c->open && !c->paused && c->head) mix_channel(c, mix);
        }
        plat_unlock(&g_lock);
        s16 *block = g_blocks[g_next_block++ % SL_BUFFERS];
        for (unsigned i = 0; i < GRAIN * 2; ++i) {
            const float v = mix[i];
            block[i] = (s16)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : (int)v);
        }
        if (g_bufq) {
            ++g_in_queue;
            if ((*g_bufq)->Enqueue(g_bufq, block, sizeof(g_blocks[0])) != SL_RESULT_SUCCESS) {
                --g_in_queue;
                plat_sleep_ns(10000000LL);
            }
        } else {
            plat_sleep_ns(5000000LL);
        }
    }
}

bool plat_audio_init(void)
{
    SLEngineOption option = { SL_ENGINEOPTION_THREADSAFE, SL_BOOLEAN_TRUE };
    if (slCreateEngine(&g_engine_obj, 1, &option, 0, NULL, NULL) != SL_RESULT_SUCCESS) return false;
    SLObjectItf engine = g_engine_obj;
    if ((*engine)->Realize(engine, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) goto fail;
    SLEngineItf engine_if;
    if ((*engine)->GetInterface(engine, SL_IID_ENGINE, &engine_if) != SL_RESULT_SUCCESS) goto fail;
    if ((*engine_if)->CreateOutputMix(engine_if, &g_mix_obj, 0, NULL, NULL) != SL_RESULT_SUCCESS) goto fail;
    if ((*g_mix_obj)->Realize(g_mix_obj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) goto fail;

    SLDataLocator_AndroidSimpleBufferQueue loc_bufq = { SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, SL_BUFFERS };
    SLDataFormat_PCM format_pcm = {
        SL_DATAFORMAT_PCM, 2, SL_SAMPLINGRATE_48, SL_PCMSAMPLEFORMAT_FIXED_16, SL_PCMSAMPLEFORMAT_FIXED_16,
        SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT, SL_BYTEORDER_LITTLEENDIAN,
    };
    SLDataSource source = { &loc_bufq, &format_pcm };
    SLDataLocator_OutputMix loc_outmix = { SL_DATALOCATOR_OUTPUTMIX, g_mix_obj };
    SLDataSink sink = { &loc_outmix, NULL };
    const SLInterfaceID ids[1] = { SL_IID_ANDROIDSIMPLEBUFFERQUEUE };
    const SLboolean req[1] = { SL_BOOLEAN_TRUE };
    if ((*engine_if)->CreateAudioPlayer(engine_if, &g_player_obj, &source, &sink, 1, ids, req) !=
        SL_RESULT_SUCCESS) {
        g_player_obj = NULL;
        goto fail;
    }
    if ((*g_player_obj)->Realize(g_player_obj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) goto fail;
    if ((*g_player_obj)->GetInterface(g_player_obj, SL_IID_PLAY, &g_play) != SL_RESULT_SUCCESS) goto fail;
    if ((*g_player_obj)->GetInterface(g_player_obj, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &g_bufq) !=
        SL_RESULT_SUCCESS)
        goto fail;
    if ((*g_bufq)->RegisterCallback(g_bufq, buffer_queue_cb, NULL) != SL_RESULT_SUCCESS) goto fail;
    if ((*g_play)->SetPlayState(g_play, SL_PLAYSTATE_PLAYING) != SL_RESULT_SUCCESS) goto fail;

    plat_event_init(&g_event, false);
    g_event_ready = true;
    g_in_queue = 0;
    g_running = true;
    /* Above the UI: a late block is a click everyone hears. */
    g_thread = plat_thread_create(mixer_main, NULL, 64 * 1024, plat_thread_priority() - 2, PLAT_CORE_DEFAULT, false);
    if (!g_thread) {
        g_running = false;
        goto fail;
    }
    diagnostic_log("AUDIO", "OpenSL ES mixer ready 48k stereo, %u-frame blocks", GRAIN);
    return true;

fail:
    diagnostic_log("AUDIO", "OpenSL ES refused: playing without sound");
    if (g_player_obj) (*g_player_obj)->Destroy(g_player_obj);
    g_player_obj = NULL;
    if (g_mix_obj) (*g_mix_obj)->Destroy(g_mix_obj);
    g_mix_obj = NULL;
    if (g_engine_obj) (*g_engine_obj)->Destroy(g_engine_obj);
    g_engine_obj = NULL;
    g_play = NULL;
    g_bufq = NULL;
    return false;
}

bool plat_audio_firmware_missing(void) { return false; }

void plat_audio_exit(void)
{
    if (g_thread) {
        g_running = false;
        plat_thread_join(g_thread);
        g_thread = NULL;
    }
    if (g_player_obj) (*g_player_obj)->Destroy(g_player_obj);
    g_player_obj = NULL;
    if (g_mix_obj) (*g_mix_obj)->Destroy(g_mix_obj);
    g_mix_obj = NULL;
    if (g_engine_obj) (*g_engine_obj)->Destroy(g_engine_obj);
    g_engine_obj = NULL;
    g_play = NULL;
    g_bufq = NULL;
    plat_lock(&g_lock);
    for (unsigned ch = 0; ch < PLAT_AUDIO_CHANNELS; ++ch) drop_queue(&g_channels[ch]);
    plat_unlock(&g_lock);
}

void *plat_audio_alloc(size_t bytes) { return malloc(bytes); }
void plat_audio_free(void *memory) { free(memory); }

static Channel *channel(int index)
{
    return index >= 0 && index < PLAT_AUDIO_CHANNELS ? &g_channels[index] : NULL;
}

void plat_audio_channel_open(int index, float rate, unsigned channels, bool smooth)
{
    Channel *c = channel(index);
    if (!c) return;
    plat_lock(&g_lock);
    drop_queue(c);
    c->open = true;
    c->paused = false;
    c->smooth = smooth;
    c->channels = channels == 1 ? 1 : 2;
    c->step = rate > 0.0f ? rate / (float)OUT_RATE : 1.0f;
    c->left = c->right = 1.0f;
    plat_unlock(&g_lock);
}

void plat_audio_channel_close(int index)
{
    Channel *c = channel(index);
    if (!c) return;
    plat_lock(&g_lock);
    drop_queue(c);
    c->open = false;
    plat_unlock(&g_lock);
}

void plat_audio_channel_clear(int index)
{
    Channel *c = channel(index);
    if (!c) return;
    plat_lock(&g_lock);
    drop_queue(c);
    plat_unlock(&g_lock);
}

void plat_audio_channel_volume(int index, float left, float right)
{
    Channel *c = channel(index);
    if (!c) return;
    plat_lock(&g_lock);
    c->left = left;
    c->right = right;
    plat_unlock(&g_lock);
}

void plat_audio_channel_pause(int index, bool paused)
{
    Channel *c = channel(index);
    if (!c) return;
    plat_lock(&g_lock);
    c->paused = paused;
    plat_unlock(&g_lock);
}

void plat_audio_queue(int index, PlatAudioBuffer *buffer)
{
    Channel *c = channel(index);
    if (!c || !buffer->frames) return;
    plat_lock(&g_lock);
    buffer->voice.next = NULL;
    buffer->voice.status = BUF_QUEUED;
    if (c->tail) c->tail->voice.next = buffer;
    else c->head = buffer;
    c->tail = buffer;
    plat_unlock(&g_lock);
}

bool plat_audio_buffer_idle(const PlatAudioBuffer *buffer)
{
    const u32 status = buffer->voice.status;
    return status == BUF_FREE || status == BUF_DONE;
}

/* ---- Microphone -------------------------------------------------------- */

/* The phone's microphone needs Java's AudioRecord (with the record
 * permission); voice chat stays off until that exists. */

bool plat_mic_open(void) { return false; }
void plat_mic_close(void) {}

size_t plat_mic_read(s16 *out, size_t max)
{
    (void)out;
    (void)max;
    return 0;
}
