#pragma once

/* Disney+ streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void disneyplus_select(bool on);
bool disneyplus_selected(void);
bool disneyplus_load_login(void *client);
bool disneyplus_begin_login(void *client);
void disneyplus_sign_out(void);
bool disneyplus_available(void);
