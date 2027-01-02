#include "crunchyroll.h"

#include <stdio.h>
#include <string.h>

static bool g_selected = false;

void crunchyroll_select(bool on) { g_selected = on; }
bool crunchyroll_selected(void) { return g_selected; }
bool crunchyroll_load_login(void *client) { (void)client; return false; }
bool crunchyroll_begin_login(void *client) { (void)client; return false; }
void crunchyroll_sign_out(void) { }
bool crunchyroll_available(void) { return false; }

bool crunchyroll_login(const char *email, const char *password)
{
    (void)email;
    (void)password;
    /* Not implemented: real Crunchyroll streaming needs their API and DRM. */
    fprintf(stderr, "crunchyroll_login: not implemented\n");
    return false;
}

bool crunchyroll_account_signed_in(void) { return false; }

void crunchyroll_logout(void) { }
