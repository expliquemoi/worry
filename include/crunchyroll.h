#pragma once

/* Crunchyroll streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void crunchyroll_select(bool on);
bool crunchyroll_selected(void);
bool crunchyroll_load_login(void *client);
bool crunchyroll_begin_login(void *client);
void crunchyroll_sign_out(void);
bool crunchyroll_available(void);

/* Worry: sign in with the user's own Crunchyroll account. */
bool crunchyroll_login(const char *email, const char *password);
bool crunchyroll_account_signed_in(void);
void crunchyroll_logout(void);
