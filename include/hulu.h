#pragma once

/* Hulu streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void hulu_select(bool on);
bool hulu_selected(void);
bool hulu_load_login(void *client);
bool hulu_begin_login(void *client);
void hulu_sign_out(void);
bool hulu_available(void);
