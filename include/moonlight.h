#pragma once

/* Moonlight (GameStream) streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void moonlight_select(bool on);
bool moonlight_selected(void);
bool moonlight_load_login(void *client);
bool moonlight_begin_login(void *client);
void moonlight_sign_out(void);
bool moonlight_available(void);
