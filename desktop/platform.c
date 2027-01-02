#include "platform.h"

/* Desktop platform basics: clocks, locks, events, threads, network address
 * queries and random bytes, on POSIX threads (macOS and MinGW). */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

#define UNIX_TO_1900_MS 2208988800000ull

#ifdef _WIN32
/* MinGW's UCRT headers may not expose timespec_get: read the Windows clock
 * directly and convert it to a realtime timespec (Unix epoch). */
static void win_realtime(struct timespec *ts)
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER value;
    value.LowPart = ft.dwLowDateTime;
    value.HighPart = ft.dwHighDateTime;
    const u64 since_unix = value.QuadPart - 116444736000000000ull;
    ts->tv_sec = (time_t)(since_unix / 10000000ull);
    ts->tv_nsec = (long)((since_unix % 10000000ull) * 100ull);
}
#endif

u64 plat_time_ms(void)
{
    struct timespec ts;
#ifdef _WIN32
    win_realtime(&ts);
#else
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0) return 0;
#endif
    return (u64)ts.tv_sec * 1000ull + (u64)ts.tv_nsec / 1000000ull + UNIX_TO_1900_MS;
}

u64 plat_ticks(void)
{
#ifdef _WIN32
    return (u64)GetTickCount64() * 1000ull;
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (u64)ts.tv_sec * 1000000ull + (u64)ts.tv_nsec / 1000ull;
#endif
}

void plat_sleep_ns(s64 ns)
{
    if (ns <= 0) return;
#ifdef _WIN32
    Sleep((DWORD)(ns / 1000000LL));
#else
    struct timespec ts;
    ts.tv_sec = (time_t)(ns / 1000000000);
    ts.tv_nsec = (long)(ns % 1000000000);
    nanosleep(&ts, NULL);
#endif
}

static void lock_ensure(PlatLock *lock, bool recursive)
{
    if (__atomic_load_n(&lock->ready, __ATOMIC_ACQUIRE)) return;
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    if (recursive) pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&lock->mutex, &attr);
    pthread_mutexattr_destroy(&attr);
    lock->recursive = recursive ? 1 : 0;
    __atomic_store_n(&lock->ready, 1, __ATOMIC_RELEASE);
}

void plat_lock_init(PlatLock *lock)
{
    if (__atomic_load_n(&lock->ready, __ATOMIC_ACQUIRE)) return;
    memset(lock, 0, sizeof(*lock));
    lock_ensure(lock, false);
}

void plat_lock(PlatLock *lock)
{
    lock_ensure(lock, false);
    pthread_mutex_lock(&lock->mutex);
}

void plat_unlock(PlatLock *lock) { pthread_mutex_unlock(&lock->mutex); }

void plat_rlock_init(PlatRecursiveLock *lock)
{
    if (__atomic_load_n(&lock->ready, __ATOMIC_ACQUIRE)) return;
    memset(lock, 0, sizeof(*lock));
    lock_ensure(lock, true);
}

void plat_rlock(PlatRecursiveLock *lock)
{
    lock_ensure(lock, true);
    pthread_mutex_lock(&lock->mutex);
}

void plat_runlock(PlatRecursiveLock *lock) { pthread_mutex_unlock(&lock->mutex); }

void plat_event_init(PlatEvent *event, bool sticky)
{
    pthread_mutex_init(&event->mutex, NULL);
    pthread_cond_init(&event->cond, NULL);
    event->sticky = sticky;
    event->signaled = false;
}

void plat_event_signal(PlatEvent *event)
{
    pthread_mutex_lock(&event->mutex);
    event->signaled = true;
    pthread_cond_signal(&event->cond);
    pthread_mutex_unlock(&event->mutex);
}

void plat_event_clear(PlatEvent *event)
{
    pthread_mutex_lock(&event->mutex);
    event->signaled = false;
    pthread_mutex_unlock(&event->mutex);
}

void plat_event_wait(PlatEvent *event)
{
    pthread_mutex_lock(&event->mutex);
    while (!event->signaled) pthread_cond_wait(&event->cond, &event->mutex);
    if (!event->sticky) event->signaled = false;
    pthread_mutex_unlock(&event->mutex);
}

int plat_event_wait_timeout(PlatEvent *event, s64 timeout_ns)
{
    if (timeout_ns <= 0) {
        plat_event_wait(event);
        return 0;
    }
    struct timespec deadline;
#ifdef _WIN32
    win_realtime(&deadline);
#else
    timespec_get(&deadline, TIME_UTC);
#endif
    deadline.tv_sec += (time_t)(timeout_ns / 1000000000);
    deadline.tv_nsec += (long)(timeout_ns % 1000000000);
    if (deadline.tv_nsec >= 1000000000) {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000;
    }
    pthread_mutex_lock(&event->mutex);
    int result = 0;
    while (!event->signaled) {
        if (pthread_cond_timedwait(&event->cond, &event->mutex, &deadline) != 0) {
            result = 1;
            break;
        }
    }
    if (result == 0 && !event->sticky) event->signaled = false;
    pthread_mutex_unlock(&event->mutex);
    return result;
}

struct PlatThreadImpl {
    pthread_t thread;
    void (*entry)(void *);
    void *arg;
    bool detached;
};

static void *thread_trampoline(void *p)
{
    struct PlatThreadImpl *thread = p;
    thread->entry(thread->arg);
    if (thread->detached) free(thread);
    return NULL;
}

int plat_thread_priority(void) { return 0x30; }

PlatThread plat_thread_create(void (*entry)(void *), void *arg, size_t stack_size,
                              int priority, int core, bool detached)
{
    (void)priority;
    (void)core;
    struct PlatThreadImpl *thread = calloc(1, sizeof(*thread));
    if (!thread) return NULL;
    thread->entry = entry;
    thread->arg = arg;
    thread->detached = detached;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    if (detached) pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (stack_size > 0) {
        const size_t min_stack = 256 * 1024;
        pthread_attr_setstacksize(&attr, stack_size < min_stack ? min_stack : stack_size);
    }
    const int rc = pthread_create(&thread->thread, &attr, thread_trampoline, thread);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        free(thread);
        return NULL;
    }
    return detached ? (PlatThread)1 : thread;
}

void plat_thread_join(PlatThread thread)
{
    if (!thread || thread == (PlatThread)1) return;
    pthread_join(thread->thread, NULL);
    free(thread);
}

int plat_wifi_strength(void)
{
#ifndef _WIN32
    struct ifaddrs *list = NULL;
    int bars = 0;
    if (getifaddrs(&list) == 0) {
        for (const struct ifaddrs *ifa = list; ifa; ifa = ifa->ifa_next) {
            if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
            const u32 address = ntohl(((const struct sockaddr_in *)(const void *)ifa->ifa_addr)->sin_addr.s_addr);
            if ((address >> 24) != 127 && address) bars = 3;
        }
        freeifaddrs(list);
    }
    return bars;
#else
    return 3;
#endif
}

bool plat_wifi_ssid(char *out, size_t size)
{
    if (size) out[0] = '\0';
    return false;
}

bool plat_ip_info(u32 *ip, u32 *mask, u32 *broadcast)
{
#ifndef _WIN32
    struct ifaddrs *list = NULL;
    bool found = false;
    if (getifaddrs(&list) != 0) return false;
    for (const struct ifaddrs *ifa = list; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
        const u32 address = ntohl(((const struct sockaddr_in *)(const void *)ifa->ifa_addr)->sin_addr.s_addr);
        if ((address >> 24) == 127 || !address) continue;
        u32 netmask = 0xFFFFFF00u;
        if (ifa->ifa_netmask && ifa->ifa_netmask->sa_family == AF_INET)
            netmask = ntohl(((const struct sockaddr_in *)(const void *)ifa->ifa_netmask)->sin_addr.s_addr);
        if (ip) *ip = address;
        if (mask) *mask = netmask;
        if (broadcast) *broadcast = address | ~netmask;
        found = true;
        break;
    }
    freeifaddrs(list);
    return found;
#else
    (void)ip;
    (void)mask;
    (void)broadcast;
    return false;
#endif
}

bool plat_random_bytes(void *out, size_t size)
{
#ifdef _WIN32
    HCRYPTPROV provider;
    if (!CryptAcquireContextA(&provider, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) return false;
    const BOOL ok = CryptGenRandom(provider, (DWORD)size, (BYTE *)out);
    CryptReleaseContext(provider, 0);
    return ok != 0;
#else
    FILE *file = fopen("/dev/urandom", "rb");
    if (!file) return false;
    const size_t got = fread(out, 1, size, file);
    fclose(file);
    return got == size;
#endif
}

bool plat_headset_connected(void) { return false; }
