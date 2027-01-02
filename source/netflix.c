#include "netflix.h"

#include <stdio.h>
#include <string.h>

static bool g_selected = false;

void netflix_select(bool on) { g_selected = on; }
bool netflix_selected(void) { return g_selected; }
bool netflix_load_login(void *client) { (void)client; return false; }
bool netflix_begin_login(void *client) { (void)client; return false; }
void netflix_sign_out(void) { }
bool netflix_available(void) { return false; }

bool netflix_login(const char *email, const char *password)
{
    (void)email;
    (void)password;
    /* Not implemented: Netflix has no public streaming API and blocks
     * unofficial clients. Do not pretend success. */
    fprintf(stderr, "netflix_login: not implemented\n");
    return false;
}

bool netflix_account_signed_in(void) { return false; }

void netflix_logout(void) { }
