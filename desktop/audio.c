#include "platform.h"
#include "diagnostic.h"

#include <stdlib.h>
#include <string.h>

/* Desktop sound: one output for menus and stream. Channels are mixed here in
 * 256-frame blocks at 48 kHz; macOS plays them through AudioToolbox's
 * AudioQueue, Windows through waveOut. */

#define OUT_RATE 48000
#define GRAIN 256
#define OUT_BUFFERS 4

enum { BUF_FREE, BUF_QUEUED, BUF_PLAYING, BUF_DONE };

typedef struct {
    bool open, paused, smooth;
    unsigned channels;
    float step;
    float left, right;
    PlatAudioBuffer *head, *tail;
    float position;
} Channel;

static Channel g_channels[PLAT_AUDIO_CHANNELS];
static PlatLock g_lock = PLAT_LOCK_INIT;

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

static void mix_grain(s16 *block)
{
    static float mix[GRAIN * 2];
    memset(mix, 0, sizeof(mix));
    plat_lock(&g_lock);
    for (unsigned ch = 0; ch < PLAT_AUDIO_CHANNELS; ++ch) {
        Channel *c = &g_channels[ch];
        if (c->open && !c->paused && c->head) mix_channel(c, mix);
    }
    plat_unlock(&g_lock);
    for (unsigned i = 0; i < GRAIN * 2; ++i) {
        const float v = mix[i];
        block[i] = (s16)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : (int)v);
    }
}

#if defined(__APPLE__)
#include <AudioToolbox/AudioToolbox.h>

static AudioQueueRef g_aq;
static AudioQueueBufferRef g_aq_buffers[OUT_BUFFERS];

static void aq_callback(void *user, AudioQueueRef queue, AudioQueueBufferRef buffer)
{
    (void)user;
    s16 block[GRAIN * 2];
    mix_grain(block);
    memcpy(buffer->mAudioData, block, sizeof(block));
    buffer->mAudioDataByteSize = sizeof(block);
    AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
}

static bool audio_start(void)
{
    AudioStreamBasicDescription fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.mSampleRate = OUT_RATE;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    fmt.mBytesPerPacket = 4;
    fmt.mFramesPerPacket = 1;
    fmt.mBytesPerFrame = 4;
    fmt.mChannelsPerFrame = 2;
    fmt.mBitsPerChannel = 16;
    if (AudioQueueNewOutput(&fmt, aq_callback, NULL, NULL, NULL, 0, &g_aq) != noErr) return false;
    for (unsigned i = 0; i < OUT_BUFFERS; ++i) {
        if (AudioQueueAllocateBuffer(g_aq, GRAIN * 4, &g_aq_buffers[i]) != noErr) return false;
        aq_callback(NULL, g_aq, g_aq_buffers[i]);
    }
    if (AudioQueueStart(g_aq, NULL) != noErr) return false;
    return true;
}

static void audio_stop(void)
{
    if (g_aq) {
        AudioQueueStop(g_aq, true);
        AudioQueueDispose(g_aq, true);
        g_aq = NULL;
    }
}
#elif defined(_WIN32)
#include <windows.h>
#include <mmsystem.h>

static HWAVEOUT g_wo;
static WAVEHDR g_wh[OUT_BUFFERS];
static s16 g_wbuf[OUT_BUFFERS][GRAIN * 2];
static volatile LONG g_running;
static PlatThread g_thread;

static void win_audio_main(void *arg)
{
    (void)arg;
    while (g_running) {
        for (unsigned i = 0; i < OUT_BUFFERS; ++i) {
            if (g_wh[i].dwFlags & WHDR_DONE) {
                mix_grain(g_wbuf[i]);
                g_wh[i].dwFlags &= ~WHDR_DONE;
                waveOutWrite(g_wo, &g_wh[i], sizeof(WAVEHDR));
            }
        }
        plat_sleep_ns(2000000LL);
    }
}

static bool audio_start(void)
{
    WAVEFORMATEX fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = OUT_RATE;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 4;
    fmt.nAvgBytesPerSec = OUT_RATE * 4;
    if (waveOutOpen(&g_wo, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return false;
    for (unsigned i = 0; i < OUT_BUFFERS; ++i) {
        memset(&g_wh[i], 0, sizeof(g_wh[i]));
        g_wh[i].lpData = (LPSTR)g_wbuf[i];
        g_wh[i].dwBufferLength = sizeof(g_wbuf[i]);
        waveOutPrepareHeader(g_wo, &g_wh[i], sizeof(WAVEHDR));
        mix_grain(g_wbuf[i]);
        waveOutWrite(g_wo, &g_wh[i], sizeof(WAVEHDR));
    }
    g_running = 1;
    g_thread = plat_thread_create(win_audio_main, NULL, 64 * 1024, plat_thread_priority() - 2, PLAT_CORE_DEFAULT, false);
    return g_thread != NULL;
}

static void audio_stop(void)
{
    g_running = 0;
    if (g_thread) {
        plat_thread_join(g_thread);
        g_thread = NULL;
    }
    if (g_wo) {
        waveOutReset(g_wo);
        for (unsigned i = 0; i < OUT_BUFFERS; ++i) waveOutUnprepareHeader(g_wo, &g_wh[i], sizeof(WAVEHDR));
        waveOutClose(g_wo);
        g_wo = NULL;
    }
}
#else
static bool audio_start(void) { return false; }
static void audio_stop(void) {}
#endif

bool plat_audio_init(void)
{
    plat_lock_init(&g_lock);
    if (!audio_start()) {
        diagnostic_log("AUDIO", "no sound output: playing without sound");
        return false;
    }
    diagnostic_log("AUDIO", "desktop mixer ready 48k stereo, %u-frame blocks", GRAIN);
    return true;
}

bool plat_audio_firmware_missing(void) { return false; }

void plat_audio_exit(void)
{
    audio_stop();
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

bool plat_mic_open(void) { return false; }
void plat_mic_close(void) {}
size_t plat_mic_read(s16 *out, size_t max)
{
    (void)out;
    (void)max;
    return 0;
}
