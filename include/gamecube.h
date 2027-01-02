#pragma once

/* GameCube streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void gamecube_select(bool on);
bool gamecube_selected(void);
bool gamecube_load_login(void *client);
bool gamecube_begin_login(void *client);
void gamecube_sign_out(void);
bool gamecube_available(void);
