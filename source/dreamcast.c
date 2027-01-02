#include "dreamcast.h"

static bool g_selected = false;

void dreamcast_select(bool on) { g_selected = on; }
bool dreamcast_selected(void) { return g_selected; }
bool dreamcast_load_login(void *client) { (void)client; return false; }
bool dreamcast_begin_login(void *client) { (void)client; return false; }
void dreamcast_sign_out(void) { }
bool dreamcast_available(void) { return false; }
