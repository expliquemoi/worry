#pragma once

#include <stdbool.h>

#include "platform.h"

/* Glue between the desktop window/input/audio code and the shared app. */
struct GLFWwindow;
struct GLFWwindow *desktop_window(void);
bool desktop_window_init(void);
void desktop_window_shutdown(void);
bool desktop_window_alive(void);

void desktop_input_install(void);

void desktop_present_framebuffer(const u32 *pixels, int width, int height);

/* Temporary macOS/Windows stand-in for the console system keyboard. */
bool desktop_keyboard(const char *hint, const char *initial, unsigned max_length, bool numbers,
                      bool predictive, char *out, size_t out_size);
