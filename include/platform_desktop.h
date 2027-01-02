#pragma once

/* macOS and Windows types behind platform.h, built on pthreads and one
 * 960x544 screen bitmap (the same single-screen layout as the Vita/Android
 * menus). */

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#include <direct.h>
#include <strings.h>
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#ifndef mkdir
#define mkdir(path, mode) _mkdir(path)
#endif
#endif

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef struct {
    pthread_mutex_t mutex;
    volatile int ready;
    int recursive;
} PlatLock;
#define PLAT_LOCK_INIT { PTHREAD_MUTEX_INITIALIZER, 1, 0 }
typedef PlatLock PlatRecursiveLock;

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    bool sticky;
    bool signaled;
} PlatEvent;

typedef struct PlatThreadImpl *PlatThread;

#define PLAT_TICKS_PER_SEC 1000000
#define PLAT_PRIO_LOWEST 0x3F
#define PLAT_MODEL_FAMILY "desktop"

#define PLAT_LSTICK_REACH 127
#define PLAT_RSTICK_REACH 127
#define PLAT_TOUCH_WIDTH 960
#define PLAT_TOUCH_HEIGHT 544
#define PLAT_TOUCH_SCALE 1.7f

typedef struct {
    volatile u32 status;
    void *next;
    u32 position;
} PlatAudioVoice;
#define PLAT_MIC_RATE 16000.0f

#define PLAT_HAS_3D_SLIDER 0
#define PLAT_HAS_LID 0
#define PLAT_HAS_HOME_THEME 0
#define PLAT_HAS_WIDE_MODE 0
#define PLAT_HAS_VIDEO_FILTER 0
#define PLAT_PS_BUTTONS 0
#define PLAT_HAS_EXTRA_BUTTONS 0
