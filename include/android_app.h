#pragma once

/* Glue between the Android app (MainActivity, entry.c) and the console side
 * (render.c, input.c, keyboard.c): the SurfaceView's window receives the UI
 * framebuffer, Java feeds touches and keys, and the system keyboard is Java's
 * dialog. */

#include <stdbool.h>
#include <stddef.h>

#include "platform.h"

/* Takes the ANativeWindow to draw into (NULL when the Surface is gone). The
 * caller keeps its own reference; render.c takes a new one. */
void android_present_attach(void *window);
/* Copies one 960x544 frame (UI_RGBA words) into the Surface. */
void android_present_framebuffer(const u32 *pixels, int width, int height);

/* action: 0 down, 1 move, 2 up. Coordinates in the 960x544 surface's pixels. */
void android_input_touch(int action, int id, float x, float y);
/* Android key codes (android/keycodes.h); gamepad buttons and BACK. */
void android_input_key(int keycode, bool down);
/* Virtual mobile controls: on during a stream (no menu open). Touches on the
 * drawn pad become buttons / left stick instead of screen touches. */
void android_input_set_gamepad(bool on);
u32 android_input_gamepad_held(void);
/* Left virtual stick, -1..1. */
void android_input_gamepad_stick(float *x, float *y);
/* Left and right stick, -1..1. */
void android_input_stick(float lx, float ly, float rx, float ry);
/* Forget every touch and button (Activity paused, surface destroyed). */
void android_input_reset(void);

/* Asks Java to show its text dialog over the app and blocks until it closes. */
bool android_call_show_keyboard(const char *hint, const char *initial, unsigned max_length,
                                bool numbers, bool predictive, char *out, size_t out_size);

/* The Activity's lifecycle: false once it is gone, which ends the main loop. */
void android_system_activity(bool alive);
