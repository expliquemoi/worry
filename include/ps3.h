#pragma once

/* PlayStation 3 streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void ps3_select(bool on);
bool ps3_selected(void);
bool ps3_load_login(void *client);
bool ps3_begin_login(void *client);
void ps3_sign_out(void);
bool ps3_available(void);
