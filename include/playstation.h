#pragma once

/* PlayStation Remote Play streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void playstation_select(bool on);
bool playstation_selected(void);
bool playstation_load_login(void *client);
bool playstation_begin_login(void *client);
void playstation_sign_out(void);
bool playstation_available(void);
