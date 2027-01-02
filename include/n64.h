#pragma once

/* Nintendo 64 streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void n64_select(bool on);
bool n64_selected(void);
bool n64_load_login(void *client);
bool n64_begin_login(void *client);
void n64_sign_out(void);
bool n64_available(void);
