#pragma once

/* Xbox Game Pass streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void gamepass_select(bool on);
bool gamepass_selected(void);
bool gamepass_load_login(void *client);
bool gamepass_begin_login(void *client);
void gamepass_sign_out(void);
bool gamepass_available(void);
