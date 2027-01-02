#pragma once

/* Prime Video streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void primevideo_select(bool on);
bool primevideo_selected(void);
bool primevideo_load_login(void *client);
bool primevideo_begin_login(void *client);
void primevideo_sign_out(void);
bool primevideo_available(void);
