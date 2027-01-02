#pragma once

/* Sega Saturn streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void saturn_select(bool on);
bool saturn_selected(void);
bool saturn_load_login(void *client);
bool saturn_begin_login(void *client);
void saturn_sign_out(void);
bool saturn_available(void);
