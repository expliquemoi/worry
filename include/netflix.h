#pragma once

/* Netflix streaming module for Worry.
 * Stub implementation: wiring into the hub and screens is pending. */

#include <stdbool.h>

void netflix_select(bool on);
bool netflix_selected(void);
bool netflix_load_login(void *client);
bool netflix_begin_login(void *client);
void netflix_sign_out(void);
bool netflix_available(void);

/* Worry: sign in with the user's own Netflix account.
 * Credentials are kept on the console (sdmc) only; never shared. */
bool netflix_login(const char *email, const char *password);
bool netflix_account_signed_in(void);
void netflix_logout(void);
