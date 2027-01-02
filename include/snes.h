#pragma once

/* Super Nintendo streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void snes_select(bool on);
bool snes_selected(void);
bool snes_load_login(void *client);
bool snes_begin_login(void *client);
void snes_sign_out(void);
bool snes_available(void);
