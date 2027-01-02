#pragma once

/* Dreamcast streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void dreamcast_select(bool on);
bool dreamcast_selected(void);
bool dreamcast_load_login(void *client);
bool dreamcast_begin_login(void *client);
void dreamcast_sign_out(void);
bool dreamcast_available(void);
