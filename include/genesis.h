#pragma once

/* Sega Genesis streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void genesis_select(bool on);
bool genesis_selected(void);
bool genesis_load_login(void *client);
bool genesis_begin_login(void *client);
void genesis_sign_out(void);
bool genesis_available(void);
