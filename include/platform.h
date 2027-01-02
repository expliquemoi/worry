#pragma once

/* What Worry needs from the console it runs on: clocks, sleeping, locks,
 * threads and a few system queries. Shared code includes only this; each
 * console supplies the types (platform_3ds.h, platform_vita.h, ...) and the
 * functions. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__3DS__)
#include "platform_3ds.h"
#elif defined(__vita__)
#include "platform_vita.h"
#elif defined(__ANDROID__)
#include "platform_android.h"
#elif defined(WORRY_DESKTOP)
#include "platform_desktop.h"
#else
#error "Worry builds for the 3DS (__3DS__), the PS Vita (__vita__), Android (__ANDROID__) or desktop (WORRY_DESKTOP)."
#endif

/* Each platform header provides:
 *   u8 u16 u32 u64 s8 s16 s32 s64   fixed-width integers
 *   PlatLock, PLAT_LOCK_INIT         a plain lock; PLAT_LOCK_INIT is an
 *                                    unlocked lock for static storage
 *   PlatRecursiveLock                a lock the holder may take again
 *   PlatEvent                        a flag threads can wait on
 *   PlatThread                       a thread handle (NULL when none)
 *   PLAT_TICKS_PER_SEC               the rate of plat_ticks()
 *   PLAT_PRIO_LOWEST                 the least urgent thread priority
 *   PLAT_MODEL_FAMILY                the console, for the startup log
 *   PLAT_LSTICK_REACH, PLAT_RSTICK_REACH
 *                                    stick readings at the rim
 *   PLAT_TOUCH_WIDTH, PLAT_TOUCH_HEIGHT
 *                                    the touch screen's size in pixels
 *   PLAT_TOUCH_SCALE                 its pixels per 3DS lower-screen pixel,
 *                                    for distances on a finger's scale
 *   PlatAudioVoice                   per-buffer storage for the sound driver
 *   PLAT_MIC_RATE                    the microphone's sample rate (float)
 *   PLAT_HAS_3D_SLIDER, PLAT_HAS_LID, PLAT_HAS_HOME_THEME,
 *   PLAT_HAS_WIDE_MODE, PLAT_HAS_VIDEO_FILTER
 *                                    features the menus offer (0 or 1)
 *   PLAT_PS_BUTTONS                  1 where face buttons are PlayStation
 *                                    shapes, drawn in hints */

u64 plat_time_ms(void);
u64 plat_ticks(void);
void plat_sleep_ns(s64 ns);

void plat_lock_init(PlatLock *lock);
void plat_lock(PlatLock *lock);
void plat_unlock(PlatLock *lock);

void plat_rlock_init(PlatRecursiveLock *lock);
void plat_rlock(PlatRecursiveLock *lock);
void plat_runlock(PlatRecursiveLock *lock);

void plat_event_init(PlatEvent *event, bool sticky);
void plat_event_signal(PlatEvent *event);
void plat_event_clear(PlatEvent *event);
void plat_event_wait(PlatEvent *event);
int plat_event_wait_timeout(PlatEvent *event, s64 timeout_ns);

#define PLAT_CORE_DEFAULT (-2)
#define PLAT_CORE_ANY (-1)
#define PLAT_CORE_MEDIA 2
int plat_thread_priority(void);
PlatThread plat_thread_create(void (*entry)(void *), void *arg, size_t stack_size,
                              int priority, int core, bool detached);
void plat_thread_join(PlatThread thread);

int plat_wifi_strength(void);
bool plat_wifi_ssid(char *out, size_t size);
bool plat_ip_info(u32 *ip, u32 *mask, u32 *broadcast);
bool plat_services_init(char *error, size_t error_size);
void plat_services_exit(void);
bool plat_model_supported(void);
void plat_full_speed(void);
bool plat_main_loop(void);
void plat_allow_sleep(bool allowed);
typedef enum {
    PLAT_SYS_SLEEP,
    PLAT_SYS_SUSPEND,
    PLAT_SYS_WAKE,
    PLAT_SYS_RESTORE,
    PLAT_SYS_OTHER
} PlatSystemEvent;
void plat_on_system_event(void (*handler)(PlatSystemEvent event));
void plat_battery(u8 *level, bool *charging);
bool plat_wifi_connected(void);
void plat_wifi_exclusive(bool on);
u32 plat_device_memory_free(void);

typedef struct {
    const char *hint;
    const char *cancel;
    const char *ok;
    unsigned max_length;
    bool numbers;
    bool predictive;
} PlatKeyboard;
bool plat_keyboard(const PlatKeyboard *keyboard, char *text, size_t size);

void plat_notify_light(u32 color);
bool plat_lid_closed(void);
void plat_screens_on(bool on);
bool plat_lower_screen_light(unsigned percent);

#define PLAT_AUDIO_CHANNELS 24

typedef struct {
    s16 *data;
    u32 frames;
    PlatAudioVoice voice;
} PlatAudioBuffer;

bool plat_audio_init(void);
bool plat_audio_firmware_missing(void);
void plat_audio_exit(void);
void *plat_audio_alloc(size_t bytes);
void plat_audio_free(void *memory);
void plat_audio_channel_open(int channel, float rate, unsigned channels, bool smooth);
void plat_audio_channel_close(int channel);
void plat_audio_channel_clear(int channel);
void plat_audio_channel_volume(int channel, float left, float right);
void plat_audio_channel_pause(int channel, bool paused);
void plat_audio_queue(int channel, PlatAudioBuffer *buffer);
bool plat_audio_buffer_idle(const PlatAudioBuffer *buffer);

bool plat_mic_open(void);
void plat_mic_close(void);
size_t plat_mic_read(s16 *out, size_t max);

bool plat_random_bytes(void *out, size_t size);
bool plat_headset_connected(void);

#define PLAT_KEY_A            (1u << 0)
#define PLAT_KEY_B            (1u << 1)
#define PLAT_KEY_SELECT       (1u << 2)
#define PLAT_KEY_START        (1u << 3)
#define PLAT_KEY_DRIGHT       (1u << 4)
#define PLAT_KEY_DLEFT        (1u << 5)
#define PLAT_KEY_DUP          (1u << 6)
#define PLAT_KEY_DDOWN        (1u << 7)
#define PLAT_KEY_R            (1u << 8)
#define PLAT_KEY_L            (1u << 9)
#define PLAT_KEY_X            (1u << 10)
#define PLAT_KEY_Y            (1u << 11)
#define PLAT_KEY_L3           (1u << 12)
#define PLAT_KEY_R3           (1u << 13)
#define PLAT_KEY_ZL           (1u << 14)
#define PLAT_KEY_ZR           (1u << 15)
#define PLAT_KEY_TOUCH        (1u << 20)
#define PLAT_KEY_CSTICK_RIGHT (1u << 24)
#define PLAT_KEY_CSTICK_LEFT  (1u << 25)
#define PLAT_KEY_CSTICK_UP    (1u << 26)
#define PLAT_KEY_CSTICK_DOWN  (1u << 27)
#define PLAT_KEY_CPAD_RIGHT   (1u << 28)
#define PLAT_KEY_CPAD_LEFT    (1u << 29)
#define PLAT_KEY_CPAD_UP      (1u << 30)
#define PLAT_KEY_CPAD_DOWN    (1u << 31)
#define PLAT_KEY_UP    (PLAT_KEY_DUP | PLAT_KEY_CPAD_UP)
#define PLAT_KEY_DOWN  (PLAT_KEY_DDOWN | PLAT_KEY_CPAD_DOWN)
#define PLAT_KEY_LEFT  (PLAT_KEY_DLEFT | PLAT_KEY_CPAD_LEFT)
#define PLAT_KEY_RIGHT (PLAT_KEY_DRIGHT | PLAT_KEY_CPAD_RIGHT)

typedef struct {
    s16 x, y;
    u8 id;
} PlatTouch;

#define PLAT_TOUCH_MAX 6

typedef struct {
    u32 down, held, up;
    u32 repeat;
    s16 lstick_x, lstick_y, rstick_x, rstick_y;
    u8 touch_count;
    PlatTouch touch[PLAT_TOUCH_MAX];
    u8 rear_count;
    PlatTouch rear[PLAT_TOUCH_MAX];
    float slider_3d;
} PlatInput;

void plat_input_scan(void);
const PlatInput *plat_input(void);
void plat_input_set_repeat(u32 delay, u32 interval);
typedef enum { PLAT_EXTRA_OFF, PLAT_EXTRA_REAR, PLAT_EXTRA_FRONT } PlatExtraButtons;
void plat_input_set_extra_buttons(PlatExtraButtons where);
typedef struct {
    s16 x, y, w, h;
    u32 key;
    bool held;
} PlatExtraButton;
bool plat_input_extra_button(unsigned index, PlatExtraButton *out);
bool plat_gyro_enable(bool on);
void plat_gyro_read(float *yaw_dps, float *pitch_dps);
