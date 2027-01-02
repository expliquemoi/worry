#pragma once

/* PlayStation 2 streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void ps2_select(bool on);
bool ps2_selected(void);
bool ps2_load_login(void *client);
bool ps2_begin_login(void *client);
void ps2_sign_out(void);
bool ps2_available(void);
