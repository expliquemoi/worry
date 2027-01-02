#pragma once

/* Minimal poll.h for Windows sources that only include it (source/main.c).
 * The desktop wait loop uses plat_sleep_ns, not poll(). */

struct pollfd {
    int fd;
    short events;
    short revents;
};

#define POLLIN 0x0001
