#pragma once

/* Retro service UI helpers shared between main.c (input, jobs) and the 3DS
 * screens: console metadata, the last touched tile/row, and the Game Boy
 * picture shown on the top screen. */

#include <stdbool.h>

#define RETRO_PLAY_CONSOLE_COUNT 2

/* "Game Boy" / "Game Boy Color", and the Homebrew Hub platform ("GB" / "GBC"). */
const char *retro_play_console_name(int console);
const char *retro_play_console_platform(int console);
const char *retro_play_console_tagline(int console);

/* The last tile or row tapped on the lower screen (screens_touched_retro). */
int screens_touched_retro(void);

/* Copy the Game Boy framebuffer into the screen's picture (outside a frame). */
void screens_retro_picture_update(void);
void screens_retro_picture_free(void);
