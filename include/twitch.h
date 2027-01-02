#pragma once

/* Twitch streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void twitch_select(bool on);
bool twitch_selected(void);
bool twitch_load_login(void *client);
bool twitch_begin_login(void *client);
void twitch_sign_out(void);
bool twitch_available(void);
