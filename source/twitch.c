#include "twitch.h"

static bool g_selected = false;

void twitch_select(bool on) { g_selected = on; }
bool twitch_selected(void) { return g_selected; }
bool twitch_load_login(void *client) { (void)client; return false; }
bool twitch_begin_login(void *client) { (void)client; return false; }
void twitch_sign_out(void) { }
bool twitch_available(void) { return false; }
