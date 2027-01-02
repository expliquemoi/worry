#pragma once

/* Android types behind platform.h. The shared code includes only platform.h;
 * this header gives the Android port the types and constants it needs, built
 * on POSIX pthreads. Lock, event and audio-voice types match what the other
 * consoles provide (see include/platform_vita.h). */

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

/* A pthread mutex, made on first use unless it is a PLAT_LOCK_INIT lock. */
typedef struct {
    pthread_mutex_t mutex;
    volatile int ready;
    int recursive;
} PlatLock;
#define PLAT_LOCK_INIT { PTHREAD_MUTEX_INITIALIZER, 1, 0 }
typedef PlatLock PlatRecursiveLock;

/* A pthread condition variable with a sticky or one-shot flag. */
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    bool sticky;
    bool signaled;
} PlatEvent;

typedef struct PlatThreadImpl *PlatThread;

/* plat_ticks() counts microseconds. */
#define PLAT_TICKS_PER_SEC 1000000
#define PLAT_PRIO_LOWEST 0x3F
#define PLAT_MODEL_FAMILY "android"

#define PLAT_LSTICK_REACH 127
#define PLAT_RSTICK_REACH 127
/* The touch screen covers the same 960x544 surface as the UI; every touch is
 * in those pixels. */
#define PLAT_TOUCH_WIDTH 960
#define PLAT_TOUCH_HEIGHT 544
#define PLAT_TOUCH_SCALE 1.7f

/* The mixer's bookkeeping for a queued buffer. */
typedef struct {
    volatile u32 status;
    void *next;
    u32 position;
} PlatAudioVoice;
#define PLAT_MIC_RATE 16000.0f

/* A phone has no 3D slider, lid or HOME Menu theme; one video mode with no
 * GPU filter; no PlayStation button shapes; L2/R2/L3/R3 can come from the
 * touch screen (see input.c). */
#define PLAT_HAS_3D_SLIDER 0
#define PLAT_HAS_LID 0
#define PLAT_HAS_HOME_THEME 0
#define PLAT_HAS_WIDE_MODE 0
#define PLAT_HAS_VIDEO_FILTER 0
#define PLAT_PS_BUTTONS 0
#define PLAT_HAS_EXTRA_BUTTONS 1
