#pragma once

/* Force-included on Windows before every desktop source: MinGW declares
 * mkdir() with one argument, while the shared Worry code calls the POSIX
 * two-argument form. Include the header first, then map the call. */

#ifdef _WIN32
#include <sys/stat.h>
#include <direct.h>
#ifndef mkdir
#define mkdir(path, mode) _mkdir(path)
#endif
#ifndef unlink
#define unlink _unlink
#endif
#ifndef strdup
#define strdup _strdup
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#endif
