#pragma once

/* Wii U streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void wiiu_select(bool on);
bool wiiu_selected(void);
bool wiiu_load_login(void *client);
bool wiiu_begin_login(void *client);
void wiiu_sign_out(void);
bool wiiu_available(void);
